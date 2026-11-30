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
    xen-guests/domc.bin;EFI/XEN/domc.bin \
    apollo-xen-recovery.cpio;EFI/XEN/recovery.cpio \
    xen-guests/domd.Image;EFI/XEN/domd.Image \
    xen-guests/domd.cpio.gz;EFI/XEN/domd.cpio.gz \
    xen-guests/domd.dtb;EFI/XEN/domd.dtb \
    xen-guests/domu.bin;EFI/XEN/domu.bin \
    xen-guests/domu.dtb;EFI/XEN/domu.dtb \
"
QBOX_IMAGES[kernel] = "xen-guests/domd.Image"
QBOX_IMAGES[dtb] = "devicetree/apollo-xen-host.dtb"
QBOX_IMAGES[xen] = "xen-${MACHINE}.efi"
QBOX_IMAGES[domc] = "xen-guests/domc.bin"
QBOX_IMAGES[domd_initramfs] = "xen-guests/domd.cpio.gz"
QBOX_IMAGES[domu] = "xen-guests/domu.bin"
QBOX_IMAGES[efi_capsule_disk] = "efi-capsule-update-disk-image-${MACHINE}.img"

KERNEL_DEPLOY_DEPEND = ""
KERNELDEPMODDEPEND = ""
do_image_wic[depends] += "xen:do_deploy apollo-xen-guests:do_deploy apollo-xen-recovery:do_deploy apollo-xen-dt:do_deploy"
do_write_qboxboot_conf[depends] += "firmware-apollo-qvp:do_deploy efi-capsule-update-disk-image-apollo-qvp:do_deploy"
