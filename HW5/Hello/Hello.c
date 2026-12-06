#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("BSU CS 452 HW5");
MODULE_AUTHOR("zacharyjohnston324@u.boisestate.edu>");

#define SEP_TABLE_SIZE 6

typedef struct Device {
  dev_t devno;
  struct cdev cdev;
  char *s;
  char *sep_table; //seperator table
} Device;			/* per-init() data */

typedef struct File {
  char *s;
  int eof_signaled;
} File;				/* per-open() data */

static Device device;

static int open(struct inode *inode, struct file *filp) {
  File *file=(File *)kmalloc(sizeof(*file),GFP_KERNEL);
  if (!file) {
    printk(KERN_ERR "%s: kmalloc() failed\n",DEVNAME);
    return -ENOMEM;
  }
  file->s=(char *)kmalloc(strlen(device.s)+1,GFP_KERNEL);
  if (!file->s) {
    printk(KERN_ERR "%s: kmalloc() failed\n",DEVNAME);
    kfree(file);
    return -ENOMEM;
  }
  strcpy(file->s,device.s);
  filp->private_data=file;
  file->eof_signaled = 0; //Should be allocated alongside the file shouldn't need to be freed
  return 0;
}

static int release(struct inode *inode, struct file *filp) {
  File *file=filp->private_data;
  kfree(file->s);
  kfree(file);
  return 0;
}

static ssize_t read(struct file *filp,
    char *buf,
    size_t count,
    loff_t *f_pos) { 
  size_t read_len;
  File *file=filp->private_data; // Opens file
  char *p=file->s+*f_pos;       // where we left off
  int n=strlen(p);
  // New ending procedure
  if (n==0) {
    if(!file->eof_signaled){
      file->eof_signaled = 1;
      return 0; //Begin eof
    }
    return -1; // done
  }        
  if (n>count) n=count;         // too much
  if (copy_to_user(buf,p,n)) {
    printk(KERN_ERR "%s: copy_to_user() failed\n",DEVNAME);
    return -EFAULT;
  }
  *f_pos+=n;                    // where to continue
  while(n < count) {
    
  }
  
  return n;
}

static long ioctl(struct file *filp,
    unsigned int cmd,
    unsigned long arg) {
  return 0;
}

static struct file_operations ops={
  .open=open,
  .release=release,
  .read=read,
  .unlocked_ioctl=ioctl,
  .owner=THIS_MODULE
};

static int __init my_init(void) {
  //Load s with something
  const char *s="Hello world!\n";
  int err;
  device.s=(char *)kmalloc(strlen(s)+1,GFP_KERNEL);
  if (!device.s) {
    printk(KERN_ERR "%s: kmalloc() failed\n",DEVNAME);
    return -ENOMEM;
  }
  strcpy(device.s,s);

  //Seperator Table initialization
  const char sep[] = {' ', ':', ';', ',' , '\t', '\n'};
  int i;
  device.sep_table = (char *)kmalloc(sizeof(char) * SEP_TABLE_SIZE, GFP_KERNEL); // Seperator table allocation
  if (!device.sep_table) {
    printk(KERN_ERR "%s: kmalloc() failed\n",DEVNAME);
    return -ENOMEM;
  }
  strcpy(device.sep_table, sep);

  // Begin Device Init
  err=alloc_chrdev_region(&device.devno,0,1,DEVNAME);
  if (err<0) {
    printk(KERN_ERR "%s: alloc_chrdev_region() failed\n",DEVNAME);
    kfree(device.s);
    return err;
  }

  cdev_init(&device.cdev,&ops);
  device.cdev.owner=THIS_MODULE;
  err=cdev_add(&device.cdev,device.devno,1);
  if (err) {
    printk(KERN_ERR "%s: cdev_add() failed\n",DEVNAME);
    unregister_chrdev_region(device.devno,1);
    kfree(device.s);
    return err;
  }
  printk(KERN_INFO "%s: init\n",DEVNAME);
  return 0;
}

static void __exit my_exit(void) {
  cdev_del(&device.cdev);
  unregister_chrdev_region(device.devno,1);
  kfree(device.s);
  kfree(device.sep_table); //Seperator table free
  printk(KERN_INFO "%s: exit\n",DEVNAME);
}

module_init(my_init);
module_exit(my_exit);
