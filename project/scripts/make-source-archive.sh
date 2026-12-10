#!/bin/bash

# Script to archive a local source folder as a tar.xz file and encode it as
# base64 data split into .txt parts ready to upload to a chat or a web form.
#
# SPDX-FileCopyrightText : 2026 by Gilles Caulier  <caulier dot gilles at gmail dot com>
# SPDX-License-Identifier: BSD-3-Clause
#
# Usage:
#     ./make-source-archive.sh <folder> [part_size] [output_dir] [-l]
#
#     <folder>        the folder to archive (mandatory)
#     [part_size]     size of one part, in split(1) format:
#                     10M by default; accepts 5M, 20M, 500K, 1G, 1000...
#     [output_dir]    where to write the files (default: current directory)
#     -l              print the full list of archived files
#                     (otherwise: count + <name>-files.txt file)
#
# Extra exclusions can be passed on the command line without editing the
# script, in addition to the blacklist below:
#     EXTRA_EXCLUDE="po/*.po huge.blob" ./make-source-archive.sh ...
#
# Example:
#     ./make-source-archive.sh ~/devel/GIT/9.x/digikam 10M ~/Downloads
#

# Halt and catch errors
set -euo pipefail
PREVIOUS_COMMAND=""
THIS_COMMAND=""
trap 'PREVIOUS_COMMAND=$THIS_COMMAND; THIS_COMMAND=$BASH_COMMAND' DEBUG
trap 'echo "FAILED COMMAND: $PREVIOUS_COMMAND"' ERR

#################################################################################################
# Blacklist: glob patterns excluded from the archive (passed to tar --exclude).
# A pattern without a slash matches a single name component at any depth.
# Feel free to adjust this list to your needs.

BLACKLIST=(

    # Hidden VCS and metadata

    ".git" ".github" ".reuse"
    ".DS_Store" "Thumbs.db" "desktop.ini"

    # Editors / IDE

    ".vscode" ".idea" ".kdev4" ".vs" ".clangd" ".cache"

    # Config files

    ".clazy" ".commit-template" ".craft.ini" ".gitignore" ".kateconfig" ".krazy" ".codespell" ".cppcheck" ".gitattributes" ".gitlab-ci.yml" ".kde-ci.yml" ".scan-build" "snapcraft.yaml" "Doxyfile"

    # Script files

    "bootstrap.api" "bootstrap.homebrew" "bootstrap.linux" "bootstrap.local" "bootstrap.macports" "bootstrap.tarball" "bootstrap.vcpkg" "Messages.sh"

    # Documentation files

    "AUTHORS" "CONTRIBUTING.md" "README.BUNDLES" "COPYING" "LICENSES" "NEWS" "README.md" "CODE_OF_CONDUCT.md" "ChangeLog" "Mainpage.dox" "PACKAGING"

    # Local build folders

    "build" "build.qt6" "build.clazy" "build.clang" "CMakeCache.txt" "CMakeFiles"

    # Binary build artifacts

    "*.o" "*.obj" "*.a" "*.lib" "*.so" "*.so.*" "*.dll" "*.dylib" "*.exe" "*.rcc"

    # Non wanted internal directory (only core source code)

    "po" "LICENSES" "test-data"

    # Backup and temporary files

    "*~" "*.autosave" "*.user" "*.bak"

    # Python / web

    "__pycache__" "*.pyc" "*.pyo" "node_modules"
)

#################################################################################################

usage()
{
    awk 'NR>1 { if ($0 ~ /^#/) { seen=1 ; sub(/^#+ ?/, "") ; print } else if (seen) exit }' "$0"
    exit "${1:-0}"
}

[[ $# -ge 1 ]] || usage 1

SRC=$1
SIZE=${2:-10M}
OUTDIR=${3:-.}
LIST=0
[[ "${4:-}" == "-l" ]] && LIST=1

[[ -d "$SRC" ]] || { echo "ERROR: '$SRC' is not a folder." >&2 ; exit 1 ; }
SRC=$(cd "$SRC" && pwd)                        # absolute path without trailing slash
NAME=$(basename "$SRC")
mkdir -p "$OUTDIR"
OUTDIR=$(cd "$OUTDIR" && pwd)

XZ="$OUTDIR/$NAME.tar.xz"
LISTFILE="$OUTDIR/$NAME-files.txt"
PREFIX="$OUTDIR/$NAME.b64.part-"

EXARGS=()

for pat in "${BLACKLIST[@]}" ${EXTRA_EXCLUDE:-} ; do

    EXARGS+=(--exclude="$pat")

done

echo "==> Source     : $SRC"
echo "==> Output     : $OUTDIR"
echo "==> Part size  : $SIZE"
echo "==> Blacklist  : ${BLACKLIST[*]}${EXTRA_EXCLUDE:+ $EXTRA_EXCLUDE}"

#################################################################################################
# 1. Create the tar.xz archive

echo "==> Creating the tar.xz archive ..."

rm -f "$XZ" "$PREFIX"*.txt
tar -cJf "$XZ" "${EXARGS[@]}" -C "$(dirname "$SRC")" "$NAME"

#################################################################################################
# 2. List the archived files

tar -tf "$XZ" > "$LISTFILE"
COUNT=$(wc -l < "$LISTFILE")

echo "==> Archived files: $COUNT (full list in $LISTFILE)"

if [[ $LIST -eq 1 ]] ; then

    sed 's/^/    /' "$LISTFILE"

else

    head -10 "$LISTFILE" | sed 's/^/    /'

    if [[ $COUNT -gt 10 ]] ; then

        echo "    ... (use -l for the full list)"

    fi

fi

#################################################################################################
# 3. Checksum of the archive

CHECKSUM=$(sha256sum "$XZ" | cut -d' ' -f1)
echo "==> Archive sha256: $CHECKSUM"

#################################################################################################
# 4. Encode as base64 and split into .txt parts

echo "==> Encoding as base64 and splitting into $SIZE parts ..."

# Estimate the base64 size (4/3 expansion + new lines) to check the limit
# of the default 2-letter suffix: 676 parts (aa..zz)

XZSIZE=$(stat -c%s "$XZ")
B64SIZE=$(( XZSIZE * 4 / 3 + XZSIZE / 38 + 16 ))
CHUNK=$(numfmt --from=iec "$SIZE" 2>/dev/null || echo 0)

if [[ $CHUNK -gt 0 ]] ; then

    NPARTS=$(( (B64SIZE + CHUNK - 1) / CHUNK ))

    if [[ $NPARTS -gt 676 ]] ; then

        echo "ERROR: about $NPARTS parts needed (676 maximum with the aa..zz suffix)." >&2
        echo "       Increase the part size (argument 2) or split the folder." >&2
        exit 1

    fi

fi

base64 "$XZ" | split -b "$SIZE" -a 2 --additional-suffix=".txt" - "$PREFIX"
NPARTS=$(ls -1 "$PREFIX"*.txt | wc -l)

echo "==> Generated parts:"

ls -1 "$PREFIX"*.txt | while read -r f ; do

    printf '    %-44s %s\n' "$(basename "$f")" "$(numfmt --to=iec $(stat -c%s "$f"))"

done

echo "    Total: $NPARTS part(s), archive size: $(numfmt --to=iec $XZSIZE)"

#################################################################################################
# 5. Round-trip verification

echo "==> Verifying (decoding the parts back and comparing sha256) ..."

ROUNDTRIP=$(cat "$PREFIX"*.txt | base64 -d | sha256sum | cut -d' ' -f1)

if [[ "$ROUNDTRIP" != "$CHECKSUM" ]] ; then

    echo "ERROR: round-trip checksum mismatch ($ROUNDTRIP != $CHECKSUM)." >&2
    exit 1

fi

echo "    OK: $ROUNDTRIP"

#################################################################################################
# 6. How to re-assemble the archive from the parts (alphabetical order)

cat <<EOF

==> To re-assemble the archive from the parts:

    cat ${NAME}.b64.part-*.txt | base64 -d > ${NAME}.tar.xz
    sha256sum ${NAME}.tar.xz          # must give: $CHECKSUM
    tar -xJf ${NAME}.tar.xz

==> Done.
EOF
