#include "common.h"
#include "device/device.h"

// Paramétres du module
// Algorithme de chiffrement par défaut : AES en mode XTS
char *crypto_alg = "xts(aes)";
module_param(crypto_alg, charp, 0444);

// Description de la clé dans le keyring noyau
// La clé brute n’est plus passée en paramètre du module.
char *crypto_key = "blkdev_enc:default";
module_param(crypto_key, charp, 0400);

// Fichier pour le périphérique de bloc
char *blk_file = "/tmp/blkdev_enc.img";
module_param(blk_file, charp, 0644);

// Taille du périphérique par défaut (en secteurs)
unsigned long mrd_size = 50 * 1024;
module_param(mrd_size, ulong, 0444);

// Nombre maximum de partitions
int max_part = 16;
module_param(max_part, int, 0444);

unsigned int major;
struct mrd_device *mrd;

// Initialisation du module
static int __init mrd_init(void)
{
	int err;

	if ((major = register_blkdev(0, "blkdev_enc")) < 0) {
		pr_err("blkdev_enc: unable to register block device\n");
		return -EIO;
	}

	err = mrd_alloc();
	if (err) {
		unregister_blkdev(major, "blkdev_enc");
		return err;
	}

	pr_info("blkdev_enc: module loaded\n");
	return 0;
}

// Libération des ressources et nettoyage lors du déchargement du module
static void __exit mrd_exit(void)
{
	unregister_blkdev(major, "blkdev_enc");
	mrd_cleanup();
	pr_info("blkdev_enc: module unloaded\n");
}

module_init(mrd_init);
module_exit(mrd_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("oudiXX_benyoXX");
MODULE_DESCRIPTION("Module pour creer un peripherique bloc avec chiffrement AES-XTS");
MODULE_ALIAS("blkdev_enc");
