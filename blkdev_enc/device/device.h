#ifndef BLKDEV_ENC_DEVICE_H
#define BLKDEV_ENC_DEVICE_H

#include "../common.h"
#include "../crypto/crypto.h"
#include "../queue/queue.h"

// mrd_fops : structure des opérations associées au périphérique bloc.
extern const struct block_device_operations mrd_fops;

// mrd_alloc : alloue et initialise le périphérique mrd. La fonction réserve
//  la structure principale, initialise le mutex, configure la capacité, met 
//  en place le chiffrement, ouvre le fichier backend, prépare le tag set 
//  blk-mq, alloue le disque, renseigne ses champs, puis l'enregistre dans le 
//  système. Retour : 0 en cas de succès, -ENOMEM si une allocation échoue,
//  ou un autre code d'erreur négatif renvoyé par l'initialisation crypto, 
//  l'ouverture du fichier, l'allocation du tag set ou du disque, ou encore 
//  l'ajout du disque.
int mrd_alloc(void);

// mrd_cleanup : libère toutes les ressources associées au périphérique mrd. 
//  La fonction retire le disque du système, libère la structure gendisk, 
//  détruit le tag set blk-mq, ferme le fichier backend, nettoie le contexte 
//  de chiffrement, puis libère la structure du périphérique.
void mrd_cleanup(void);

#endif
