# SPDX-License-Identifier: MIT

inherit externalsrc

EXTERNALSRC = "${HSOC_APOLLO_XEN_SRC}"
EXTERNALSRC_BUILD = "${WORKDIR}/build"
EXTERNALSRC_SYMLINKS = ""
# scripts/setup/prepare_xen_source.sh applies the release patches to the checkout.
XEN_RELEASE_SRC_URI = ""

# The git fetcher is inactive. Keep the source commit date for both recipes.
APOLLO_XEN_SOURCE_DATE_EPOCH = "${@bb.process.run(['git', '-C', d.getVar('EXTERNALSRC'), 'show', '-s', '--format=%ct', 'HEAD'])[0].strip()}"
python create_source_date_epoch_stamp() {
    oe.reproducible.epochfile_write(int(d.getVar("APOLLO_XEN_SOURCE_DATE_EPOCH")), d.getVar("SDE_FILE"), d)
}

do_configure:prepend() {
    test -f "${EXTERNALSRC}/xen/include/public/xsm/silo.h" || \
        bbfatal "Prepare the Xen checkout with scripts/setup/prepare_xen_source.sh '${EXTERNALSRC}'"
}
