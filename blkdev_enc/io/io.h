#ifndef BLKDEV_ENC_IO_H
#define BLKDEV_ENC_IO_H

#include "../common.h"
#include "../crypto/crypto.h"

// mrd_rw_file : lit ou écrit len octets dans file à la position indiquée par 
//  pos. La fonction boucle jusqu'à transfert complet ou erreur. En lecture,
//  si la fin du fichier est atteinte, le reste du buffer est rempli avec des
//  zéros. Paramètres : file (fichier backend), buf (tampon mémoire), len 
//  (taille à transférer), pos (position courante), write (true pour écriture,
//  false pour lecture). Retour : 0 pour succès, -EIO en écriture incomplète,
//  code négatif renvoyé par kernel_read() ou kernel_write().
int mrd_rw_file(struct file *file, void *buf, size_t len,
		loff_t *pos, bool write);

// copy_to_mrd : copie les données d'un bio_vec vers le backend du périphérique
//  mrd. Chaque secteur est chiffré avant écriture avec un iv dérivé de 
//  l'offset. L'accès est protégé par file_lock durant tout le transfert.
//  Paramètres : mrd (périphérique virtuel), bvec (segment mémoire source), 
//  offset (position en octets). Retour : 0 pour succès, -EINVAL si alignement 
//  invalide, -ENOMEM si allocation impossible, ou autre code négatif renvoyé 
//  par mrd_crypt() ou mrd_rw_file().
int copy_to_mrd(struct mrd_device *mrd, struct bio_vec *bvec,
		loff_t offset);

// copy_from_mrd : lit les données du backend vers un bio_vec du périphérique 
//  mrd. Chaque secteur lu est déchiffré avant copie. Si un secteur lu est 
//  entièrement nul, il est recopié tel quel sans déchiffrement. L'accès est 
//  protégé par file_lock. Paramètres : bvec (segment mémoire destination),
// 	mrd (périphérique virtuel), offset (position en octets). Retour : 0 pour 
//  succès, -EINVAL si alignement invalide, -ENOMEM si allocation impossible, 
//  ou autre code négatif renvoyé par mrd_crypt() ou mrd_rw_file(). renvoyé 
//  par mrd_crypt() ou mrd_rw_file().
int copy_from_mrd(struct bio_vec *bvec, struct mrd_device *mrd,
		  loff_t offset);

#endif
