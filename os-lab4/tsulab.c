#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/init.h>
#include <linux/workqueue.h>
#include <linux/random.h>
#include <linux/delay.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h> 
#include <linux/seq_file.h>

static struct workqueue_struct *queue;
static DEFINE_MUTEX(work_mutex);
struct lab_work{
    struct work_struct work;
    unsigned int id;
    unsigned int stages;
    unsigned int completed;
    bool started;
};
static struct proc_dir_entry *proc_file;
static struct lab_work items[5];

static int procfile_show(struct seq_file *m, void *v)
{
    const char *msg;
    mutex_lock(&work_mutex);
    for (int i = 0; i < 5; ++i){
        if(!items[i].started){
            msg = "PENDING";
        }
        else{
            if (items[i].completed < items[i].stages){
                msg = "RUNNING";
            }
            else{
                msg = "COMPLETED";
            }
        }
        seq_printf(m, "Work %u: %u/%u %s\n",
           items[i].id,
           items[i].completed,
           items[i].stages,
           msg);
    }
    mutex_unlock(&work_mutex);
    return 0;
}
static int procfile_open(struct inode *inode, struct file *file)
{
    return single_open(file, procfile_show, NULL);
}

static void lab_work_handler(struct work_struct *work){
    struct lab_work *item;
    unsigned int stage;
    item = container_of(work, struct lab_work, work);
    mutex_lock(&work_mutex);
    item->started = true;
    mutex_unlock(&work_mutex);
    for (stage = 0; stage < item->stages; ++stage) {
        pr_info("work %u: stage %u/%u\n",
        item->id, stage + 1, item->stages);
        msleep(1000);
        mutex_lock(&work_mutex);
        item->completed = stage + 1;
        mutex_unlock(&work_mutex);
    }
}
static const struct proc_ops proc_file_ops = {
    .proc_open    = procfile_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};


static int __init tsulab_init(void){
    queue = alloc_workqueue("tsulab_queue", WQ_UNBOUND, 2);
    if (!queue)
        return -ENOMEM;
    pr_info("TSULAB: workqueue created\n");
    for (int i = 0; i < 5; ++i){
        items[i].id = i+1;
        items[i].stages = get_random_u32_below(4)+2;
        items[i].completed = 0;
        items[i].started = false;
        INIT_WORK(&items[i].work, lab_work_handler);
    }
    proc_file = proc_create("tsulab", 0444, NULL, &proc_file_ops);
    if(!proc_file){
        destroy_workqueue(queue);
        return -ENOMEM;
    }
    for (int i = 0; i < 5; ++i) {
        queue_work(queue, &items[i].work);
    }
    return 0;
}

static void __exit tsulab_exit(void){
    proc_remove(proc_file);
    flush_workqueue(queue);
    for (int i = 0; i < 5; ++i){
        pr_info("work %u completed: %u/%u stages\n",
        items[i].id, items[i].completed, items[i].stages);
    }
    destroy_workqueue(queue);
    pr_info("TSULAB: all works completed, workqueue destroyed\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);   
MODULE_LICENSE("GPL");