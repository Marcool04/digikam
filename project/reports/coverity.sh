#!/bin/bash

# SPDX-FileCopyrightText: 2013-2026 by Gilles Caulier, <caulier dot gilles at gmail dot com>
#
# Run Coverity Scan static analyzer on whole digiKam source code.
# https://scan.coverity.com/
#
# Before to run this script you must:
#
# - Install Coverity Scan to /opt/ from https://scan.coverity.com/download?tab=cxx
# - Export binary path /opt/_coverity_version_/bin to PATH variable
# - Export $DKCoverityToken Shell variable with token of digiKam project given by Coverity SCAN web interface.
#
# Example in .bashrc:
#
# export DKCoverityToken=xxxxxxx
# export PATH=$PATH:/opt/cov-analysis-linux64-2020.09/bin
#
# SPDX-License-Identifier: BSD-3-Clause
#

# Halt and catch errors
set -eE
trap 'PREVIOUS_COMMAND=$THIS_COMMAND; THIS_COMMAND=$BASH_COMMAND' DEBUG
trap 'echo "FAILED COMMAND: $PREVIOUS_COMMAND"' ERR

. ./common.sh

StartScript
checksCPUCores

ORIG_WD="`pwd`"

if [[ ! -d /opt/qt6 ]] ; then

    echo "Qt6 install not present in /opt/qt6."
    echo "Please install Qt6 with https://github.com/cgilles/digikam-install-deps"
    echo "Aborted..."
    exit 1

fi

# Check run-time dependencies

if ! which cov-build ; then

    echo "Coverity SCAN Toolkit is not installed!"
    echo "See https://scan.coverity.com/download?tab=cxx for details."
    exit 1

fi

# Check if Coverity token is set.

if [ -z "$DKCoverityToken" ] ; then

    echo "Coverity SCAN token variable is not set!"
    exit 1

fi

echo "Check Coverity SCAN Toolkit passed..."

cd $ORIG_WD/../..

# Get active git branches to create report description string

desc="digiKam-$(parseGitBranch)$(parseGitHash)"

# Clean, configure, and build...

rm -fr build.coverity
mkdir -p build.coverity
cd build.coverity

export Qt6_DIR=/opt/qt6
export CMAKE_BINARY=/opt/qt6/bin/cmake

$CMAKE_BINARY -G "Unix Makefiles" \
      -DCMAKE_BUILD_TYPE=Debug \
      -DBUILD_TESTING=ON \
      -DENABLE_GUI_TRANSLATIONS=OFF \
      -DENABLE_KFILEMETADATASUPPORT=ON \
      -DENABLE_AKONADICONTACTSUPPORT=ON \
      -DENABLE_MARIADBSUPPORT=ON \
      -DENABLE_INTERNALMARIADB=ON \
      -DENABLE_MEDIAPLAYER=ON \
      -DENABLE_DBUS=ON \
      -DENABLE_APPSTYLES=ON \
      -DENABLE_GEOLOCATION=ON \
      -DENABLE_NLSEARCH_LLAMACPP=ON \
      -Wno-dev \
      ..

cd $ORIG_WD/../../build.coverity

cov-build --dir cov-int --tmpdir ~/tmp make -j$CPU_CORES

# Archive and upload results...

cd $ORIG_WD/../../build.coverity

tar czvf myproject.tgz cov-int

cd $ORIG_WD/../../build.coverity

echo "-- SCAN Import description --"
echo $desc
echo "Analysis archive to upload:"
file myproject.tgz
du -H myproject.tgz
echo "-----------------------------"

echo "Coverity Scan tarball 'myproject.tgz' uploading in progress..."

# To be sure that resolve domain is in cache

nslookup scan.coverity.com

# To measure uploading time

SECONDS=0

echo "Initialize the build and fetch a Coverity cloud upload url."

curl -X POST \
     -d version="git" \
     -d description="$desc" \
     -d email=digikam-devel@kde.org \
     -d token=$DKCoverityToken \
     -d file_name="'myproject.tgz'" \
     https://scan.coverity.com/projects/285/builds/init \
     | tee response

echo "Store Coverity response data to use in later stages."

upload_url=$(jq -r '.url' response)
build_id=$(jq -r '.build_id' response)

echo "Upload the tarball to the Coverity loud. This can take a while..."

curl -X PUT \
     --progress-bar \
     --header 'Content-Type: application/json' \
     --upload-file $ORIG_WD/../../build.coverity/myproject.tgz \
     $upload_url

RVAL=$?

if [[ $RVAL == 0 ]] ; then

    echo "Trigger the build on Coverity-Scan on-line analyzer."

    curl -X PUT \
         -d token=$DKCoverityToken \
         https://scan.coverity.com/projects/285/builds/$build_id/enqueue

    echo ""
    echo "Done. Coverity Scan tarball 'myproject.tgz' is uploaded and registered."
    echo "That took approximately $SECONDS seconds to upload."
    echo "File will be post processed for analyze. A mail notification will be send to digikam-devel@kde.org when done."

    rm -fr $ORIG_WD/../../build.coverity

else

    echo ""
    echo "Failed to upload tarball 'myproject.tgz' to Coverity Scan [$RVAL]"

fi

TerminateScript
