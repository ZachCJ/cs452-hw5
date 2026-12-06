#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>
#include <linux/mutex.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("BSU CS 452 HW5");
MODULE_AUTHOR("zacharyjohnston324@u.boisestate.edu");

#define SEPARATORS_IOCTL 0

typedef struct Device {
  dev_t devno;
  struct cdev cdev;
  char *s;
  size_t len;
  unsigned char *sep_table;
  size_t sep_count;
  int sep_table_ready;
} Device;

typedef struct File {
  char *s;
  size_t len;
  size_t pos;
  int eof_signaled;
  int separators_mode;
  size_t sep_count;
} File;

static Device device;
static DEFINE_MUTEX(sep_table_lock);

static int is_separator(unsigned char ch) {
  size_t i;

  for (i = 0; i < device.sep_count; i++) {
    if (device.sep_table[i] == ch)
      return 1;
  }
  return 0;
}

static int open(struct inode *inode, struct file *filp) {
  File *file = (File *)kmalloc(sizeof(*file), GFP_KERNEL);

  if (!file) {
    printk(KERN_ERR "%s: kmalloc() failed\n", DEVNAME);
    return -ENOMEM;
  }

  file->s = NULL;
  file->len = device.len;
  file->pos = 0;
  file->eof_signaled = 0;
  file->separators_mode = 0;
  file->sep_count = 0;

  if (file->len) {
    file->s = (char *)kmalloc(file->len, GFP_KERNEL);
    if (!file->s) {
      printk(KERN_ERR "%s: kmalloc() failed\n", DEVNAME);
      kfree(file);
      return -ENOMEM;
    }
    memcpy(file->s, device.s, file->len);
  }

  filp->private_data = file;
  return 0;
}

static int release(struct inode *inode, struct file *filp) {
  File *file = filp->private_data;

  kfree(file->s);
  kfree(file);
  return 0;
}

static ssize_t read(struct file *filp,
    char *buf,
    size_t count,
    loff_t *f_pos) {
  File *file = filp->private_data;
  size_t read_len;
  size_t start;
  unsigned char ch;

  if (!buf && count)
    return -EFAULT;
  if (!count)
    return 0;

  mutex_lock(&sep_table_lock);
  if (!device.sep_table || !device.sep_table_ready) {
    mutex_unlock(&sep_table_lock);
    return -EINVAL;
  }

  if (file->pos >= file->len) {
    if (!file->eof_signaled) {
      file->eof_signaled = 1;
      mutex_unlock(&sep_table_lock);
      return 0;
    }
    mutex_unlock(&sep_table_lock);
    return -1;
  }

  ch = (unsigned char)file->s[file->pos];
  if (is_separator(ch)) {
    file->pos++;
    *f_pos = file->pos;
    mutex_unlock(&sep_table_lock);
    return 0;
  }

  start = file->pos;
  read_len = 0;
  while (file->pos < file->len && read_len < count) {
    ch = (unsigned char)file->s[file->pos];
    if (is_separator(ch))
      break;
    read_len++;
    file->pos++;
  }

  if (copy_to_user(buf, file->s + start, read_len)) {
    file->pos = start;
    printk(KERN_ERR "%s: copy_to_user() failed\n", DEVNAME);
    mutex_unlock(&sep_table_lock);
    return -EFAULT;
  }

  *f_pos = file->pos;
  mutex_unlock(&sep_table_lock);
  return (ssize_t)read_len;
}

static ssize_t write(struct file *filp,
    const char *buf,
    size_t count,
    loff_t *f_pos) {
  File *file = filp->private_data;
  char *input;

  if (!count)
    return 0;
  if (!buf)
    return -EFAULT;

  input = (char *)kmalloc(count, GFP_KERNEL);
  if (!input) {
    printk(KERN_ERR "%s: kmalloc() failed\n", DEVNAME);
    return -ENOMEM;
  }
  if (copy_from_user(input, buf, count)) {
    kfree(input);
    printk(KERN_ERR "%s: copy_from_user() failed\n", DEVNAME);
    return -EFAULT;
  }

  if (file->separators_mode) {
    mutex_lock(&sep_table_lock);
    if (!device.sep_table || device.sep_table_ready ||
        device.sep_count != file->sep_count ||
        count != file->sep_count) {
      mutex_unlock(&sep_table_lock);
      kfree(input);
      return -EINVAL;
    }
    memcpy(device.sep_table, input, count);
    device.sep_table_ready = 1;
    file->separators_mode = 0;
    mutex_unlock(&sep_table_lock);
    kfree(input);
    *f_pos = 0;
    return (ssize_t)count;
  }

  if (count > (size_t)-1 - file->len) {
    kfree(input);
    return -EFBIG;
  }

  if (file->len) {
    char *combined = (char *)kmalloc(file->len + count, GFP_KERNEL);

    if (!combined) {
      kfree(input);
      printk(KERN_ERR "%s: kmalloc() failed\n", DEVNAME);
      return -ENOMEM;
    }
    memcpy(combined, file->s, file->len);
    memcpy(combined + file->len, input, count);
    kfree(file->s);
    file->s = combined;
  } else {
    kfree(file->s);
    file->s = input;
    input = NULL;
  }

  file->len += count;
  kfree(input);
  file->eof_signaled = 0;
  *f_pos = file->len;
  return (ssize_t)count;
}

static long ioctl(struct file *filp,
    unsigned int cmd,
    unsigned long arg) {
  File *file = filp->private_data;

  if (cmd == SEPARATORS_IOCTL) {
    unsigned char *new_table;

    if (!arg)
      return -EINVAL;
    new_table = (unsigned char *)kmalloc((size_t)arg, GFP_KERNEL);
    if (!new_table) {
      printk(KERN_ERR "%s: separator table allocation failed\n", DEVNAME);
      return -ENOMEM;
    }

    mutex_lock(&sep_table_lock);
    kfree(device.sep_table);
    device.sep_table = new_table;
    device.sep_count = (size_t)arg;
    device.sep_table_ready = 0;
    file->separators_mode = 1;
    file->sep_count = (size_t)arg;
    mutex_unlock(&sep_table_lock);
    return 0;
  }
  return -ENOTTY;
}

static struct file_operations ops = {
  .open = open,
  .release = release,
  .read = read,
  .write = write,
  .unlocked_ioctl = ioctl,
  .owner = THIS_MODULE
};

static int __init my_init(void) {
  const char *s = "Hello world!\n";
  int err;

  device.len = strlen(s);
  device.s = (char *)kmalloc(device.len, GFP_KERNEL);
  if (!device.s) {
    printk(KERN_ERR "%s: kmalloc() failed\n", DEVNAME);
    return -ENOMEM;
  }
  memcpy(device.s, s, device.len);
  device.sep_table = NULL;
  device.sep_count = 0;
  device.sep_table_ready = 0;

  err = alloc_chrdev_region(&device.devno, 0, 1, DEVNAME);
  if (err < 0) {
    printk(KERN_ERR "%s: alloc_chrdev_region() failed\n", DEVNAME);
    kfree(device.s);
    device.s = NULL;
    return err;
  }

  cdev_init(&device.cdev, &ops);
  device.cdev.owner = THIS_MODULE;
  err = cdev_add(&device.cdev, device.devno, 1);
  if (err) {
    printk(KERN_ERR "%s: cdev_add() failed\n", DEVNAME);
    unregister_chrdev_region(device.devno, 1);
    kfree(device.s);
    kfree(device.sep_table);
    device.s = NULL;
    device.sep_table = NULL;
    return err;
  }

  printk(KERN_INFO "%s: init\n", DEVNAME);
  return 0;
}

static void __exit my_exit(void) {
  cdev_del(&device.cdev);
  unregister_chrdev_region(device.devno, 1);
  kfree(device.s);
  kfree(device.sep_table);
  device.s = NULL;
  device.sep_table = NULL;
  printk(KERN_INFO "%s: exit\n", DEVNAME);
}

module_init(my_init);
module_exit(my_exit);
