#include "queue.h"

int mrd_do_bvec(struct mrd_device *mrd, struct bio_vec *bvec,
		enum req_op op, loff_t offset)
{
	switch (op) {
	case REQ_OP_READ:
		return copy_from_mrd(bvec, mrd, offset);
	case REQ_OP_WRITE:
		return copy_to_mrd(mrd, bvec, offset);
	default:
		return -EINVAL;
	}
}

blk_status_t mrd_queue_rq(struct blk_mq_hw_ctx *hctx,
		const struct blk_mq_queue_data *bd)
{
	struct request *rq = bd->rq;
	blk_status_t err = BLK_STS_OK;
	struct bio_vec bvec;
	struct req_iterator iter;
	loff_t pos = blk_rq_pos(rq) << SECTOR_SHIFT;
	struct mrd_device *mrd = hctx->queue->queuedata;
	loff_t data_len = mrd->capacity << SECTOR_SHIFT;

	blk_mq_start_request(rq);

	rq_for_each_segment(bvec, rq, iter) {
		unsigned int len = bvec.bv_len;
		int err_do_bvec;

		if (pos + len > data_len) {
			err = BLK_STS_IOERR;
			break;
		}

		err_do_bvec = mrd_do_bvec(mrd, &bvec, req_op(rq), pos);
		if (err_do_bvec) {
			pr_err("blkdev_enc: I/O failed at pos=%llu err=%d\n",
			       pos, err_do_bvec);
			err = BLK_STS_IOERR;
			goto end_request;
		}

		pos += len;
	}

end_request:
	blk_mq_end_request(rq, err);
	return err;
}

const struct blk_mq_ops mrd_mq_ops = {
	.queue_rq = mrd_queue_rq,
};
