# SPDX-License-Identifier: MIT
SUMMARY = "Apollo QVP Xen EFI disk with Zephyr control and real-time domains and a Linux driver domain"
LICENSE = "MIT"
COMPATIBLE_MACHINE = "^apollo-qvp$"

inherit core-image
require recipes-core/images/include/nexios-apollo-qboxboot.inc

IMAGE_CLASSES:remove:auto-ad-nexios = "dm-verity-img"
INITRAMFS_IMAGE:auto-ad-nexios = ""
INITRD_ARCHIVE:auto-ad-nexios = ""
DM_VERITY_IMAGE:auto-ad-nexios = ""
DM_VERITY_IMAGE_TYPE:auto-ad-nexios = ""
DISTRO_FEATURES:remove:auto-ad-nexios = "overlayfs"
IMAGE_FEATURES:auto-ad-nexios = ""
IMAGE_FEATURES:remove:auto-ad-nexios = "baremetal bash-completion-pkgs cloud-service demos post-install-logging ssh-server-openssh"
EXTRA_IMAGE_FEATURES:auto-ad-nexios = ""
IMAGE_LINGUAS = ""
IMAGE_NAME_SUFFIX = ""
PACKAGE_INSTALL = "base-files"
IMAGE_FSTYPES = "wic"
WKS_FILE:apollo-qvp:auto-ad-nexios = "apollo-qvp-xen.wks.in"
WKS_FILE_DEPENDS:remove = "auto-ad-nexios-boot-state"
APOLLO_AUTOSD_BOOT_DEPENDS:apollo-qvp = ""
APOLLO_VMCU_DEPENDS:apollo-qvp = ""

IMAGE_BOOT_FILES = " \
    xen-${MACHINE}.efi;EFI/XEN/xen.efi \
    devicetree/apollo-xen-host.dtb;EFI/XEN/host.dtb \
    zephyr-apollo-domc.bin;EFI/XEN/domc.bin \
    apollo-xen-recovery.cpio;EFI/XEN/recovery.cpio \
    Image;EFI/XEN/domd.Image \
    apollo-xen-domd-initramfs-${MACHINE}.cpio.gz;EFI/XEN/domd.cpio.gz \
    devicetree/apollo-xen-domd.dtb;EFI/XEN/domd.dtb \
    zephyr-apollo-domu.bin;EFI/XEN/domu.bin \
    devicetree/apollo-xen-domu.dtb;EFI/XEN/domu.dtb \
"
QBOX_IMAGES[dtb] = "devicetree/apollo-xen-host.dtb"
QBOX_IMAGES[xen] = "xen-${MACHINE}.efi"
QBOX_IMAGES[domc] = "zephyr-apollo-domc.bin"
QBOX_IMAGES[domd_initramfs] = "apollo-xen-domd-initramfs-${MACHINE}.cpio.gz"
QBOX_IMAGES[domu] = "zephyr-apollo-domu.bin"
QBOX_IMAGES[efi_capsule_disk] = "efi-capsule-update-disk-image-${MACHINE}.img"

do_image_wic[depends] += "xen:do_deploy zephyr-apollo-domc:do_deploy apollo-xen-recovery:do_deploy \
    virtual/kernel:do_deploy apollo-xen-domd-initramfs:do_image_complete zephyr-apollo-domu:do_deploy apollo-xen-dt:do_deploy"
do_write_qboxboot_conf[depends] += "firmware-apollo-qvp:do_deploy efi-capsule-update-disk-image-apollo-qvp:do_deploy"
