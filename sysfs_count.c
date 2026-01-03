#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <asm/atomic.h>
#include <linux/types.h>
#include <linux/platform_device.h>
#include <linux/interrupt.h>
#include <linux/input.h>

MODULE_AUTHOR("Ankit");
MODULE_DESCRIPTION("Count-with-key");
MODULE_LICENSE("GPL");
MODULE_VERSION("0.1");

#define SYSFS_FILE counter
#define IRQ_LINE 1
#define DATA_REG 0x60

static atomic_t count = ATOMIC_INIT(0);

static int initial_count = 0;
module_param(initial_count, int, 0644);
MODULE_PARM_DESC(initial_count, "Initial counter value");

static ssize_t counter_show(struct device *dev, struct device_attribute *attr,
                            char *buf)
{
    int ret;
    ret = snprintf(buf, sizeof(atomic_t), "%d", atomic_read(&count));
    return ret;
}

DEVICE_ATTR_RO(SYSFS_FILE);

static irqreturn_t counter_key(int irq, void *data)
{
    unsigned char scancode = inb(DATA_REG);
    if (scancode == 0xe0)
    {
        atomic_add(1, (atomic_t *)&count);
        return IRQ_HANDLED;
    }
    return IRQ_NONE;
}

static struct platform_device *counter_platform;
static struct input_dev *input_dev;

static int __init sysfs_simple_intf_init(void)
{
    int ret = 0;

    if (unlikely(!IS_ENABLED(CONFIG_SYSFS)))
    {
        pr_warn("sysfs unsupported! Aborting.....\n");
        return -EINVAL;
    }

#define PLATFORM_NAME "counter__platform"
    counter_platform = platform_device_register_simple(PLATFORM_NAME, -1, NULL, 0);
    if (IS_ERR(counter_platform))
    {
        ret = PTR_ERR(counter_platform);
        pr_info("error (%d) registering our platform device, aborting\n", ret);
        goto out;
    }

    input_dev = devm_input_allocate_device(&counter_platform->dev);
    if (!input_dev)
    {
        ret = -ENOMEM;
        pr_err("devm_input_allocate_device failed: %d", ret);
        goto out1;
    }

    ret = input_register_device(input_dev);
    if (ret)
    {
        pr_err("input_register_device failed: %d", ret);
        goto out1;
    }
    set_bit(EV_KEY, input_dev->evbit);

    ret = device_create_file(&counter_platform->dev, &dev_attr_SYSFS_FILE);
    if (ret)
    {
        pr_info("device_create_file [1] failed (%d), aborting now\n", ret);
        goto out2;
    }

    atomic_set(&count, initial_count);

    pr_info("initialized\n");
    return 0;

// out3:
//     device_remove_file(&counter_platform->dev, &dev_attr_SYSFS_FILE);
out2:
    input_unregister_device(input_dev);
out1:
    platform_device_unregister(counter_platform);
out:
    return ret;
}

static void __exit sysfs_simple_intf_cleanup(void)
{
    device_remove_file(&counter_platform->dev, &dev_attr_SYSFS_FILE);
    input_unregister_device(input_dev);
    platform_device_unregister(counter_platform);
    pr_info("removed\n");
}

module_init(sysfs_simple_intf_init);
module_exit(sysfs_simple_intf_cleanup);
