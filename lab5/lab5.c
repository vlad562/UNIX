
#include <linux/blk-mq.h>
#include <linux/blkdev.h>
#include <linux/hdreg.h>
#include <linux/highmem.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>

#define DEVICE_NAME "myzero"
#define SECTOR_SIZE 512
#define DEVICE_SIZE (1024 * 1024)

static int major_number;
static struct gendisk *myzero_disk;
static struct blk_mq_tag_set myzero_tag_set;

static blk_status_t myzero_queue_rq(
    struct blk_mq_hw_ctx *hctx,
    const struct blk_mq_queue_data *bd)
{
  struct request *req = bd->rq;
  struct bio_vec bvec;
  struct req_iterator iter;

  blk_status_t status = BLK_STS_OK;

  blk_mq_start_request(req);

  if (req_op(req) != REQ_OP_READ)
  {
    pr_info("myzero: unsupported operation\n");
    status = BLK_STS_NOTSUPP;
    goto complete;
  }

  rq_for_each_segment(bvec, req, iter)
  {
    void *buffer;

    buffer = kmap_local_page(bvec.bv_page);

    memset(buffer + bvec.bv_offset, 0, bvec.bv_len);

    kunmap_local(buffer);
  }

complete:
  blk_mq_end_request(req, status);

  return BLK_STS_OK;
}

static const struct blk_mq_ops myzero_mq_ops = {
    .queue_rq = myzero_queue_rq,
};

static const struct block_device_operations myzero_fops = {
    .owner = THIS_MODULE,
};

static int __init myzero_init(void)
{
  int ret;

  pr_info("myzero: initializing module\n");

  major_number = register_blkdev(0, DEVICE_NAME);

  if (major_number < 0)
  {
    pr_err("myzero: failed to register block device\n");
    return major_number;
  }

  memset(&myzero_tag_set, 0, sizeof(myzero_tag_set));

  myzero_tag_set.ops = &myzero_mq_ops;
  myzero_tag_set.nr_hw_queues = 1;
  myzero_tag_set.queue_depth = 128;
  myzero_tag_set.numa_node = NUMA_NO_NODE;
  myzero_tag_set.flags = BLK_MQ_F_SHOULD_MERGE;
  myzero_tag_set.driver_data = NULL;

  ret = blk_mq_alloc_tag_set(&myzero_tag_set);

  if (ret)
  {
    pr_err("myzero: failed to allocate tag set\n");
    goto unregister_device;
  }

  myzero_disk = blk_mq_alloc_disk(&myzero_tag_set, NULL);

  if (IS_ERR(myzero_disk))
  {
    ret = PTR_ERR(myzero_disk);
    myzero_disk = NULL;

    pr_err("myzero: failed to allocate disk\n");
    goto free_tag_set;
  }

  myzero_disk->major = major_number;
  myzero_disk->first_minor = 0;
  myzero_disk->minors = 1;

  myzero_disk->fops = &myzero_fops;

  snprintf(myzero_disk->disk_name,
           DISK_NAME_LEN,
           "%s",
           DEVICE_NAME);

  set_capacity(myzero_disk, DEVICE_SIZE);

  set_disk_ro(myzero_disk, true);

  ret = add_disk(myzero_disk);

  if (ret)
  {
    pr_err("myzero: failed to add disk\n");
    goto put_disk;
  }

  pr_info("myzero: device /dev/%s created\n", DEVICE_NAME);

  return 0;

put_disk:
  put_disk(myzero_disk);
  myzero_disk = NULL;

free_tag_set:
  blk_mq_free_tag_set(&myzero_tag_set);

unregister_device:
  unregister_blkdev(major_number, DEVICE_NAME);

  return ret;
}

static void __exit myzero_exit(void)
{
  pr_info("myzero: removing module\n");

  if (myzero_disk)
  {
    del_gendisk(myzero_disk);
    put_disk(myzero_disk);
  }

  blk_mq_free_tag_set(&myzero_tag_set);

  unregister_blkdev(major_number, DEVICE_NAME);

  pr_info("myzero: module removed\n");
}

module_init(myzero_init);
module_exit(myzero_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("Virtual block device similar to /dev/zero");
MODULE_VERSION("1.0");
