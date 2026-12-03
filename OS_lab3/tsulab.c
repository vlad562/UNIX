
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/timekeeping.h>
#include <linux/version.h>

#define PROC_NAME "tsulab"

static struct proc_dir_entry *proc_file;

static ssize_t procfile_read(
    struct file *file,
    char __user *buffer,
    size_t buffer_length,
    loff_t *offset)
{
  char message[128];

  unsigned long long seconds = ktime_get_boottime_seconds();

  int length = snprintf(
      message,
      sizeof(message),
      "System uptime: %llu seconds\n",
      seconds);

  return simple_read_from_buffer(
      buffer,
      buffer_length,
      offset,
      message,
      length);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)

static const struct proc_ops proc_file_ops = {
    .proc_read = procfile_read,
};

#else

static const struct file_operations proc_file_ops = {
    .owner = THIS_MODULE,
    .read = procfile_read,
};

#endif

static int __init tsulab_init(void)
{
  pr_info("Welcome to the Tomsk State University\n");

  proc_file = proc_create(
      PROC_NAME,
      0444,
      NULL,
      &proc_file_ops);

  if (!proc_file)
  {
    pr_err("Failed to create /proc/tsulab\n");
    return -ENOMEM;
  }

  return 0;
}

static void __exit tsulab_exit(void)
{
  proc_remove(proc_file);

  pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("TSU Linux Kernel Module");
