# SPDX-License-Identifier: MIT

SUMMARY = "Nexios BSP validation initramfs"
DESCRIPTION = "BusyBox initramfs and EFI disk for Apollo BSP validation."
LICENSE = "MIT"

inherit core-image

require recipes-core/images/include/nexios-apollo-ufs.inc
require recipes-core/images/include/nexios-apollo-qboxboot.inc

PACKAGE_INSTALL = " \
    base-files \
    base-passwd \
    busybox \
    busybox-udhcpc \
    dropbear \
    nexios-bsp-init \
    kmod \
    util-linux-mount \
    util-linux-lsblk \
    iproute2-ip \
    perf \
    kernel-module-arm-si-rproc \
    kernel-module-virtio-rpmsg-bus \
    kernel-module-rpmsg-net \
    kernel-module-pfdi-misc \
    pfdi-bsp-app \
"
PACKAGE_INSTALL:append:apollo-fvp = " libgpiod-tools"
PACKAGE_INSTALL:append:apollo-qvp = " libgpiod-tools i2c-tools devmem2 kernel-module-spi-loopback-test kernel-module-dmatest alsa-utils-aplay i2s-loopback pci-endpoint-selftest coreutils vmcu-ap"

IMAGE_FEATURES = "allow-empty-password allow-root-login empty-root-password"
IMAGE_FEATURES:auto-ad-nexios = "allow-empty-password allow-root-login empty-root-password"
IMAGE_FEATURES:remove:auto-ad-nexios = " \
    baremetal \
    bash-completion-pkgs \
    cloud-service \
    demos \
    post-install-logging \
    ssh-server-openssh \
"
EXTRA_IMAGE_FEATURES:auto-ad-nexios = ""
IMAGE_LINGUAS = ""
IMAGE_NAME_SUFFIX ?= ""
IMAGE_FSTYPES = "cpio.gz wic"
NO_RECOMMENDATIONS = "1"

BAREMETAL_IMAGE_NUM_CPUS = "${PC_CPUS_COUNT}"
BAREMETAL_IMAGE_MEM_SIZE ?= "4064M"
BOOTLOADER_LINUX_APPEND:append = " \
    init=/init rw \
    maxcpus=${BAREMETAL_IMAGE_NUM_CPUS} \
    mem=${BAREMETAL_IMAGE_MEM_SIZE} \
"
