#include <linux/init.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/pid.h>
#include <linux/sched.h>
#include <linux/slab.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("IVAN SMIRNOV");
MODULE_DESCRIPTION("Process information viewer");
MODULE_VERSION("0.5");

#define DIRNAME   "fortuneSeqDir"
#define FILENAME  "fortuneSeqFile"
#define SYMLINK   "fortuneSeqLink"
#define FILEPATH  DIRNAME "/" FILENAME
#define PID_BUF_SIZE   16

static struct proc_dir_entry *fortune_dir;
static struct proc_dir_entry *fortune_file;
static struct proc_dir_entry *fortune_link;
static pid_t stored_pid = -1;

struct iter_state {
    loff_t pos;
    struct task_struct *task;
};

static void *my_start(struct seq_file *m, loff_t *pos)
{
    struct iter_state *state;

    printk(KERN_ERR "START: m=%p, v=%p, pos=%lld\n",
           m, pos, *pos);

    if (stored_pid <= 0 || *pos > 0) {
        return NULL;
    }

    state = kmalloc(sizeof(struct iter_state), GFP_KERNEL);
    if (!state) {
        return NULL;
    }

    state->pos = *pos;

    struct pid *pid_struct = find_get_pid(stored_pid);
    state->task = pid_task(pid_struct, PIDTYPE_PID);
    put_pid(pid_struct);

    if (!state->task) {
        kfree(state);
        return NULL;
    }

    return state;
}

static void *my_next(struct seq_file *m, void *v, loff_t *pos)
{
    printk(KERN_ERR "NEXT: m=%p, v=%p, pos_ptr=%p, pos=%lld\n", m, v, pos, *pos);

    struct iter_state *state = v;

    (*pos)++;
    //printk(KERN_INFO "NEXT: new_pos=%lld\n", *pos);
    kfree(state);
    return NULL;
}

static void my_stop(struct seq_file *m, void *v)
{
    printk(KERN_ERR "STOP: m=%p, v=%p\n", m, v);

    if (v) {
        kfree(v);
    }
}

static int my_show(struct seq_file *m, void *v)
{
    struct iter_state *state = v;
    printk(KERN_ERR "SHOW: m=%p, v=%p, pos=%lld\n");

    if (!state || !state->task) {
        return 0;
    }

    struct task_struct *task = state->task;
    int policy_num;
    const char *policy_name;

    seq_printf(m, "PID: %d\n", task->pid);
    seq_printf(m, "COMM: %s\n", task->comm);
    seq_printf(m, "PPID: %d\n", task->real_parent->pid);
    seq_printf(m, "TGID: %d\n", task->tgid);
    seq_printf(m, "STATE: %ld\n", task->__state);
    seq_printf(m, "FLAGS: 0x%x\n", task->flags);
    seq_printf(m, "POLICY: %d\n", task->policy);
    seq_printf(m, "PRIO: %d\n", task->prio);
    seq_printf(m, "NICE: %d\n", task_nice(task));
    seq_printf(m, "NUM_THREADS: %d\n", task->signal->nr_threads);
    seq_printf(m, "TOTAL_VM: %lu\n", task->mm ? task->mm->total_vm : 0UL);
    seq_printf(m, "START_TIME: %llu\n", task->start_time);

    return 0;
}

static ssize_t my_read(struct file *file, char __user *buf,
                      size_t count, loff_t *ppos)
{
    printk(KERN_ERR "READ");
    return seq_read(file, buf, count, ppos);
}

static int my_release(struct inode *inode, struct file *file)
{
    printk(KERN_ERR "RELEASE");
    return seq_release(inode, file);
}

static ssize_t my_write(struct file *file,
                       const char __user *ubuf,
                       size_t len, loff_t *ppos)
{
    printk(KERN_ERR "WRITE");
    char buf[PID_BUF_SIZE];
    long pid;

    if (len == 0 || len >= PID_BUF_SIZE) {
        return -EINVAL;
    }
    if (copy_from_user(buf, ubuf, len)) {
        return -EFAULT;
    }

    buf[len] = '\0';
    if (kstrtol(buf, 10, &pid) < 0 || pid <= 0) {
        return -EINVAL;
    }

    stored_pid = (pid_t)pid;
    *ppos = len;
    return len;
}

static const struct seq_operations seq_ops = {
    .start = my_start,
    .next  = my_next,
    .stop  = my_stop,
    .show  = my_show
};

static int my_open(struct inode *inode, struct file *file)
{
    printk(KERN_ERR "OPEN");
    return seq_open(file, &seq_ops);
}

static const struct proc_ops fops = {
    .proc_open    = my_open,
    .proc_read    = my_read,
    .proc_write   = my_write,
    .proc_release = my_release
};

static int __init fortune_init(void)
{
    printk(KERN_ERR "INIT");
    fortune_dir = proc_mkdir(DIRNAME, NULL);
    if (!fortune_dir) {
        return -ENOMEM;
    }

    fortune_file = proc_create(FILENAME, 0666, fortune_dir, &fops);
    if (!fortune_file) {
        remove_proc_entry(DIRNAME, NULL);
        return -ENOMEM;
    }

    fortune_link = proc_symlink(SYMLINK, NULL, FILEPATH);
    if (!fortune_link) {
        remove_proc_entry(FILENAME, fortune_dir);
        remove_proc_entry(DIRNAME, NULL);
        return -ENOMEM;
    }

    return 0;
}

static void __exit fortune_exit(void)
{
    if (fortune_link)
        remove_proc_entry(SYMLINK, NULL);
    if (fortune_file)
        remove_proc_entry(FILENAME, fortune_dir);
    if (fortune_dir)
        remove_proc_entry(DIRNAME, NULL);
}

module_init(fortune_init);
module_exit(fortune_exit);
