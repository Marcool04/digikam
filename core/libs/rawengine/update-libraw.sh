#!/bin/bash
#
# SPDX-FileCopyrightText: 2026 by Gilles Caulier, <caulier dot gilles at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#
# update-libraw.sh -- Update the LibRaw rolling-release source code embedded in digiKam.
#
# This script automates the manual LibRaw update workflow:
#
#   1. Clone or update the LibRaw git repository (master branch, rolling release):
#        https://github.com/LibRaw/LibRaw
#      The checkout lives one level above the digiKam repository, as usual.
#
#   2. Copy the LibRaw root files into core/libs/rawengine/libraw/:
#        COPYRIGHT, LICENCE.CDDL, LICENCE.LGPL, Changelog.txt,
#        README.DNGSDK.txt, Readme.md
#      NOTE: digiKam specific files already present at the root of
#            core/libs/rawengine/libraw/ (libraw_config.h.cmake...)
#            are NEVER touched. libraw_manifest.txt is regenerated at
#            step 4. The historical crlf2lf.sh has been removed from
#            the tree: its logic is embedded in this script (step 4).
#
#   3. Refresh the LibRaw sub-directories in core/libs/rawengine/libraw/:
#        libraw/ internal/ src/ samples/
#      Each directory is fully removed and re-imported from the LibRaw
#      checkout, so new files are added, updated files are refreshed and
#      deleted files are really removed. Git handles the staging at commit time.
#      Before each removal, the script reports the list of added / removed files.
#      The upstream build system files (Makefile*) are NOT imported: digiKam
#      provides its own CMake rules.
#
#   4. Report the newly supported cameras: the supported camera list lives
#      in src/tables/cameralist.cpp ("Maker Model" strings). The entries
#      added / removed by this update are printed, comparing the previous
#      digiKam list with the new LibRaw one.
#
#   5. Convert the Windows CRLF line endings to LF over the whole imported
#      code (the historical in-tree crlf2lf.sh logic, now embedded here):
#      each file reported as CRLF by 'file' is stripped in place (tr -d).
#
#   6. Update libraw_manifest.txt with the current date and the LibRaw git
#      revision imported, in the existing format:
#        +LIBRAW Snapshot YYYY-MM-DD
#        libraw:<libraw-git-sha1>
#
#   7. Regenerate the LibRaw source file lists in the build rules:
#        - core/libs/rawengine/CMakeLists.txt        : libraw_LIB_SRCS block
#            = all *.cpp under libraw/src/, EXCEPT the *_ph.cpp placeholder
#              files (preprocessing_ph.cpp, write_ph.cpp...) which are stubs
#              used to build LibRaw without post-processing, and which must
#              NOT be compiled (duplicate symbols with the real sources).
#              Any *_ph.cpp file already listed in the current CMakeLists.txt
#              is preserved, so a past explicit inclusion is never lost.
#        - core/tests/rawengine/CMakeLists.txt      : LIBRAW_BUILD_SAMPLES() calls
#            = one call per *.cpp file found in libraw/samples/, sorted.
#              The conditional C samples block (dcraw_half.c, half_mt.c,
#              half_mt_win32.c under LCMS2_FOUND / MSVC) is left untouched.
#              A warning is emitted if a samples/*.c file is not referenced.
#
#   8. Patch libraw/libraw_types.h for the Windows linkage. The patch is
#      EMBEDDED in this script (upstream rejected the change, digiKam
#      re-applies it after each import). It is applied with `patch -p1`
#      from core/libs/rawengine/libraw/ when available, else with an
#      embedded python3 applier; both tolerate small context drifts
#      between LibRaw releases. If the patch is already applied,
#      it is skipped silently. Use -p to override the embedded patch
#      with an external file.
#
#   9. The script does NOT compile anything. At the end it prints:
#        - the LibRaw git commit imported,
#        - a summary of added / removed / updated files,
#        - the suggested git commands for the commit.
#      Compilation under Linux, then the macOS and Windows bundle checks,
#      remain manual steps.
#
# Usage:
#   ./update-libraw.sh [-d DIGIKAM_DIR] [-l LIBRAW_DIR] [-p PATCH_FILE] [-b BRANCH]
#                      [-n] [-y] [-h]
#
#     -d DIGIKAM_DIR   digiKam source root (default: current directory,
#                      or auto-detected as the git root of the current dir).
#     -l LIBRAW_DIR    LibRaw checkout directory (default: one level above
#                      the digiKam root, named "LibRaw").
#     -p PATCH_FILE    Optional external patch file overriding the embedded
#                      libraw_types.h patch.
#     -b BRANCH        LibRaw branch to pull (default: master).
#     -N               Do not clone/pull: use the LibRaw directory as-is.
#     -n               Dry-run: only print the report, change nothing.
#     -y               Do not ask for confirmation before step 3.
#     -h               This help.
#
# Dependencies: git, awk, find, cp, rm. The embedded libraw_types.h patch
# needs 'patch' (preferred) or python3. rsync is used if available.
#
# Example (from /home/gilles/devel/GIT/9.x):
#   ../update-libraw.sh
# or explicitly:
#   ./update-libraw.sh -d /home/gilles/devel/GIT/9.x -l /home/gilles/devel/GIT/LibRaw

set -u

# ---------------------------------------------------------------- Constants

LIBRAW_GIT_URL="https://github.com/LibRaw/LibRaw"
LIBRAW_BRANCH="master"

# LibRaw root files to copy into the digiKam tree.
# Each entry is "upstream_name:target_name" (target defaults to upstream_name).
LIBRAW_ROOT_FILES=(
    "COPYRIGHT:COPYRIGHT"
    "LICENCE.CDDL:LICENSE.CDDL"      # upstream may use either spelling
    "LICENSE.CDDL:LICENSE.CDDL"
    "LICENCE.LGPL:LICENSE.LGPL"
    "LICENSE.LGPL:LICENSE.LGPL"
    "Changelog.txt:Changelog.txt"
    "README.DNGSDK.txt:README.DNGSDK.txt"
    "Readme.md:README.md"
    "README.md:README.md"
)

# LibRaw sub-directories re-imported from scratch.
LIBRAW_SUBDIRS=(libraw internal src samples)

# Embedded libraw.patch: digiKam specific change on libraw/libraw_types.h to
# fix the Windows linkage (the DllDef block). Upstream rejected the change,
# so digiKam patches the file after each import. Keep this heredoc in sync
# with core/libs/rawengine/libraw/ expectations. Lines must NOT be re-wrapped.

read -r -d '' EMBEDDED_LIBRAW_PATCH <<'LIBRAW_PATCH_EOF' || true
diff --git a/libraw/libraw_types.h b/libraw/libraw_types.h
index 9148c626..488aa1e1 100644
--- a/libraw/libraw_types.h
+++ b/libraw/libraw_types.h
@@ -112,7 +112,7 @@ typedef unsigned long long UINT64;
 
   typedef unsigned char uchar;
   typedef unsigned short ushort;
-
+/*
 #ifdef LIBRAW_WIN32_DLLDEFS
 #ifdef LIBRAW_NODLL
 #define DllDef
@@ -123,9 +123,9 @@ typedef unsigned long long UINT64;
 #define DllDef __declspec(dllimport)
 #endif
 #endif
-#else
+#else*/
 #define DllDef
-#endif
+//#endif
 
   typedef struct
   {
LIBRAW_PATCH_EOF

# ---------------------------------------------------------------- Defaults

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
DIGIKAM_DIR=""
LIBRAW_DIR=""
PATCH_FILE=""   # empty = use the patch embedded in this script
DRYRUN=0
ASSUME_YES=0
NO_FETCH=0

# ---------------------------------------------------------------- Helpers

msg()  { echo "== $*"; }
warn() { echo "** WARNING: $*" >&2; }
die()  { echo "** ERROR: $*" >&2; exit 1; }

ask_to_continue()
{
    [ "${ASSUME_YES}" -eq 1 ] && return 0
    echo -n "== Continue? [y/N] "
    read -r ANSWER
    [[ "${ANSWER}" =~ ^[Yy] ]] || die "Aborted by user."
    return 0
}

usage()
{
    sed -n '2,80p' "${0}" | sed 's/^# \{0,1\}//'
    exit 0
}

# ---------------------------------------------------------------- CLI

while getopts "d:l:p:b:Nnyh" OPT; do
    case "${OPT}" in
        d) DIGIKAM_DIR="${OPTARG}" ;;
        l) LIBRAW_DIR="${OPTARG}" ;;
        p) PATCH_FILE="${OPTARG}" ;;
        b) LIBRAW_BRANCH="${OPTARG}" ;;
        N) NO_FETCH=1 ;;
        n) DRYRUN=1 ;;
        y) ASSUME_YES=1 ;;
        h) usage ;;
        *) usage ;;
    esac
done

# ---------------------------------------------------------------- Checks

# digiKam root: explicit, else git root of current dir, else current dir.

if [ -z "${DIGIKAM_DIR}" ]; then
    if command -v git >/dev/null 2>&1 && git rev-parse --show-toplevel >/dev/null 2>&1; then
        DIGIKAM_DIR="$(git rev-parse --show-toplevel 2>/dev/null)"
    else
        DIGIKAM_DIR="${PWD}"
    fi
fi

DK_RAWENGINE="${DIGIKAM_DIR}/core/libs/rawengine"
DK_LIBRAW="${DK_RAWENGINE}/libraw"
DK_TESTS_RAWENGINE="${DIGIKAM_DIR}/core/tests/rawengine"

[ -d "${DK_RAWENGINE}" ] || die "No digiKam source tree at '${DIGIKAM_DIR}' (missing core/libs/rawengine/)."
[ -f "${DK_RAWENGINE}/CMakeLists.txt" ] || die "Missing ${DK_RAWENGINE}/CMakeLists.txt."
[ -f "${DK_TESTS_RAWENGINE}/CMakeLists.txt" ] || die "Missing ${DK_TESTS_RAWENGINE}/CMakeLists.txt."

# LibRaw checkout: explicit, else sibling of the digiKam root.

if [ -z "${LIBRAW_DIR}" ]; then
    LIBRAW_DIR="$(dirname "${DIGIKAM_DIR}")/LibRaw"
fi

# Patch data: the libraw_types.h Windows-linkage patch is EMBEDDED below.
# -p may override it with an external patch file.

if [ -n "${PATCH_FILE}" ]; then
    if [ ! -f "${PATCH_FILE}" ]; then
        warn "External patch file '${PATCH_FILE}' not found. Using the embedded patch."
        PATCH_FILE=""
    else
        PATCH_FILE="$(cd "$(dirname "${PATCH_FILE}")" && pwd)/$(basename "${PATCH_FILE}")"
        PATCH_DATA="$(cat "${PATCH_FILE}")"
    fi
fi

if [ -z "${PATCH_FILE}" ]; then
    PATCH_DATA="${EMBEDDED_LIBRAW_PATCH}"
fi

# ---------------------------------------------------------------- Step 1: LibRaw checkout

LIBRAW_COMMIT=""
LIBRAW_COMMIT_DATE="unknown"

if [ "${NO_FETCH}" -eq 1 ]; then

    msg "No-fetch mode: using '${LIBRAW_DIR}' as-is."

elif ! command -v git >/dev/null 2>&1; then

    warn "git is not available. Using '${LIBRAW_DIR}' as-is."
    warn "Clone/update the LibRaw repository manually first."

elif [ ! -d "${LIBRAW_DIR}/.git" ] && ! git -C "${LIBRAW_DIR}" rev-parse --git-dir >/dev/null 2>&1; then

    if [ ! -d "${LIBRAW_DIR}" ]; then
        msg "Cloning ${LIBRAW_GIT_URL} into '${LIBRAW_DIR}'..."
        if [ "${DRYRUN}" -eq 1 ]; then
            msg "[dry-run] git clone would be performed."
        else
            git clone --branch "${LIBRAW_BRANCH}" "${LIBRAW_GIT_URL}" "${LIBRAW_DIR}" \
                || die "git clone failed. Clone LibRaw manually and retry with -l."
        fi
    else
        warn "'${LIBRAW_DIR}' is not a git repository. Using it as-is."
        warn "Clone/update the LibRaw repository manually first."
    fi

else

    msg "Updating existing checkout '${LIBRAW_DIR}'..."

    if [ "${DRYRUN}" -eq 1 ]; then
        msg "[dry-run] git pull would be performed."
    else
        git -C "${LIBRAW_DIR}" checkout "${LIBRAW_BRANCH}" >/dev/null 2>&1 \
            || warn "Cannot checkout branch '${LIBRAW_BRANCH}' in ${LIBRAW_DIR}."
        git -C "${LIBRAW_DIR}" pull --ff-only \
            || die "git pull failed in ${LIBRAW_DIR}. Fix the checkout manually and retry."
    fi

fi

if command -v git >/dev/null 2>&1 \
   && git -C "${LIBRAW_DIR}" rev-parse --git-dir >/dev/null 2>&1; then
    LIBRAW_COMMIT="$(git -C "${LIBRAW_DIR}" rev-parse HEAD 2>/dev/null || echo unknown)"
    LIBRAW_COMMIT_DATE="$(git -C "${LIBRAW_DIR}" log -1 --format=%cd --date=short 2>/dev/null || echo unknown)"
else
    LIBRAW_COMMIT="unknown (no git)"
fi

msg "LibRaw commit: ${LIBRAW_COMMIT} (${LIBRAW_COMMIT_DATE})"

# LibRaw version banner, for the commit message.

LIBRAW_VERSION_H="${LIBRAW_DIR}/libraw/libraw_version.h"

if [ -f "${LIBRAW_VERSION_H}" ]; then
    LR_VER="$(grep -E 'define LIBRAW_(MAJOR|MINOR|PATCH)' "${LIBRAW_VERSION_H}" | awk '{ printf "%s.", $3 }' | sed 's/\.$//')"
    msg "LibRaw version: ${LR_VER}"
else
    LR_VER="unknown"
fi

# ---------------------------------------------------------------- Step 2: root files

msg "Step 2: copying LibRaw root files"

for ENTRY in "${LIBRAW_ROOT_FILES[@]}"; do
    SRC_NAME="${ENTRY%%:*}"
    DST_NAME="${ENTRY##*:}"
    [ "${SRC_NAME}" = "${DST_NAME}" ] || true
    SRC="${LIBRAW_DIR}/${SRC_NAME}"
    DST="${DK_LIBRAW}/${DST_NAME}"
    if [ -f "${SRC}" ]; then
        # Copy only the first spelling found, skip later duplicates.
        if [ -f "${DST}.tmp-updated" ]; then continue; fi
        if [ "${DRYRUN}" -eq 1 ]; then
            msg "[dry-run] copy ${SRC_NAME} -> ${DST_NAME}"
        else
            cp -f "${SRC}" "${DST}.tmp-updated"
        fi
    fi
done

if [ "${DRYRUN}" -eq 0 ]; then
    find "${DK_LIBRAW}" -maxdepth 1 -name '*.tmp-updated' | while read -r F; do
        mv -f "${F}" "${F%.tmp-updated}"
    done
fi

# ---------------------------------------------------------------- Step 3: sub-directories

msg "Step 3: refreshing LibRaw sub-directories: ${LIBRAW_SUBDIRS[*]}"

# Keep a copy of the current supported camera list, for the report at step 4.

DK_CAMERALIST="${DK_LIBRAW}/src/tables/cameralist.cpp"
CAMERALIST_TMP=""

if [ -f "${DK_CAMERALIST}" ]; then
    CAMERALIST_TMP="$(mktemp "${TMPDIR:-/tmp}/cameralist.XXXXXX")"
    cp -f "${DK_CAMERALIST}" "${CAMERALIST_TMP}"
fi

compare_dirs()
{
    # $1 = old directory (in digiKam), $2 = new directory (LibRaw checkout)
    # Print the added / removed file lists.
    # NOTE: LC_ALL=C everywhere, so that sort and comm agree on the ordering
    # whatever the user locale is (comm requires the same collation as sort).
    local OLD_DIR="$1"
    local NEW_DIR="$2"
    local OLD_LIST NEW_LIST
    OLD_LIST="$(cd "${OLD_DIR}" 2>/dev/null && find . -type f | LC_ALL=C sort | grep -v '/Makefile' | grep -v '/Makefile\..*$')"
    NEW_LIST="$(cd "${NEW_DIR}" && find . -type f | LC_ALL=C sort | grep -v '/Makefile' | grep -v '/Makefile\..*$')"
    local ADDED REMOVED
    ADDED="$(LC_ALL=C comm -13 <(echo "${OLD_LIST}") <(echo "${NEW_LIST}"))"
    REMOVED="$(LC_ALL=C comm -23 <(echo "${OLD_LIST}") <(echo "${NEW_LIST}"))"
    if [ -n "${ADDED}" ]; then
        msg "New files in $(basename "${OLD_DIR}")/:"
        echo "${ADDED}" | sed 's/^/    + /'
    fi
    if [ -n "${REMOVED}" ]; then
        msg "Removed files in $(basename "${OLD_DIR}")/:"
        echo "${REMOVED}" | sed 's/^/    - /'
    fi
    if [ -z "${ADDED}" ] && [ -z "${REMOVED}" ]; then
        msg "$(basename "${OLD_DIR}")/: no file added or removed (contents may still differ)."
    fi
}

for SUBDIR in "${LIBRAW_SUBDIRS[@]}"; do

    DK_SUBDIR="${DK_LIBRAW}/${SUBDIR}"
    LR_SUBDIR="${LIBRAW_DIR}/${SUBDIR}"

    [ -d "${LR_SUBDIR}" ] || die "Missing '${LR_SUBDIR}' in the LibRaw checkout."

    msg "Processing '${SUBDIR}/'..."
    compare_dirs "${DK_SUBDIR}" "${LR_SUBDIR}"

    if [ "${DRYRUN}" -eq 1 ]; then
        msg "[dry-run] ${SUBDIR}/ would be deleted and re-imported."
        continue
    fi

    ask_to_continue

    rm -rf "${DK_SUBDIR}"
    cp -a "${LR_SUBDIR}" "${DK_SUBDIR}"

    # Drop the upstream build system files: digiKam provides its own CMake
    # rules, the LibRaw Makefiles have nothing to do in the git tree.

    find "${DK_SUBDIR}" -type f -name 'Makefile*' -delete

done

# ---------------------------------------------------------------- Step 4: new supported cameras

msg "Step 4: new supported cameras report"

# The supported camera list lives in src/tables/cameralist.cpp as an array of
# "Maker Model" strings (static_camera_list[]). Report the entries added or
# removed by this LibRaw update, comparing the previous digiKam list (saved
# before the re-import) with the new LibRaw one.

LR_CAMERALIST="${LIBRAW_DIR}/src/tables/cameralist.cpp"

extract_camera_list()
{
    # $1 = cameralist.cpp file
    grep -o '"[^"]*"' "${1}" 2>/dev/null | sed 's/^"//; s/"$//' | LC_ALL=C sort -u
}

if [ -n "${CAMERALIST_TMP}" ] && [ -f "${LR_CAMERALIST}" ]; then

    CAM_ADDED="$(LC_ALL=C comm -13 <(extract_camera_list "${CAMERALIST_TMP}") <(extract_camera_list "${LR_CAMERALIST}"))"
    CAM_REMOVED="$(LC_ALL=C comm -23 <(extract_camera_list "${CAMERALIST_TMP}") <(extract_camera_list "${LR_CAMERALIST}"))"
    CAM_TOTAL="$(extract_camera_list "${LR_CAMERALIST}" | grep -c .)"

    if [ -n "${CAM_ADDED}" ]; then
        msg "New supported cameras ($(echo "${CAM_ADDED}" | grep -c .) added, ${CAM_TOTAL} total):"
        echo "${CAM_ADDED}" | sed 's/^/    + /'
    else
        msg "No new supported camera."
    fi

    if [ -n "${CAM_REMOVED}" ]; then
        msg "Removed from the supported camera list ($(echo "${CAM_REMOVED}" | grep -c .)):"
        echo "${CAM_REMOVED}" | sed 's/^/    - /'
    fi

elif [ -z "${CAMERALIST_TMP}" ]; then
    msg "No previous cameralist.cpp found in the digiKam tree. Report skipped."
else
    warn "Missing '${LR_CAMERALIST}' in the LibRaw checkout. Report skipped."
fi

[ -n "${CAMERALIST_TMP}" ] && rm -f "${CAMERALIST_TMP}"

# ---------------------------------------------------------------- Step 5: CRLF to LF

msg "Step 5: converting Windows CRLF line endings to LF"

# Integrated equivalent of the historical core/libs/rawengine/libraw/crlf2lf.sh
# (removed from the tree): the LibRaw sources can use CRLF and must be
# converted to LF for KDE git.
# Original logic: for each file, if 'file' reports CRLF, strip CR (and the
# legacy CP/M EOF character, as tr -d '\15\32' does) in place.

CRLF_CONVERTED=0

convert_crlf2lf()
{
    # $1 = directory to process
    local F
    find "${1}" -type f | while read -r F; do
        if file "${F}" | grep -q "CRLF"; then
            if [ "${DRYRUN}" -eq 1 ]; then
                msg "[dry-run] CRLF -> LF: ${F}"
            else
                tr -d '\15\32' < "${F}" > "${F}.tr" && mv -f "${F}.tr" "${F}"
                msg "Patched EOL of file: ${F}"
            fi
        fi
    done
}

if command -v file >/dev/null 2>&1; then
    convert_crlf2lf "${DK_LIBRAW}"
    [ "${DRYRUN}" -eq 1 ] && msg "[dry-run] CRLF conversion report above (nothing written)."
else
    warn "The 'file' command is not available. CRLF -> LF conversion SKIPPED."
    warn "Install 'file' and re-run, or convert the files manually."
fi

# ---------------------------------------------------------------- Step 6: libraw_manifest.txt

msg "Step 6: updating libraw_manifest.txt"

DK_MANIFEST="${DK_LIBRAW}/libraw_manifest.txt"

if echo "${LIBRAW_COMMIT}" | grep -qE '^[0-9a-f]{7,40}$'; then

    LR_DATE="$(date +%F)"

    if [ "${DRYRUN}" -eq 1 ]; then
        msg "[dry-run] manifest would be written as:"
        echo "    +LIBRAW Snapshot ${LR_DATE}"
        echo "    libraw:${LIBRAW_COMMIT}"
    else
        {
            echo "+LIBRAW Snapshot ${LR_DATE}"
            echo "libraw:${LIBRAW_COMMIT}"
        } > "${DK_MANIFEST}"
        msg "libraw_manifest.txt updated (snapshot ${LR_DATE}, commit ${LIBRAW_COMMIT})."
    fi

else

    warn "LibRaw git commit unknown (${LIBRAW_COMMIT})."
    warn "${DK_MANIFEST} left untouched. Update it manually, e.g.:"
    warn "  +LIBRAW Snapshot $(date +%F) / libraw:<libraw-git-sha1>"

fi

# ---------------------------------------------------------------- Step 7: CMake source lists

msg "Step 7: regenerating CMake source lists"

# 4a. libraw_LIB_SRCS in core/libs/rawengine/CMakeLists.txt

RAWENGINE_CML="${DK_RAWENGINE}/CMakeLists.txt"

# Compute the list of sources to compile from the freshly imported tree.
# Rule: all *.cpp under libraw/src/ except the *_ph.cpp placeholders,
# plus any *_ph.cpp file which was already listed before the update.

OLD_PH_FILES="$(sed -n '/^set(libraw_LIB_SRCS/,/^)/p' "${RAWENGINE_CML}" 2>/dev/null \
                | grep -o 'libraw/src/[^ ]*_ph\.cpp' | sort -u)"

NEW_SRCS="$(cd "${DK_LIBRAW}" 2>/dev/null && find src -type f -name '*.cpp' ! -name '*_ph.cpp' | LC_ALL=C sort)"

for PH in ${OLD_PH_FILES}; do
    PH_REL="${PH#libraw/}"
    if [ -f "${DK_LIBRAW}/${PH_REL}" ] && ! echo "${NEW_SRCS}" | grep -qx "${PH_REL}"; then
        NEW_SRCS="$(echo "${NEW_SRCS}"; echo "${PH_REL}")"
    fi
done
NEW_SRCS="$(echo "${NEW_SRCS}" | sed '/^$/d' | LC_ALL=C sort)"

generate_libraw_srcs_block()
{
    # Emit the new set(libraw_LIB_SRCS ...) block on stdout.
    echo "set(libraw_LIB_SRCS"
    echo "${NEW_SRCS}" | while read -r F; do
        echo "    \${CMAKE_CURRENT_SOURCE_DIR}/libraw/${F}"
    done
    echo ")"
}

if [ "${DRYRUN}" -eq 1 ]; then
    msg "[dry-run] ${RAWENGINE_CML} libraw_LIB_SRCS block would be regenerated:"
    diff <(sed -n '/^set(libraw_LIB_SRCS/,/^)/p' "${RAWENGINE_CML}") <(generate_libraw_srcs_block) || true
else
    # Splice: replace the block from 'set(libraw_LIB_SRCS' to the next line ')'.
    awk -v BLOCK="$(generate_libraw_srcs_block)" '
        BEGIN { inblock = 0 }
        /^set\(libraw_LIB_SRCS/ { print BLOCK; inblock = 1; next }
        inblock && /^\)/ { inblock = 0; next }
        !inblock { print }
    ' "${RAWENGINE_CML}" > "${RAWENGINE_CML}.new" \
        || die "Cannot rewrite ${RAWENGINE_CML}."

    # Sanity check: same number of source entries, block still present.
    NEW_COUNT="$(echo "${NEW_SRCS}" | grep -c 'cpp')"
    GOT_COUNT="$(sed -n '/^set(libraw_LIB_SRCS/,/^)/p' "${RAWENGINE_CML}.new" | grep -c 'cpp')"
    [ "${NEW_COUNT}" -eq "${GOT_COUNT}" ] || die "Sanity check failed rewriting libraw_LIB_SRCS (${NEW_COUNT} != ${GOT_COUNT}). File left as ${RAWENGINE_CML}.new"

    mv -f "${RAWENGINE_CML}.new" "${RAWENGINE_CML}"
    msg "${RAWENGINE_CML} updated: ${NEW_COUNT} LibRaw source files listed."
fi

# 4b. LIBRAW_BUILD_SAMPLES() calls in core/tests/rawengine/CMakeLists.txt

TESTS_CML="${DK_TESTS_RAWENGINE}/CMakeLists.txt"

NEW_SAMPLES="$(cd "${DK_LIBRAW}" 2>/dev/null && find samples -maxdepth 1 -type f -name '*.cpp' | LC_ALL=C sort | while read -r F; do basename "${F}"; done)"

generate_samples_block()
{
    echo "${NEW_SAMPLES}" | while read -r S; do
        echo "LIBRAW_BUILD_SAMPLES(${S})"
    done
}

if [ "${DRYRUN}" -eq 1 ]; then
    msg "[dry-run] ${TESTS_CML} LIBRAW_BUILD_SAMPLES() calls would be regenerated:"
    diff <(grep '^LIBRAW_BUILD_SAMPLES(' "${TESTS_CML}") <(generate_samples_block) || true
else
    awk -v BLOCK="$(generate_samples_block)" '
        BEGIN { done = 0 }
        /^LIBRAW_BUILD_SAMPLES\(.+\.cpp\)/ {
            if (!done) { print BLOCK; done = 1 }
            next
        }
        { print }
    ' "${TESTS_CML}" > "${TESTS_CML}.new" \
        || die "Cannot rewrite ${TESTS_CML}."

    if [ "$(grep -c '^LIBRAW_BUILD_SAMPLES(' "${TESTS_CML}.new")" -ne "$(echo "${NEW_SAMPLES}" | grep -c .)" ]; then
        die "Sanity check failed rewriting LIBRAW_BUILD_SAMPLES(). File left as ${TESTS_CML}.new"
    fi

    mv -f "${TESTS_CML}.new" "${TESTS_CML}"
    msg "${TESTS_CML} updated: $(echo "${NEW_SAMPLES}" | grep -c .) C++ CLI samples listed."
fi

# Warn about C samples not referenced in the CMake file.

C_SAMPLES="$(cd "${DK_LIBRAW}" 2>/dev/null && find samples -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort | while read -r F; do basename "${F}"; done)"

for CSAMPLE in ${C_SAMPLES}; do
    grep -q "LIBRAW_BUILD_SAMPLES(${CSAMPLE})" "${TESTS_CML}" \
        || warn "C sample '${CSAMPLE}' is not referenced in ${TESTS_CML}. Check if it must be added to the LCMS2 conditional block."
done

# ---------------------------------------------------------------- Step 8: libraw_types.h patch

msg "Step 8: patching libraw/libraw_types.h (Windows linkage)"

DK_TYPES_H="${DK_LIBRAW}/libraw/libraw_types.h"

apply_libraw_patch()
{
    # Apply ${PATCH_DATA} (a unified diff, paths relative to ${DK_LIBRAW}).
    # Preferred: the 'patch' command (fuzz tolerant). Fallback: python3 with
    # a context-searching applier, which also tolerates line drifts.
    # Sets APPLIED=applied|already|failed.

    APPLIED="failed"

    if command -v patch >/dev/null 2>&1; then

        local TMP_PATCH
        TMP_PATCH="$(mktemp "${TMPDIR:-/tmp}/libraw_patch.XXXXXX")"
        printf '%s\n' "${PATCH_DATA}" > "${TMP_PATCH}"

        if [ "${DRYRUN}" -eq 1 ]; then
            if (cd "${DK_LIBRAW}" && patch -p1 --dry-run --forward < "${TMP_PATCH}" >/dev/null 2>&1); then
                APPLIED="would-apply"
            elif (cd "${DK_LIBRAW}" && patch -p1 --dry-run --forward -R < "${TMP_PATCH}" >/dev/null 2>&1); then
                APPLIED="already"
            fi
        else
            if (cd "${DK_LIBRAW}" && patch -p1 --dry-run --forward --quiet < "${TMP_PATCH}" >/dev/null 2>&1); then
                (cd "${DK_LIBRAW}" && patch -p1 --forward --no-backup-if-mismatch < "${TMP_PATCH}") \
                    || { rm -f "${TMP_PATCH}"; die "Failed to apply the libraw_types.h patch."; }
                APPLIED="applied"
            elif (cd "${DK_LIBRAW}" && patch -p1 --dry-run --forward -R --quiet < "${TMP_PATCH}" >/dev/null 2>&1); then
                APPLIED="already"
            fi
        fi

        rm -f "${TMP_PATCH}"

    elif command -v python3 >/dev/null 2>&1; then

        local PY_RESULT
        PY_RESULT="$(PATCH_TARGET="${DK_TYPES_H}" \
                     PATCH_DATA="${PATCH_DATA}" \
                     DRYRUN_MODE="${DRYRUN}" \
                     python3 - <<'PYEOF'
import os, re, sys

target = os.environ["PATCH_TARGET"]
patch  = os.environ["PATCH_DATA"]
dryrun = os.environ["DRYRUN_MODE"] == "1"

hunks = re.findall(r"@@ -(\d+),\d+ \+\d+,\d+ @@.*\n((?:[ +-].*\n)+)", patch)
if not hunks:
    sys.exit(1)

lines = open(target, "r").read().split("\n")
out = list(lines)

def find(seq, guess):
    for i in sorted(range(len(out) - len(seq) + 1), key=lambda i: abs(i - guess)):
        if out[i:i + len(seq)] == seq:
            return i
    return None

already = True
applied = False
for start, h in hunks:
    hl = h.split("\n")[:-1]
    old = [l[1:] for l in hl if l[0] in " -"]
    new = [l[1:] for l in hl if l[0] in " +"]
    guess = int(start) - 1
    pos = find(old, guess)
    if pos is None:
        if find(new, guess) is None:   # not already applied either
            sys.exit(1)
        continue                        # already applied
    already = False
    if dryrun:
        continue
    out[pos:pos + len(old)] = new
    applied = True

if not dryrun and applied:
    open(target, "w").write("\n".join(out))

print("WOULD_APPLY" if dryrun else "APPLIED" if not already else "ALREADY")
PYEOF
)" || { APPLIED="failed"; return 0; }

        case "${PY_RESULT}" in
            APPLIED)    APPLIED="applied" ;;
            WOULD_APPLY) APPLIED="would-apply" ;;
            ALREADY)   APPLIED="already" ;;
            *)         APPLIED="failed" ;;
        esac

    else
        APPLIED="no-tool"
    fi
}

if [ -z "${PATCH_DATA//[[:space:]]/}" ]; then
    warn "Skipped: no patch data available."
elif [ ! -f "${DK_TYPES_H}" ]; then
    warn "Skipped: '${DK_TYPES_H}' not found."
else
    apply_libraw_patch

    if [ "${APPLIED}" = "no-tool" ]; then
        warn "Skipped: neither 'patch' nor 'python3' is available on this system."
        warn "Apply the embedded libraw_types.h patch manually."
    elif [ "${APPLIED}" = "failed" ]; then
        warn "The libraw_types.h patch does NOT apply (neither forward nor reverse)."
        warn "Refresh the embedded patch against the new libraw_types.h and re-run this step."
    elif [ "${APPLIED}" = "already" ]; then
        msg "Patch is already applied. Skipped."
    elif [ "${APPLIED}" = "would-apply" ]; then
        msg "[dry-run] patch applies cleanly."
    else
        msg "Patch applied to libraw/libraw_types.h."
    fi
fi

# ---------------------------------------------------------------- Step 9: report

msg "Step 9: summary"

echo "---------------------------------------------------------------------"
echo " LibRaw imported : ${LIBRAW_COMMIT} (${LIBRAW_COMMIT_DATE})"
echo " LibRaw version  : ${LR_VER}"
echo " digiKam tree    : ${DIGIKAM_DIR}"
echo "---------------------------------------------------------------------"

if echo "${LIBRAW_COMMIT}" | grep -qE '^[0-9a-f]{12,40}$'; then
    LR_COMMIT_SHORT="$(echo "${LIBRAW_COMMIT}" | cut -c1-12)"
else
    LR_COMMIT_SHORT=""
fi

LR_COMMIT_MSG="update internal LibRaw to rolling release ${LR_VER}"
[ -n "${LR_COMMIT_SHORT}" ] && LR_COMMIT_MSG="${LR_COMMIT_MSG} (${LR_COMMIT_SHORT})"

if [ "${DRYRUN}" -eq 0 ] && git -C "${DIGIKAM_DIR}" rev-parse --git-dir >/dev/null 2>&1; then
    msg "Git status of the LibRaw area:"
    git -C "${DIGIKAM_DIR}" status --porcelain -- core/libs/rawengine/libraw core/libs/rawengine/CMakeLists.txt core/tests/rawengine/CMakeLists.txt | sed 's/^/    /'
fi

cat <<EOF

Next steps (manual):

  1. Compile the whole digiKam under Linux and check the rawengine parts:
       raw2png_cli, librawinfo_cli, and the LibRaw samples.
  2. If OK, stage and commit, e.g.:

       git add core/libs/rawengine/libraw \\
               core/libs/rawengine/CMakeLists.txt \\
               core/tests/rawengine/CMakeLists.txt

       git commit -m "${LR_COMMIT_MSG}"

  3. Check the macOS and Windows bundles compilation.

  4. If the libraw_types.h patch was skipped or refreshed, double-check the
     Windows linkage (DllDef block) before releasing the bundles.

EOF

msg "Done."
