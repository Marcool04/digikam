/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-18
 * Description : An unit-test to verify Exiv2 tag localization
 *               and language synchronization with digiKam.
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>

class Exiv2LanguageTest : public QObject
{
    Q_OBJECT

public:

    explicit Exiv2LanguageTest(QObject* const parent = nullptr);

private Q_SLOTS:

    void initTestCase();
    void testExiv2UntranslatedLanguageC();
    void testExiv2TranslatedLanguage();
};
