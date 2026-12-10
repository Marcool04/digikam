/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-29
 * Description : an unit-test to check PNG embedded text chunk parsing
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QString>
#include <QObject>

// Local includes

#include "dimg.h"

using namespace Digikam;

class DImgPNGTextTest : public QObject
{
    Q_OBJECT

public:

    explicit DImgPNGTextTest(QObject* const parent = nullptr);

private Q_SLOTS:

    void testPNGEmbeddedText();
};
