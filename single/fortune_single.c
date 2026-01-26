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

#define DIRNAME   "fortuneSeqDir"
#define FILENAME  "fortuneSeqFile"
#define SYMLINK   "fortuneSeqLink"
#define FILEPATH  DIRNAME "/" FILENAME
#define PID_BUF_SIZE   16

static struct proc_dir_entry *dir;
static struct proc_dir_entry *file;
static struct proc_dir_entry *link;
static pid_t stored_pid = -1;

static const char *get_sched_policy(struct task_struct *task, int *policy_num)
{
    *policy_num = task->policy;
    switch (*policy_num) {
        case SCHED_NORMAL: return "SCHED_NORMAL/OTHER";
        case SCHED_FIFO: return "SCHED_FIFO";
        case SCHED_RR: return "SCHED_RR";
        case SCHED_BATCH: return "SCHED_BATCH";
        case SCHED_IDLE: return "SCHED_IDLE";
        case SCHED_DEADLINE: return "SCHED_DEADLINE";
        default: return "UNKNOWN";
    }
}

static int my_seq_show(struct seq_file *m, void *v)
{
    struct pid *pid_struct;
    struct task_struct *task;

    printk(KERN_ERR "+ SHOW called\n");

    if (stored_pid <= 0) {
        return 0;
    }

    pid_struct = find_get_pid(stored_pid);
    task = pid_task(pid_struct, PIDTYPE_PID);
    put_pid(pid_struct);

    if (!task) {
        return 0;
    }

    int policy_num;
    const char *policy_name = get_sched_policy(task, &policy_num);

    seq_printf(m, "PID: %d\n", task->pid);
    seq_printf(m, "COMM: %s\n", task->comm);
    seq_printf(m, "PPID: %d\n", task->real_parent->pid);
    seq_printf(m, "TGID: %d\n", task->tgid);
    seq_printf(m, "STATE: %ld\n", task->__state);
    seq_printf(m, "FLAGS: 0x%x\n", task->flags);
    seq_printf(m, "POLICY: %d (%s)\n", policy_num, policy_name);
    seq_printf(m, "PRIO: %d\n", task->prio);
    seq_printf(m, "NICE: %d\n", task_nice(task));
    seq_printf(m, "NUM_THREADS: %d\n", task->signal->nr_threads);
    seq_printf(m, "TOTAL_VM: %lu\n", task->mm ? task->mm->total_vm : 0UL);
    seq_printf(m, "START_TIME: %llu\n", task->start_time);

    return 0;
}

static int my_seq_open(struct inode *inode, struct file *file)
{
    printk(KERN_ERR "+ OPEN called\n");
    return single_open(file, my_seq_show, NULL);
}

static ssize_t my_seq_write(struct file *file,
                          const char __user *buf,
                          size_t len, loff_t *ppos)
{
    char pid_buf[PID_BUF_SIZE];
    long pid;

    printk(KERN_ERR "+ WRITE called: len=%zu\n", len);

    if (len == 0 || len >= PID_BUF_SIZE) {
        printk(KERN_ERR "+ invalid length %zu\n", len);
        return -EINVAL;
    }

    if (copy_from_user(pid_buf, buf, len)) {
        printk(KERN_ERR "+ copy_from_user failed\n");
        return -EFAULT;
    }
    pid_buf[len] = '\0';

    if (kstrtol(pid_buf, 10, &pid) < 0 || pid <= 0) {
        printk(KERN_ERR "+ invalid pid '%s'\n", pid_buf);
        return -EINVAL;
    }

    stored_pid = (pid_t)pid;
    *ppos = len;
    //printk(KERN_ERR "+ stored_pid set to %d\n", stored_pid);
    return len;
}

static ssize_t my_seq_read(struct file *file, char __user *buf, size_t len, loff_t *ppos)
{
    printk(KERN_ERR "+ READ called: pos=%lld\n", *ppos);
    return seq_read(file, buf, len, ppos);
}

static int my_seq_release(struct inode *inode, struct file *file)
{
    printk(KERN_ERR "+ RELEASE called\n");
    return single_release(inode, file);
}

static const struct proc_ops my_seq_fops = {
    .proc_open    = my_seq_open,
    .proc_read    = my_seq_read,
    .proc_write   = my_seq_write,
    .proc_release = my_seq_release,
};

static void my_cleanup(void)
{
    if (link) remove_proc_entry(SYMLINK, NULL);
    if (file) remove_proc_entry(FILENAME, dir);
    if (dir) remove_proc_entry(DIRNAME, NULL);
}

static int __init my_seq_init(void)
{
    printk(KERN_ERR "+ INIT called\n");

    dir = proc_mkdir(DIRNAME, NULL);
    if (!dir) {
        printk(KERN_ERR "+ proc_mkdir failed\n");
        return -ENOMEM;
    }

    file = proc_create(FILENAME, 0666, dir, &my_seq_fops);
    if (!file) {
        my_cleanup();
        printk(KERN_ERR "+ proc_create failed\n");
        return -ENOMEM;
    }

    link = proc_symlink(SYMLINK, NULL, FILEPATH);
    if (!link) {
        my_cleanup();
        printk(KERN_ERR "+ proc_symlink failed\n");
        return -ENOMEM;
    }
    return 0;
}

static void __exit my_seq_exit(void)
{
    my_cleanup();
    printk(KERN_ERR "+ EXIT called\n");
}

module_init(my_seq_init);
module_exit(my_seq_exit);
