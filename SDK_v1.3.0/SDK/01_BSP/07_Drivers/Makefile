INITRAMFS_DIR := $(CURDIR)/initramfs-root
OUTPUT := uramdisk.img

all: $(OUTPUT)

$(OUTPUT):
	@echo "打包 Initramfs 到 $@ ..."
	cd $(INITRAMFS_DIR) && \
	find . | cpio -H newc -o | gzip > ../$(OUTPUT)

clean:
	rm -f ../$(OUTPUT)
