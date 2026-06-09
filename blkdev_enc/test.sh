#!/bin/sh
set -e

KEY_FILE="/tmp/blkdev_enc.key"
KEY_DESC="blkdev_enc:default"

dd if=/dev/urandom of="$KEY_FILE" bs=32 count=1 status=none
make

sudo sh -c "keyctl padd user '$KEY_DESC' @s < '$KEY_FILE' && insmod ./blkdev_enc.ko crypto_key='$KEY_DESC'"

sudo mkfs.ext4 /dev/blkdev_enc
sudo mkdir -p /mnt/blkdev_test/
sudo mount /dev/blkdev_enc /mnt/blkdev_test/
echo "bonjour" | sudo tee /mnt/blkdev_test/test.txt
sudo cat /mnt/blkdev_test/test.txt
sudo umount /mnt/blkdev_test/
sudo rmmod blkdev_enc
make clean
rm -f "$KEY_FILE"
