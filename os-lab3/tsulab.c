#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/version.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/mm.h>

static ssize_t procfile_read(struct file *file, char __user *buffer, size_t buffer_length, loff_t *offset){
    struct sysinfo info;
    size_t length;
    si_meminfo(&info);
    unsigned long memory = info.freeram * info.mem_unit / (1024*1024);
    char text[64];
    snprintf(text, sizeof(text), "Free RAM: %lu MiB\n", memory);

    if (*offset < 0)
        return -EINVAL;

    if (*offset >= strlen(text))
        return 0;   

    char* ptr = text + *offset;
    length = min(strlen(ptr), buffer_length);
    if (copy_to_user(buffer, ptr, length))
        return -EFAULT;
    *offset += length;
    return length;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
    static const struct proc_ops proc_file_ops = {.proc_read = procfile_read,};
#else
    static const struct file_operations proc_file_ops = {.read = procfile_read,};
#endif

static struct proc_dir_entry *proc_file;

static int __init tsulab_init(void){
    proc_file = proc_create("tsulab", 0444, NULL, &proc_file_ops);
    if (!proc_file)
        return -ENOMEM;
    pr_info("Welcome to the Tomsk State University\n");
    return 0;
}

static void __exit tsulab_exit(void){
    proc_remove(proc_file);
    pr_info("/proc/tsulab removed\n");
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);   
MODULE_LICENSE("GPL");