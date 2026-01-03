#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <asm/atomic.h>
#include <linux/types.h>
#include <linux/platform_device.h>
#include <linux/input.h>
#include <linux/string.h>
#include <linux/uaccess.h>

MODULE_AUTHOR("Ankit");
MODULE_DESCRIPTION("count_val-with-key");
MODULE_LICENSE("GPL");
MODULE_VERSION("0.1");

#define SYSFS_FILE counter

static atomic_t count_val = ATOMIC_INIT(0);

static int initial_count = 0;
module_param(initial_count, int, 0644);
MODULE_PARM_DESC(initial_count, "Initial counter value");

static ssize_t counter_show(struct device *dev, struct device_attribute *attr,
                            char *buf)
{
    int ret;
    ret = snprintf(buf, sizeof(atomic_t), "%d", atomic_read(&count_val));
    return ret;
}

static ssize_t counter_store(struct device *dev, struct device_attribute *attr,
			   const char *buf, size_t count)
{
    int ret, val;

    pr_info("buf: %s, count : %d\n", buf, (int)count);

    ret = kstrtoint(buf, 0, &val);
    if (ret) {
        pr_err("kstrtoint failed: %d\n", ret);
        return ret;
    }
    if (val < 0) {
        pr_info("-ve value not allowed: val: %d\n", val);
        return -EINVAL;
    }
    atomic_set((atomic_t *)&count_val, val);
    return count;
}

DEVICE_ATTR_RW(SYSFS_FILE);

static struct platform_device *counter_platform;

static void counter_event(struct input_handle *handle,
                          unsigned int type, unsigned int code, int value)
{
    if (value != 1)
        return;
    if (type == EV_KEY && code == KEY_RIGHTALT)
    {
        atomic_add(1, (atomic_t *)&count_val);
    }
}

static int counter_connect(struct input_handler *handler,
                           struct input_dev *dev,
                           const struct input_device_id *id)
{
    struct input_handle *handle;
    int ret;

    handle = kzalloc(sizeof(struct input_handle), GFP_KERNEL);
    if (!handle)
        return -ENOMEM;

    handle->dev = dev;
    handle->handler = handler;
    handle->name = "counter";

    ret = input_register_handle(handle);
    if (ret)
    {
        pr_err("Failed to register input power handler, error %d\n",
               ret);
        kfree(handle);
        return ret;
    }

    ret = input_open_device(handle);
    if (ret)
    {
        pr_err("Failed to open input power device, error %d\n", ret);
        input_unregister_handle(handle);
        kfree(handle);
        return ret;
    }
    pr_debug("connected\n");
    return 0;
}

static void counter_disconnect(struct input_handle *handle)
{
    input_close_device(handle);
    input_unregister_handle(handle);
    kfree(handle);
}

static const struct input_device_id counter_ids[] = {
    {
        .flags = INPUT_DEVICE_ID_MATCH_KEYBIT,
        .keybit = {[BIT_WORD(KEY_RIGHTALT)] = BIT_MASK(KEY_RIGHTALT)},
    },
    {},
};

static struct input_handler counter_handler = {
    .event = counter_event,
    .connect = counter_connect,
    .disconnect = counter_disconnect,
    .name = "counter",
    .id_table = counter_ids,
};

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

    ret = device_create_file(&counter_platform->dev, &dev_attr_SYSFS_FILE);
    if (ret)
    {
        pr_info("device_create_file [1] failed (%d), aborting now\n", ret);
        goto out1;
    }

    ret = input_register_handler(&counter_handler);
    if (ret)
    {
        pr_err("input_register_handler failed");
        goto out2;
    }
    atomic_set(&count_val, initial_count);

    pr_info("initialized\n");
    return 0;

out2:
    device_remove_file(&counter_platform->dev, &dev_attr_SYSFS_FILE);
out1:
    platform_device_unregister(counter_platform);
out:
    return ret;
}

static void __exit sysfs_simple_intf_cleanup(void)
{
    device_remove_file(&counter_platform->dev, &dev_attr_SYSFS_FILE);
    input_unregister_handler(&counter_handler);
    platform_device_unregister(counter_platform);
    pr_info("removed\n");
}

module_init(sysfs_simple_intf_init);
module_exit(sysfs_simple_intf_cleanup);
