# SPDX-License-Identifier: MIT

inherit externalsrc

EXTERNALSRC = "${HSOC_APOLLO_XEN_SRC}"
EXTERNALSRC_BUILD = "${WORKDIR}/apollo-xen-source"
EXTERNALSRC_SYMLINKS = ""
# Both recipes apply their own file:// patches to the private source copy.
SRCTREECOVEREDTASKS = ""

python () {
    # The Xen recipes use autotools-brokensep and cross-configure in S.
    # Let externalsrc register separate-source task stamps, then use B for S.
    d.setVar("S", d.getVar("B", False))
}

APOLLO_XEN_SOURCE_REVISION = "${@bb.process.run(['git', '-C', d.getVar('EXTERNALSRC'), 'rev-parse', '--verify', 'HEAD'])[0].strip()}"

# Track the working tree at the task that materializes it. A changed or
# deleted file must recreate the pristine copy before do_patch runs again.
do_unpack[file-checksums] += "${@srctree_hash_files(d)}"
python do_unpack:append() {
    import shutil
    import subprocess

    source = d.getVar("EXTERNALSRC")
    private = d.getVar("S")
    upstream = ["git", "-C", source]
    subprocess.run(["git", "clone", "--quiet", "--shared", "--no-checkout",
                    "--", source, private], check=True)

    # Read the developer's index (including explicitly tracked ignored files).
    # Add current edits and untracked, nonignored files to a private index and
    # object store. checkout-index never hard-links the resulting source files.
    index = subprocess.check_output(upstream + ["rev-parse", "--path-format=absolute",
                                                "--git-path", "index"], text=True).strip()
    private_git = os.path.join(private, ".git")
    private_index = os.path.join(private_git, "index")
    shutil.copyfile(index, private_index)
    env = dict(os.environ, GIT_INDEX_FILE=private_index,
               GIT_OBJECT_DIRECTORY=os.path.join(private_git, "objects"))
    subprocess.run(upstream + ["add", "-A", "--", "."], env=env, check=True)
    subprocess.run(upstream + ["checkout-index", "--all", "--prefix", private + "/"],
                   env=env, check=True)
    subprocess.run(["git", "-C", private, "reset", "--quiet", "--mixed",
                    d.getVar("APOLLO_XEN_SOURCE_REVISION")], check=True)
}

# externalsrc removes the git:// URI, so Poky's default timestamp selection
# falls back to file mtimes. Keep the upstream commit time for both consumers.
python create_source_date_epoch_stamp() {
    import subprocess

    epoch = subprocess.check_output(["git", "-C", d.getVar("S"), "show", "-s",
                                     "--format=%ct", "HEAD"], text=True)
    oe.reproducible.epochfile_write(int(epoch), d.getVar("SDE_FILE"), d)
}
