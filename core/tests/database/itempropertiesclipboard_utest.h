/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-25
 * Description : Unit tests for ItemPropertiesClipboard class
 *
 * SPDX-FileCopyrightText: 2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2026 by Madhur Kumar <your_email>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QTest>
#include <QObject>

class ItemPropertiesClipboardTest : public QObject
{
    Q_OBJECT

public:

    explicit ItemPropertiesClipboardTest(QObject* const parent = nullptr);
    ~ItemPropertiesClipboardTest() override;

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();

    void testDefaultState();
    void testJsonSerialization();
    void testFormattedTextLabels();
    void testClipboardMimeInterplay();
    void testTagsCacheTranslation();
    void testSelectivePasteHub();
};
