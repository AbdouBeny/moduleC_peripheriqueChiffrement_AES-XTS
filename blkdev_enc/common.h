#ifndef BLKDEV_ENC_COMMON_H
#define BLKDEV_ENC_COMMON_H

#include <linux/module.h>
#include <linux/blkdev.h>
#include <linux/blk-mq.h>
#include <linux/fs.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/scatterlist.h>
#include <linux/string.h>
#include <linux/completion.h>
#include <linux/err.h>
#include <linux/crypto.h>
#include <crypto/skcipher.h>
#include <linux/key.h>
#include <keys/user-type.h>

// Taille d'un secteur en octets
#define MRD_SECTOR_SIZE 512
// Taille de l'IV pour AES-XTS (16 octets)
#define MRD_IV_SIZE 16
// Taille de la clé pour AES-256 (32 octets)
#define MRD_XTS_KEY_SIZE 32

// Structure pour les résultats de chiffrement/déchiffrement
struct mrd_crypto_result {
	struct completion completion;
	int err;
};

// Structure représentant notre périphérique de bloc chiffré
struct mrd_device {
	sector_t                capacity;
	struct gendisk          *mrd_disk;
	struct blk_mq_tag_set   tag_set;
	struct file             *blk_file;
	struct mutex            file_lock;
	struct crypto_skcipher  *skcipher;
	u8                      key[MRD_XTS_KEY_SIZE];
};

// Déclaration des variables globales
extern char *crypto_alg;
extern char *crypto_key;
extern char *blk_file;
extern unsigned long mrd_size;
extern int max_part;
extern unsigned int major;
extern struct mrd_device *mrd;

#endif
