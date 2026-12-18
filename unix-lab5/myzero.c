#include <linux/module.h>
#include <linux/init.h>
#include <linux/blkdev.h>
#include <linux/bio.h>
#include <linux/err.h>

static struct gendisk *disk;

static void myzero_submit_bio(struct bio *bio){
    if(bio_op(bio) == REQ_OP_READ){
        zero_fill_bio(bio);
        bio_endio(bio);
    }
    else{
        bio_io_error(bio);
    }
}

static const struct block_device_operations myzero_ops = {
    .owner = THIS_MODULE,
    .submit_bio = myzero_submit_bio,
};


static int __init myzero_init(void){
    int ret;
    struct queue_limits lim = {
    .logical_block_size = 512,
    .physical_block_size = 512,
    };

    disk = blk_alloc_disk(&lim, NUMA_NO_NODE);

    if (IS_ERR(disk))
        return PTR_ERR(disk);

    strscpy(disk->disk_name, "myzero", DISK_NAME_LEN);

    set_capacity(disk, 32768);
    disk->fops = &myzero_ops;
    set_disk_ro(disk, true);

    ret = add_disk(disk);
    
    if(ret){
        put_disk(disk);
        return ret;
    }

    return 0;
}

static void __exit myzero_exit(void){
    del_gendisk(disk);
    put_disk(disk);
}

module_init(myzero_init);
module_exit(myzero_exit);
MODULE_LICENSE("GPL");