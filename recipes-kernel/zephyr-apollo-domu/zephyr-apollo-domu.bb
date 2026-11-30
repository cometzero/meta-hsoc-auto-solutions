# SPDX-License-Identifier: MIT
SUMMARY = "Apollo Xen real-time Zephyr guest with UART and grant-backed Virtio"
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://${HSOC_APOLLO_ZEPHYR_SRC}/LICENSE;md5=fa818a259cbed7ce8bc2a22d35a464fc"

ZEPHYR_TOOLCHAIN_VARIANT = "zephyr"
require recipes-kernel/zephyr-kernel/zephyr-kernel-common.inc
inherit externalsrc deploy

COMPATIBLE_MACHINE = "^apollo-qvp$"
PACKAGE_ARCH = "${MACHINE_ARCH}"
EXTERNALSRC = "${HSOC_APOLLO_ZEPHYR_HSOC_SRC}/apps/xen_rt"
EXTERNALSRC_BUILD = "${WORKDIR}/build"
EXTERNALSRC_SYMLINKS = ""
ZEPHYR_BOARD = "xenvm//gicv3"
MULTIMACH_TARGET_SYS = "apollo-xenvm-gicv3-zephyr"
export ZEPHYR_BASE = "${HSOC_APOLLO_ZEPHYR_SRC}"
ZEPHYR_MODULES = ""
ZEPHYR_SRC_DIR = "${S}"
OECMAKE_SOURCEPATH = "${S}"
EXTRA_OECMAKE:append = " -DAPOLLO_XEN_SOURCE=${HSOC_APOLLO_XEN_SRC}"

python () {
    for task in ("do_configure", "do_compile"):
        d.setVarFlag(task, "file-checksums", "${EXTERNALSRC}:True ${ZEPHYR_BASE}:True ${HSOC_APOLLO_XEN_SRC}/xen/include/public:True")
}

# Retain XenStore and deferred FE in the timer image without physical UART2.
do_configure:append() {
    cmake -S "${S}" -B "${B}/timer" -G Ninja ${EXTRA_OECMAKE} \
        -DDTC_OVERLAY_FILE="${S}/app.overlay;${S}/virtio.overlay"
}
do_compile:append() {
    cmake --build "${B}/timer" -- ${PARALLEL_MAKE}
}
do_install[noexec] = "1"
do_deploy() {
    install -d ${DEPLOYDIR}
    for ext in bin elf map dts; do
        install -m 0644 ${B}/zephyr/zephyr.$ext ${DEPLOYDIR}/${PN}.$ext
    done
    install -m 0644 ${B}/zephyr/.config ${DEPLOYDIR}/${PN}.config
    install -m 0644 ${B}/timer/zephyr/zephyr.bin ${DEPLOYDIR}/${PN}-timer.bin
}
addtask deploy after do_compile before do_build
do_deploy[depends] += "${@'apollo-xen-dt:do_deploy' if d.getVar('APOLLO_XEN_DT_ROLE') == 'domu' else ''}"
