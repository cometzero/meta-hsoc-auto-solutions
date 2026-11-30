# SPDX-License-Identifier: MIT
SUMMARY = "Apollo Xen Linux driver-domain initramfs"
LICENSE = "MIT"
COMPATIBLE_MACHINE = "^apollo-qvp$"

APOLLO_DM_VERITY = "0"
IMAGE_CLASSES:remove:auto-ad-nexios = "dm-verity-img"
INITRAMFS_IMAGE:auto-ad-nexios = ""
INITRD_ARCHIVE:auto-ad-nexios = ""
DM_VERITY_IMAGE:auto-ad-nexios = ""
DM_VERITY_IMAGE_TYPE:auto-ad-nexios = ""
DISTRO_FEATURES:remove:auto-ad-nexios = "overlayfs"

inherit core-image

PACKAGE_INSTALL = "base-files base-passwd busybox apollo-xen-domd kernel-module-xen-gntdev"
IMAGE_FEATURES = ""
IMAGE_FEATURES:auto-ad-nexios = ""
IMAGE_FEATURES:remove:auto-ad-nexios = "allow-empty-password allow-root-login baremetal bash-completion-pkgs cloud-service demos empty-root-password post-install-logging ssh-server-openssh"
EXTRA_IMAGE_FEATURES:auto-ad-nexios = ""
IMAGE_LINGUAS = ""
IMAGE_NAME_SUFFIX = ""
IMAGE_FSTYPES = "cpio.gz"
# Platform firmware and capsules are deployed by the host image.
EXTRA_IMAGEDEPENDS = ""
NO_RECOMMENDATIONS = "1"
do_image_complete[depends] += "${@'virtual/kernel:do_deploy apollo-xen-dt:do_deploy' if d.getVar('APOLLO_XEN_DT_ROLE') == 'domd' else ''}"

# Xen has already booted the guest. Its headless IOREQ device model does not
# load the firmware, option ROMs, or keymaps bundled in qemu-common.
ROOTFS_POSTPROCESS_COMMAND += "apollo_domd_trim_qemu_data;"
apollo_domd_trim_qemu_data() {
    rm -rf "${IMAGE_ROOTFS}${datadir}/qemu"
}
