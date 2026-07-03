// mutex_demo.c

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/mutex.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/sched/signal.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("OpenAI");
MODULE_DESCRIPTION("Mutex Lock Demo");
MODULE_VERSION("1.0");

/* Driver private context */
struct mydrv_priv {
    int shared_counter;
    struct mutex mymtx;
};

static struct mydrv_priv drvctx;

static struct task_struct *thread1;
static struct task_struct *thread2;

/* Thread using mutex_lock() */
static int worker_lock(void *data)
{
    while (!kthread_should_stop()) {

        printk(KERN_INFO "T1: waiting for mutex\n");

        mutex_lock(&drvctx.mymtx);

        printk(KERN_INFO
               "T1: acquired mutex, counter=%d\n",
               drvctx.shared_counter);

        drvctx.shared_counter++;

        msleep(1000);   /* simulate critical work */

        printk(KERN_INFO
               "T1: releasing mutex, counter=%d\n",
               drvctx.shared_counter);

        mutex_unlock(&drvctx.mymtx);

        msleep(500);
    }

    return 0;
}

/* Thread using mutex_lock_interruptible() */
static int worker_interruptible(void *data)
{
    int ret;

    while (!kthread_should_stop()) {

        printk(KERN_INFO "T2: waiting for mutex (interruptible)\n");

        ret = mutex_lock_interruptible(&drvctx.mymtx);

        if (ret) {
            printk(KERN_INFO
                   "T2: interrupted while waiting\n");
            continue;
        }

        printk(KERN_INFO
               "T2: acquired mutex, counter=%d\n",
               drvctx.shared_counter);

        drvctx.shared_counter++;

        msleep(500);    /* critical section */

        printk(KERN_INFO
               "T2: releasing mutex, counter=%d\n",
               drvctx.shared_counter);

        mutex_unlock(&drvctx.mymtx);

        msleep(500);
    }

    return 0;
}

static int __init mutex_demo_init(void)
{
    printk(KERN_INFO "Mutex Demo: Module Loaded\n");

    drvctx.shared_counter = 0;

    /* Initialize mutex */
    mutex_init(&drvctx.mymtx);

    printk(KERN_INFO "Mutex initialized\n");

    thread1 = kthread_run(worker_lock,
                          NULL,
                          "mutex_thread1");

    if (IS_ERR(thread1)) {
        printk(KERN_ERR "Failed to create thread1\n");
        return PTR_ERR(thread1);
    }

    thread2 = kthread_run(worker_interruptible,
                          NULL,
                          "mutex_thread2");

    if (IS_ERR(thread2)) {
        kthread_stop(thread1);
        printk(KERN_ERR "Failed to create thread2\n");
        return PTR_ERR(thread2);
    }

    return 0;
}

static void __exit mutex_demo_exit(void)
{
    printk(KERN_INFO "Mutex Demo: Exiting\n");

    if (thread1)
        kthread_stop(thread1);

    if (thread2)
        kthread_stop(thread2);

    /*
     * Destroy mutex.
     * Effective mainly when CONFIG_DEBUG_MUTEXES=y
     */
    mutex_destroy(&drvctx.mymtx);

    printk(KERN_INFO
           "Final Counter Value = %d\n",
           drvctx.shared_counter);

    printk(KERN_INFO "Mutex Demo: Module Unloaded\n");
}

module_init(mutex_demo_init);
module_exit(mutex_demo_exit);
