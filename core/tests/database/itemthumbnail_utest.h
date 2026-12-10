/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-24
 * Description : unit test for the ThumbnailInfo mime type of database items
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>
#include <QString>

class ItemThumbnailTest : public QObject
{
    Q_OBJECT

public:

    explicit ItemThumbnailTest(QObject* const parent = nullptr);

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();

    void testAudioItemMarkedAndAttemptedViaDbProvider();
    void testAudioCoverViaDbProvider();
    void testImageItemStillGeneratedViaDbProvider();

private:

    QString m_dbPath;
    QString m_collPath;
};
