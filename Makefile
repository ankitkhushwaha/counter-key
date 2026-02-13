TARGET_MODULE := sysfs_count
MODULE_NAME = $(TARGET_MODULE).ko
SYNC_FILE = sync_count.sh

USR_LINUX_DIR = /lib/modules/$(shell uname -r)

# ccflags-y += -DDEBUG

UUID = $(shell jq -r '.uuid' gnome-extension/metadata.json)
EXTENSION_DIR = /home/ankit/.local/share/gnome-shell/extensions/$(UUID)
MODULE_DIR = /var/local/sysfs_count
COUNT_FILE = $(MODULE_DIR)/counter.txt
COUNTER_VALUE = $(shell grep -o '^[0-9]\+' $(COUNT_FILE) 2>/dev/null || echo 0)

ifneq ($(KERNELRELEASE),)
    obj-m := $(TARGET_MODULE).o
else
    BUILDSYSTEM_DIR := /lib/modules/$(shell uname -r)/build
    PWD := $(shell pwd)
endif

all:
	$(MAKE) -C $(BUILDSYSTEM_DIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(BUILDSYSTEM_DIR) M=$(PWD) clean
	-rm -f *.o *.ko *.mod.c *.symvers *.order .*.cmd .tmp_versions

load:
	sudo insmod ./$(MODULE_NAME)

unload:
	sudo rmmod $(TARGET_MODULE)

install: all
	sudo mkdir -p $(EXTENSION_DIR)
	cp -n ./gnome-extension/{extension.js,metadata.json,stylesheet.css} $(EXTENSION_DIR) 2>/dev/null || true
	gnome-extensions reset $(UUID)
	echo "Extension installed at $(EXTENSION_DIR)"
	sudo mkdir -p $(MODULE_DIR)
	sudo cp -n $(SYNC_FILE) $(MODULE_DIR)

	sudo mkdir -p $(USR_LINUX_DIR)/extra
	sudo cp -n $(MODULE_NAME) $(USR_LINUX_DIR)/extra
	sudo depmod -a
	sudo touch $(COUNT_FILE)
	# $(MAKE) clean


uninstall:
	gnome-extensions disable $(UUID)
	rm -rf $(EXTENSION_DIR)
	sudo bash sync_count.sh save
	sudo rmmod $(TARGET_MODULE) 2>/dev/null || true
	sudo rm -rf $(MODULE_DIR)/

.PHONY: all clean load unload install uninstall
