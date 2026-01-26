#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/slab.h>
#include <asm/atomic.h>
#include <linux/sched.h>
#include <linux/fs_struct.h>
#include <linux/seq_file.h>
#include <linux/vmalloc.h>
#include <linux/version.h>
#include <linux/time.h>
#include <asm/io.h>
#include <linux/proc_fs.h>
#include <linux/jiffies.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("IVAN SMIRNOV");

#define IRQ_NO 1
#define BUF_SIZE 128

char *ascii[] = {
    /* 0x00 */ "None",
    /* 0x01 */ "Esc",
    /* 0x02 */ "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=",
    /* 0x0E */ "Backspace",
    /* 0x0F */ "Tab",
    /* 0x10 */ "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]",
    /* 0x1C */ "Enter",
    /* 0x1D */ "Left Ctrl",
    /* 0x1E */ "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'",
    /* 0x2A */ "`",
    /* 0x2B */ "Left Shift",
    /* 0x2C */ "\\", "Z", "X", "C", "V", "B", "N", "M", ",", ".", "/",
    /* 0x37 */ "Right Shift",
    /* 0x38 */ "Keypad *",
    /* 0x39 */ "Left Alt",
    /* 0x3A */ "Space",
    /* 0x3B */ "Caps Lock",
    /* 0x3C */ "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10"
};

static struct tasklet_struct *tasklet = NULL;
static char buffer[BUF_SIZE];
static ktime_t start_time;
static u64 total_time = 0;

static int my_proc_show(struct seq_file *m, void *v) {
    seq_printf(m, "Last pressed key: %s\n", buffer);
    seq_printf(m, "Time: %llu\n", total_time);
    return 0;
}

static int my_proc_open(struct inode *inode, struct file *file) {
    return single_open(file, my_proc_show, NULL);
}

static const struct proc_ops proc_fops = {
    .proc_open = my_proc_open,
    .proc_read = seq_read,
    .proc_release = single_release,
};

static inline void start(void) {
    start_time = ktime_get();
}

static inline void end(void) {
    ktime_t end_time = ktime_get();
    total_time = ktime_to_ns(ktime_sub(end_time, start_time));
}

void my_tasklet_fun(unsigned long data)
{
    int code = inb(0x60);
    char *key_event;

    if ((code >= 0x47 && code <= 0x53) || code == 0x1C) {
        goto fend;
    }
    if (code & 0x80) {
        goto fend;
    }

    key_event = "pressed";
    code &= 0x7F;
    if (code >= 0 && code < sizeof(ascii)/sizeof(ascii[0])) {
        printk(KERN_INFO "+ INFO: Key %s: %s (code=0x%02x)\n",
               key_event, ascii[code], code);
        snprintf(buffer, sizeof(buffer), "%s (code=0x%02x)", ascii[code], code);
    } else {
        printk(KERN_INFO "+ INFO: Unknown key code: 0x%02x\n", code);
    }
fend:
    end();
}

static irqreturn_t my_irq_handler(int irq, void *dev_id)
{
    if (irq == IRQ_NO)
    {
        start();
        tasklet_schedule(tasklet);
        return IRQ_HANDLED;
    }
    return IRQ_NONE;
}

static int __init my_init(void)
{
    int ret = request_irq(IRQ_NO, my_irq_handler, IRQF_SHARED, "my_irq_handler", (void *)(my_irq_handler));
    if (ret)
    {
        printk(KERN_ERR "+ ERR: request_irq\n");
        return ret;
    }

    buffer[0] = '\0';

    tasklet = kmalloc(sizeof(struct tasklet_struct), GFP_KERNEL);
    if (!tasklet)
    {
        printk(KERN_ERR "+ ERR: kmalloc tasklet\n");
        free_irq(IRQ_NO, (void *)(my_irq_handler));
        return -ENOMEM;
    }
    tasklet_init(tasklet, my_tasklet_fun, 0);

    proc_create("keyboard", 0, NULL, &proc_fops);
    printk(KERN_INFO "+ INIT\n");
    return 0;
}

static void __exit my_exit(void)
{
    remove_proc_entry("keyboard", NULL);
    tasklet_kill(tasklet);
    kfree(tasklet);
    free_irq(IRQ_NO, (void *)(my_irq_handler));
    printk(KERN_INFO "+ EXIT\n");
}

module_init(my_init);
module_exit(my_exit);
