#!/bin/bash

# ============================================================
#
# This file is a part of digiKam project
# https://www.digikam.org
#
# Date:        2026-11-21
# Description: List the most heavy C++ source files from the hierarchy
#
# Copyright (C) 2011-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#
# ============================================================

# Directories to exclude (prefixes).

BLACKLIST=("extra" "mediaserver" "libpgf" "libraw" "engine")

# Number of top files to list (default 30).

NB="${1:-30}"

# Directory to start (default ../../core)

ROOT="${2:-../../core}"

# Build find -name options as an array (safe with spaces/patterns).

PRUNE_OPTS=()

for dir in "${BLACKLIST[@]}"; do

    PRUNE_OPTS+=(-name "${dir}*" -o)

done

# Remove the trailing -o.
unset 'PRUNE_OPTS[-1]'

# -prune: do not descend into blacklisted directories.

find "$ROOT" \( -type d \( "${PRUNE_OPTS[@]}" \) -prune \) -o \
        -type f -name "*.cpp" -exec du -h {} + | sort -rh | head -"$NB"
