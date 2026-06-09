#include "io.h"

int mrd_rw_file(struct file *file, void *buf, size_t len,
		loff_t *pos, bool write)
{
	size_t done = 0;
	ssize_t ret;

	while (done < len) {
		if (write)
			ret = kernel_write(file, (char *)buf + done, len - done, pos);
		else
			ret = kernel_read(file, (char *)buf + done, len - done, pos);

		if (ret < 0)
			return ret;

		if (ret == 0) {
			if (!write) {
				memset((char *)buf + done, 0, len - done);
			}
			return write ? -EIO : 0;
		}

		done += ret;
	}

	return 0;
}

int copy_to_mrd(struct mrd_device *mrd, struct bio_vec *bvec,
		loff_t offset)
{
	u8 *buffer;
	u8 *cipher = NULL;
	u8 iv[MRD_IV_SIZE];
	size_t done = 0;
	int ret = 0;

	if ((offset & (MRD_SECTOR_SIZE - 1)) ||
	    (bvec->bv_len & (MRD_SECTOR_SIZE - 1)))
		return -EINVAL;

	pr_info("blkdev_enc: write offset=%llu len=%u\n", offset, bvec->bv_len);

	buffer = kmap_local_page(bvec->bv_page) + bvec->bv_offset;
	cipher = kmalloc(MRD_SECTOR_SIZE, GFP_KERNEL);
	if (!cipher) {
		kunmap_local(buffer);
		return -ENOMEM;
	}

	while (done < bvec->bv_len) {
		loff_t data_pos = offset + done;

		mrd_make_iv(iv, offset + done);

		ret = mrd_crypt(mrd, cipher, buffer + done, MRD_SECTOR_SIZE, iv, true);
		if (ret)
			break;

		ret = mrd_rw_file(mrd->blk_file, cipher, MRD_SECTOR_SIZE, &data_pos, true);
		if (ret)
			break;

		done += MRD_SECTOR_SIZE;
	}

	memzero_explicit(iv, sizeof(iv));
	kfree(cipher);
	kunmap_local(buffer);
	return ret;
}

int copy_from_mrd(struct bio_vec *bvec, struct mrd_device *mrd,
		  loff_t offset)
{
	u8 *buffer;
	u8 *cipher = NULL;
	u8 iv[MRD_IV_SIZE];
	size_t done = 0;
	int ret = 0;

	if ((offset & (MRD_SECTOR_SIZE - 1)) ||
	    (bvec->bv_len & (MRD_SECTOR_SIZE - 1)))
		return -EINVAL;

	pr_info("blkdev_enc: read offset=%llu len=%u\n", offset, bvec->bv_len);

	buffer = kmap_local_page(bvec->bv_page) + bvec->bv_offset;
	cipher = kmalloc(MRD_SECTOR_SIZE, GFP_KERNEL);
	if (!cipher) {
		kunmap_local(buffer);
		return -ENOMEM;
	}

	while (done < bvec->bv_len) {
		loff_t data_pos = offset + done;

		memset(cipher, 0, MRD_SECTOR_SIZE);
		ret = mrd_rw_file(mrd->blk_file, cipher, MRD_SECTOR_SIZE, &data_pos, false);
		if (ret)
			break;

		if (!memchr_inv(cipher, 0, MRD_SECTOR_SIZE)) {
			memset(buffer + done, 0, MRD_SECTOR_SIZE);
			done += MRD_SECTOR_SIZE;
			continue;
		}

		mrd_make_iv(iv, offset + done);

		ret = mrd_crypt(mrd, buffer + done, cipher, MRD_SECTOR_SIZE, iv, false);
		if (ret)
			break;

		done += MRD_SECTOR_SIZE;
	}

	memzero_explicit(iv, sizeof(iv));
	kfree(cipher);
	kunmap_local(buffer);
	return ret;
}