ifneq ($(KERNELRELEASE),)
# kbuild part of makefile
obj-m += blkdev_enc.o
blkdev_enc-objs := main.o device/device.o crypto/crypto.o io/io.o queue/queue.o

else
# normal makefile
K_DIR ?= /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) C=1 -C $(K_DIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(K_DIR) M=$(PWD) clean
	$(RM) *~

endif