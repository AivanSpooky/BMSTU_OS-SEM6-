#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/interrupt.h>
#include <linux/slab.h>
#include <asm/io.h>
#include <linux/stddef.h>
#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/time.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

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

static struct workqueue_struct *my_wq;
static struct work_struct work1;
static struct work_struct work2;
static char buffer[BUF_SIZE];
static int current_key_code = 0;
static ktime_t start_time;
static u64 total_time = 0;

static int my_proc_show(struct seq_file *m, void *v)
{
    seq_printf(m, "Last pressed key: %s\n", buffer);
    seq_printf(m, "Time: %llu\n", total_time);
    return 0;
}

static int proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, my_proc_show, NULL);
}

static const struct proc_ops proc_fops = {
    .proc_open = proc_open,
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

void work1_func(struct work_struct *work)
{
    int code = current_key_code;
    printk(KERN_INFO "+: work1 begin");

    if ((code >= 0x47 && code <= 0x53) || code == 0x1C) {
        goto fend;
    }

    if (code & 0x80) {
        goto fend;
    }

    code &= 0x7F;
    if (code >= 0 && code < sizeof(ascii) / sizeof(ascii[0])) {
        printk(KERN_INFO "+: Key pressed: %s (code=0x%02x)", ascii[code], code);
        snprintf(buffer, sizeof(buffer), "%s (code=0x%02x)", ascii[code], code);
    } else {
        printk(KERN_INFO "+: Unknown key code: 0x%02x", code);
        snprintf(buffer, sizeof(buffer), "Unknown (code=0x%02x)", code);
    }
fend:
    printk(KERN_INFO "+: work1 end");
    end();
}

void work2_func(struct work_struct *work)
{
    printk(KERN_INFO "+: work2 sleep begin");
    //msleep(10);
    printk(KERN_INFO "+: work2 sleep end");
}

irqreturn_t my_irq_handler(int irq, void *dev)
{
    int code;
    printk(KERN_INFO "+: my_irq_handler");

    if (irq == IRQ_NO)
    {
        printk(KERN_INFO "+: called by keyboard_irq");
        code = inb(0x60);
        printk(KERN_INFO "+: key code is %d", code);

        current_key_code = code;
        start();
        queue_work(my_wq, &work1);
        queue_work(my_wq, &work2);

        return IRQ_HANDLED;
    }

    return IRQ_NONE;
}

static int __init my_workqueue_init(void)
{
    int ret;
    printk(KERN_INFO "+: INIT");
    ret = request_irq(IRQ_NO, my_irq_handler, IRQF_SHARED,
                      "my_irq_handler_wq", (void *)my_irq_handler);
    if (ret) {
        printk(KERN_ERR "+: request_irq error");
        return ret;
    }
    my_wq = alloc_workqueue("my_wq", __WQ_LEGACY | WQ_MEM_RECLAIM, 1);
    if (!my_wq) {
        printk(KERN_ERR "+: create queue error");
        free_irq(IRQ_NO, (void *)my_irq_handler);
        return -ENOMEM;
    }

    INIT_WORK(&work1, work1_func);
    INIT_WORK(&work2, work2_func);
    buffer[0] = '\0';
    proc_create("keyboard_wq", 0, NULL, &proc_fops);
    printk(KERN_INFO "+: LOADED");
    return 0;
}

static void __exit my_workqueue_exit(void)
{
    printk(KERN_INFO "+: EXIT");

    synchronize_irq(IRQ_NO);
    free_irq(IRQ_NO, (void *)my_irq_handler);
    remove_proc_entry("keyboard_wq", NULL);
    flush_workqueue(my_wq);
    destroy_workqueue(my_wq);

    printk(KERN_INFO "+: UNLOADED");
}

module_init(my_workqueue_init);
module_exit(my_workqueue_exit);
