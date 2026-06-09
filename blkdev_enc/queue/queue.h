#ifndef BLKDEV_ENC_QUEUE_H
#define BLKDEV_ENC_QUEUE_H

#include "../common.h"
#include "../io/io.h"

// mrd_do_bvec : traite un bio_vec, effectue l'opération spécifiée à l'offset 
//   donné sur le périphérique mrd. Paramètres : mrd (structure du périphérique 
//   virtuel), bvec (segment mémoire à traiter), op (opération demandée :
// 	 REQ_OP_READ pour lecture ou REQ_OP_WRITE pour écriture), offset (position 
//   en octets). Retour : 0 pour succès, -EINVAL pour opération non supportée.
int mrd_do_bvec(struct mrd_device *mrd, struct bio_vec *bvec, enum req_op op, 
		loff_t offset);   

// mrd_queue_rq : appelée par le block layer Linux lorsqu'une requête arrive 
//	dans la file du périphérique. Elle récupère la requête, calcule la position 
//  de départ, parcourt les segments bio_vec, vérifie les limites du 
//  périphérique, appelle mrd_do_bvec() pour chaque segment, puis termine la 
//  requête avec le statut approprié. Paramètres : hctx (contexte matériel de 
//  la file blk-mq), bd (structure contenant la requête à traiter). Retour : 
//  BLK_STS_OK en cas de succès, BLK_STS_IOERR en cas d'erreur d'E/S ou 
//  dépassement.
blk_status_t mrd_queue_rq(struct blk_mq_hw_ctx *hctx, 
		const struct blk_mq_queue_data *bd);

// mrd_mq_ops : structure des callbacks blk-mq du driver.
extern const struct blk_mq_ops mrd_mq_ops;

#endif
