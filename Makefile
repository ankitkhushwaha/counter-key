TARGET_MODULE:=sysfs_count
ccflags-y += -DDEBUG

UUID = $(shell jq -r '.uuid' metadata.json)
EXTENSION_DIR = $(HOME)/.local/share/gnome-shell/extensions/$(UUID)

ifneq ($(KERNELRELEASE),)
	$(TARKET_MODULE)-objs := char-device.o
	obj-m := $(TARGET_MODULE).o
else
	BUILDSYSTEM_DIR:=/lib/modules/$(shell uname -r)/build
	PWD	:= $(shell pwd)

all:
	$(MAKE) -C $(BUILDSYSTEM_DIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(BUILDSYSTEM_DIR) M=$(PWD) clean

load:
	insmod ./$(TARGET_MODULE).ko

unload:
	rmmod ./$(TARGET_MODULE).ko

install:
	@mkdir -p $(EXTENSION_DIR)
	@cp extension.js metadata.json stylesheet.css $(EXTENSION_DIR)
	@gnome-extensions reset UUID
	@echo 'extension installed at $(EXTENSION_DIR)' 


endif
