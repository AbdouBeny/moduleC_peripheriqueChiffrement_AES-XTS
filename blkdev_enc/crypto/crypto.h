#ifndef BLKDEV_ENC_CRYPTO_H
#define BLKDEV_ENC_CRYPTO_H

#include "../common.h"

// mrd_crypto_complete : callback appelée à la fin d'une opération
//  cryptographique asynchrone. Elle enregistre le code d'erreur dans la 
//  structure de résultat puis réveille le thread en attente. Paramètres : req
//  (requête crypto terminée), err (code retour).
void mrd_crypto_complete(void *req, int err);

// mrd_wait_for_crypto : traite le retour immédiat d'une opération crypto. Si
//  la requête est en cours ou mise en attente, la fonction attend la 
//  complétion puis renvoie le résultat final. Paramètres : ret (code retour 
//  initial), res (résultat async). Retour : 0 en cas de succès ou code négatif 
//  d'erreur.
int mrd_wait_for_crypto(int ret, struct mrd_crypto_result *res);

// mrd_make_iv : construit le vecteur d'initialisation utilisé pour XTS à 
//  partir de l'offset demandé. Le numéro de secteur est extrait puis copié 
//  dans iv, le reste étant mis à zéro. Paramètres : iv (tampon IV), offset
//  (position en octets).
void mrd_make_iv(u8 iv[MRD_IV_SIZE], loff_t offset);

// mrd_crypt : chiffre ou déchiffre un buffer avec l'algorithme configuré dans
//  mrd. La fonction prépare la requête skcipher, initialise les scatterlists, 
//  lance l'opération puis attend sa terminaison si nécessaire. Paramètres : 
//  mrd (périphérique virtuel), dst (destination), src (source), len (taille en
//  octets), iv (vecteur XTS), encrypt (true pour chiffrer, false pour 
//  déchiffrer). Retour : 0 en cas de succès, -ENOMEM si allocation impossible,
//  ou autre code négatif renvoyé par l'API crypto.
int mrd_crypt(struct mrd_device *mrd, u8 *dst, const u8 *src,
	      size_t len, u8 *iv, bool encrypt);

// mrd_init_crypto : initialise le contexte cryptographique du périphérique. La
//  fonction alloue le transformeur skcipher, récupère la clé dans le keyring
//  noyau à partir de la description crypto_key, puis l'applique au contexte
//  AES-XTS. Paramètres : mrd (périphérique virtuel). Retour : 0 en cas de
//  succès, -EINVAL si la clé est invalide, -ENOKEY si elle est introuvable,
//  ou autre code négatif renvoyé par l'API crypto/keyring.
int mrd_init_crypto(struct mrd_device *mrd);

// mrd_cleanup_crypto : libère les ressources cryptographiques du périphérique.
//  La fonction détruit le contexte skcipher puis efface explicitement la clé 
//  stockée en mémoire. Paramètres : mrd (périphérique virtuel).
void mrd_cleanup_crypto(struct mrd_device *mrd);

#endif
