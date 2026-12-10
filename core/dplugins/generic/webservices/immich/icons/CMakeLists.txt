#
# SPDX-FileCopyrightText: 2026 by Christian McHugh <mchugh19@users.noreply.github.com>
#
# SPDX-License-Identifier: BSD-3-Clause
#

file(GLOB _icons_files *.png *.svgz)
ecm_install_icons(ICONS       ${_icons_files}
                  DESTINATION ${KDE_INSTALL_FULL_ICONDIR}
)
