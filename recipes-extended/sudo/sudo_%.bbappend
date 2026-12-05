# SPDX-License-Identifier: MIT

do_install:append:auto-ad-nexios() {
    install -d ${D}${sysconfdir}/sudoers.d
    echo '%sudo ALL=(ALL) NOPASSWD: ALL' > ${D}${sysconfdir}/sudoers.d/auto-ad-nexios
    chmod 0440 ${D}${sysconfdir}/sudoers.d/auto-ad-nexios
}
