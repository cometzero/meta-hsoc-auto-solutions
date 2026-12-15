# SPDX-License-Identifier: MIT
require xen-apollo-externalsrc.inc

# The tools recurse through in-tree Makefiles. Export the patched working tree
# to B, including unstaged edits and nonignored new files, using a private index.
do_unpack[cleandirs] += "${B}"
do_unpack[file-checksums] += "${@srctree_hash_files(d)}"
python do_unpack:append() {
    import shutil
    import subprocess
    import tempfile

    git = ["git", "-C", d.getVar("EXTERNALSRC")]
    with tempfile.TemporaryDirectory(dir=d.getVar("WORKDIR")) as temp:
        index = subprocess.check_output(git + ["rev-parse", "--path-format=absolute",
                                               "--git-path", "index"], text=True).strip()
        private_index = shutil.copyfile(index, os.path.join(temp, "index"))
        env = dict(os.environ, GIT_INDEX_FILE=private_index)
        subprocess.run(git + ["add", "-A", "--", "."], env=env, check=True)
        subprocess.run(git + ["checkout-index", "--all", "--prefix", d.getVar("B") + "/"],
                       env=env, check=True)
}

# Keep the inherited configure, packaging and OE Makefile fixups in B.
addtask post_patch after do_unpack before do_configure
python () {
    # externalsrc's anonymous function sets S and clears existing overrides.
    for task in ("post-patch", "configure", "compile", "install", "deploy"):
        d.setVar("S:task-" + task, "${B}")
}

do_post_patch:prepend() {
    test "${S}" = "${B}" || bbfatal "Xen tools Makefile fixups require the private build directory"
}
