/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-12-03
 * Description : unit test for the sidebar tag filter check-state restoration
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

namespace Digikam
{
class TAlbum;
}

class TestTagFilterView : public QObject
{
    Q_OBJECT

public:

    explicit TestTagFilterView(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    void testRestoresCheckedTag();
    void testRestoresPartiallyCheckedTag();
    void testRestoreDisabledByDefault();
    void testRestoreNotificationCount();
    void testRestoreNotificationCountNonRecursive();
    void testRestoreEmitsCheckedTagsChanged();
    void testSaveStateWritesCheckStateEntries();
    void testRestoreLateTag();
    void testRestoreLatePartialTag();
    void testLateRemovalKeepsPendingRestore();

private:

    void verifyRestoreLateTag(Qt::CheckState expectedState);

    QString m_dbPath;
    Digikam::TAlbum* m_checkStateParent     = nullptr;
    Digikam::TAlbum* m_checkStateChild      = nullptr;
    Digikam::TAlbum* m_checkStateGrandchild = nullptr;
};
