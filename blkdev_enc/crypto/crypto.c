#include "crypto.h"

void mrd_crypto_complete(void *req, int err)
{
	struct crypto_async_request *async_req = req;
	struct mrd_crypto_result *res = async_req->data;

	if (err == -EINPROGRESS)
		return;

	res->err = err;
	complete(&res->completion);
}

int mrd_wait_for_crypto(int ret, struct mrd_crypto_result *res)
{
	switch (ret) {
	case 0:
		return 0;
	case -EINPROGRESS:
	case -EBUSY:
		wait_for_completion(&res->completion);
		reinit_completion(&res->completion);
		return res->err;
	default:
		return ret;
	}
}

void mrd_make_iv(u8 iv[MRD_IV_SIZE], loff_t offset)
{
	u64 sector = (u64)(offset >> SECTOR_SHIFT);

	memset(iv, 0, MRD_IV_SIZE);
	memcpy(iv, &sector, sizeof(sector));
}

int mrd_crypt(struct mrd_device *mrd, u8 *dst, const u8 *src, size_t len, 
		u8 *iv, bool encrypt)
{
	struct skcipher_request *req;
	struct scatterlist sg_src;
	struct scatterlist sg_dst;
	struct mrd_crypto_result res;
	int ret;

	req = skcipher_request_alloc(mrd->skcipher, GFP_KERNEL);
	if (!req)
		return -ENOMEM;

	init_completion(&res.completion);
	res.err = 0;

	sg_init_one(&sg_src, src, len);
	sg_init_one(&sg_dst, dst, len);

	skcipher_request_set_callback(req,
		CRYPTO_TFM_REQ_MAY_BACKLOG | CRYPTO_TFM_REQ_MAY_SLEEP,
		mrd_crypto_complete, &res);
	skcipher_request_set_crypt(req, &sg_src, &sg_dst, len, iv);
	if(ret == encrypt) {
		ret = crypto_skcipher_encrypt(req);
	} else {
		ret = crypto_skcipher_decrypt(req);
	}
	ret = mrd_wait_for_crypto(ret, &res);

	skcipher_request_free(req);
	return ret;
}

// mrd_load_key_from_keyring : charge la clé de chiffrement à partir du keyring 
//  noyau. La fonction recherche la clé correspondant à la description donnée, 
//  validee son contenu, puis la copie dans le contexte du périphérique. 
//  Paramètres : mrd (périphérique virtuel), key_desc (description de la clé 
//  dans le keyring). Retour : 0 en cas de succès, -EINVAL si la description 
//  est invalide ou la clé a une taille incorrecte, -ENOKEY si la clé est 
//  introuvable, ou autre code négatif renvoyé par l'API keyring.
static int mrd_load_key_from_keyring(struct mrd_device *mrd, const char *key_desc)
{
	struct key *key;
	const struct user_key_payload *payload;
	int err = 0;

	if (!key_desc || !key_desc[0])
		return -EINVAL;

	key = request_key(&key_type_user, key_desc, NULL);
	if (IS_ERR(key))
		return PTR_ERR(key);

	err = key_validate(key);
	if (err)
		goto out_put;

	down_read(&key->sem);
	payload = user_key_payload_locked(key);
	if (!payload) {
		err = -ENOKEY;
		goto out_unlock;
	}

	if (payload->datalen != MRD_XTS_KEY_SIZE) {
		pr_err("blkdev_enc: key '%s' must contain exactly %d bytes, got %u\n",
		       key_desc, MRD_XTS_KEY_SIZE, payload->datalen);
		err = -EINVAL;
		goto out_unlock;
	}

	memcpy(mrd->key, payload->data, MRD_XTS_KEY_SIZE);

out_unlock:
	up_read(&key->sem);
out_put:
	key_put(key);
	return err;
}

int mrd_init_crypto(struct mrd_device *mrd)
{
	int err;
	
	mrd->skcipher = crypto_alloc_skcipher(crypto_alg, 0, 0);
	if (IS_ERR(mrd->skcipher)) {
		err = PTR_ERR(mrd->skcipher);
		pr_err("blkdev_enc: cannot alloc %s: %d\n", crypto_alg, err);
		return err;
	}

	
	err = mrd_load_key_from_keyring(mrd, crypto_key);
	if (err) {
		pr_err("blkdev_enc: cannot load key '%s' from kernel keyring: %d\n",
		       crypto_key, err);
		goto out_free_cipher;
	}

	err = crypto_skcipher_setkey(mrd->skcipher, mrd->key, MRD_XTS_KEY_SIZE);
	if (err) {
		pr_err("blkdev_enc: cannot set XTS key: %d\n", err);
		goto out_free_cipher;
	}

	return 0;

out_free_cipher:
	crypto_free_skcipher(mrd->skcipher);
	mrd->skcipher = NULL;
	memzero_explicit(mrd->key, sizeof(mrd->key));
	return err;
}

void mrd_cleanup_crypto(struct mrd_device *mrd)
{
	if (!mrd) {
		return;
	}
	if (mrd->skcipher){
		crypto_free_skcipher(mrd->skcipher);
	}
	mrd->skcipher = NULL;
	memzero_explicit(mrd->key, sizeof(mrd->key));
}
