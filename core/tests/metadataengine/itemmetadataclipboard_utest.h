/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-28
 * Description : unit-test to verify ItemMetadataClipboard operations,
 *               whitelist/blacklist rules, type preservation, merge semantics,
 *               and capability filtering.
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>

class ItemMetadataClipboardTest : public QObject
{
    Q_OBJECT

public:

    explicit ItemMetadataClipboardTest(QObject* const parent = nullptr);

private Q_SLOTS:

    void initTestCase();
    void cleanup();

    void testWhitelistAndBlacklistRules();
    void testWhitelistRoundTrip();
    void testTypePreservation();
    void testMergeSemantics();
    void testCapabilityFiltering();
    void testFileRoundTrip();
    void testFormattedTextAndClipboard();
};
