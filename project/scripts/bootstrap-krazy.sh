#!/bin/bash

# SPDX-FileCopyrightText: 2008-2026 by Gilles Caulier, <caulier dot gilles at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#
# Copy this script on root folder where are source code
# https://github.com/Krazy-collection/krazy

sudo apt install libxml-perl libxml-libxml-perl libyaml-libyaml-perl libyaml-perl libjson-perl

sudo QMAKE=/opt/qt6/bin/qmake ./install.sh /opt/krazy
