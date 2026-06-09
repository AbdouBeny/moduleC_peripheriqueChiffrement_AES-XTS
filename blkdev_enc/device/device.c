#include "device.h"

const struct block_device_operations mrd_fops = {
	.owner = THIS_MODULE,
};

int mrd_alloc(void)
{
	struct gendisk *disk;
	int err = 0;
	char buf[DISK_NAME_LEN];

	mrd = kzalloc(sizeof(*mrd), GFP_KERNEL);
	if (!mrd)
		return -ENOMEM;


	snprintf(buf, DISK_NAME_LEN, "blkdev_enc");
	mrd->capacity = mrd_size * 2;

	err = mrd_init_crypto(mrd);
	if (err)
		goto out_free_dev;

	mrd->blk_file = filp_open(blk_file, O_RDWR | O_CREAT, 0644);
	if (IS_ERR(mrd->blk_file)) {
		pr_err("blkdev_enc: cannot open backing file\n");
		err = PTR_ERR(mrd->blk_file);
		goto out_cleanup_crypto;
	}

	memset(&mrd->tag_set, 0, sizeof(mrd->tag_set));
	mrd->tag_set.ops = &mrd_mq_ops;
	mrd->tag_set.queue_depth = 128;
	mrd->tag_set.numa_node = NUMA_NO_NODE;
	mrd->tag_set.cmd_size = 0;
	mrd->tag_set.driver_data = mrd;
	mrd->tag_set.nr_hw_queues = 1;

	err = blk_mq_alloc_tag_set(&mrd->tag_set);
	if (err)
		goto out_close_file;

	{
		struct queue_limits lim = {
			.logical_block_size = MRD_SECTOR_SIZE,
			.physical_block_size = MRD_SECTOR_SIZE,
			.io_min = MRD_SECTOR_SIZE,
		};

		disk = mrd->mrd_disk = blk_mq_alloc_disk(&mrd->tag_set, &lim, mrd);
	}

	if (IS_ERR(disk)) {
		err = PTR_ERR(disk);
		goto out_free_tagset;
	}

	disk->major = major;
	disk->first_minor = 0;
	disk->minors = max_part;
	disk->fops = &mrd_fops;
	disk->private_data = mrd;

	strscpy(disk->disk_name, buf, DISK_NAME_LEN);
	set_capacity(disk, mrd->capacity);

	err = add_disk(disk);
	if (err)
		goto out_cleanup_disk;

	pr_info("blkdev_enc: new disk major=%d alg=%s\n", disk->major, crypto_alg);
	return 0;

out_cleanup_disk:
	put_disk(disk);
out_free_tagset:
	blk_mq_free_tag_set(&mrd->tag_set);
out_close_file:
	filp_close(mrd->blk_file, NULL);
out_cleanup_crypto:
	mrd_cleanup_crypto(mrd);
out_free_dev:
	kfree(mrd);
	return err;
}

void mrd_cleanup(void)
{
	del_gendisk(mrd->mrd_disk);
	put_disk(mrd->mrd_disk);
	blk_mq_free_tag_set(&mrd->tag_set);
	filp_close(mrd->blk_file, NULL);
	mrd_cleanup_crypto(mrd);
	kfree(mrd);
}