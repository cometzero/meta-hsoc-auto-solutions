# SPDX-License-Identifier: MIT
SUMMARY = "Apollo application-processor Xen control domain for Zephyr"
LICENSE = "Apache-2.0 & BSD-2-Clause & BSD-3-Clause"
LIC_FILES_CHKSUM = "file://LICENSE;md5=e3fc50a88d0a364313df4b21ef20c29e \
    file://${UNPACKDIR}/apollo-xenlib/libfdt/README.license;md5=a1eb22e37f09df5b5511b8a278992d0e \
    file://${UNPACKDIR}/apollo-tinycrypt/lib/source/sha256.c;beginline=3;endline=31;md5=95b92f453d30ed60b397719a2d3a7cd9 \
    file://${UNPACKDIR}/apollo-tinycrypt/lib/source/ecc_dsa.c;beginline=3;endline=24;md5=dd55fbdeaf5a450f55295553d08a160f"

ZEPHYR_TOOLCHAIN_VARIANT = "zephyr"
require recipes-kernel/zephyr-kernel/zephyr-kernel-common.inc
inherit externalsrc deploy

COMPATIBLE_MACHINE = "^apollo-qvp$"
PACKAGE_ARCH = "${MACHINE_ARCH}"
# Keep the application editable while fetching its pinned secondary library.
SRC_URI += "git://github.com/zephyrproject-rtos/zephyr-xenlib.git;protocol=https;branch=main;name=xenlib;type=git-dependency;destsuffix=apollo-xenlib"
SRC_URI += "git://github.com/zephyrproject-rtos/tinycrypt;protocol=https;branch=master;name=tinycrypt;type=git-dependency;destsuffix=apollo-tinycrypt"
SRCREV_FORMAT = "xenlib_tinycrypt"
# This TinyCrypt revision matches the Zephyr 4.1 west manifest.
SRCREV_tinycrypt = "1012a3ebee18c15ede5efc8332ee2fc37817670f"
DEPENDS += "apollo-xen-recovery-key-native"
SRCREV_xenlib = "8b13d0b709314b7de6cb5877c286d52e71095cc8"
EXTERNALSRC = "${HSOC_APOLLO_ZEPHYR_DOM0_SRC}"
EXTERNALSRC_BUILD = "${WORKDIR}/build"
EXTERNALSRC_SYMLINKS = ""

ZEPHYR_BOARD = "xenvm//gicv3"
# Keep Zephyr's slash-qualified name out of the BitBake work directory.
MULTIMACH_TARGET_SYS = "apollo-xenvm-gicv3-zephyr"
export ZEPHYR_BASE = "${HSOC_APOLLO_ZEPHYR_SRC}"
ZEPHYR_MODULES = ""
ZEPHYR_SRC_DIR = "${S}"
OECMAKE_SOURCEPATH = "${ZEPHYR_SRC_DIR}"
EXTRA_OECMAKE:append = " -DAPOLLO_XEN_SOURCE=${HSOC_APOLLO_XEN_SRC} \
    -DAPOLLO_LIBFDT_SOURCE=${UNPACKDIR}/apollo-xenlib/libfdt \
    -DAPOLLO_TINYCRYPT_SOURCE=${UNPACKDIR}/apollo-tinycrypt \
    -DAPOLLO_RECOVERY_PUBLIC_KEY=${STAGING_DATADIR_NATIVE}/apollo-xen-recovery/public-key.bin"

python () {
    # All three inputs can change independently in a local source checkout.
    checksums = "${EXTERNALSRC}:True ${ZEPHYR_BASE}:True ${HSOC_APOLLO_XEN_SRC}/xen/include/public:True"
    for task in ("do_configure", "do_compile"):
        d.setVarFlag(task, "file-checksums", checksums)
}

do_install[noexec] = "1"
do_deploy() {
    install -d ${DEPLOYDIR}
    for ext in bin elf map dts; do
        install -m 0644 ${B}/zephyr/zephyr.$ext ${DEPLOYDIR}/${PN}.$ext
    done
    install -m 0644 ${B}/zephyr/.config ${DEPLOYDIR}/${PN}.config
}
addtask deploy after do_compile before do_build
