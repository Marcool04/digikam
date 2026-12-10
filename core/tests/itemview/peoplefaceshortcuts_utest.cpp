/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * SPDX-FileCopyrightText: 2026 digiKam contributors
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include <QStandardItemModel>
#include <QTest>

#include "peoplefaceshortcuts.h"
#include "tagregion.h"

using namespace Digikam;

class PeopleFaceShortcutsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:

    void selectedFaces();
    void fallbackFace();
};

void PeopleFaceShortcutsTest::selectedFaces()
{
    QStandardItemModel model(6, 1);
    const FaceTagsIface faces[] =
    {
        FaceTagsIface(FaceTagsIface::UnconfirmedName, 1, 10, TagRegion()),
        FaceTagsIface(FaceTagsIface::UnconfirmedName, 2, 20, TagRegion()),
        FaceTagsIface(FaceTagsIface::UnknownName,     3,  1, TagRegion()),
        FaceTagsIface(FaceTagsIface::IgnoredName,     4,  2, TagRegion()),
        FaceTagsIface(FaceTagsIface::ConfirmedName,   5, 10, TagRegion())
    };

    QList<QModelIndex> indexes;

    for (int row = 0 ; row < model.rowCount() ; ++row)
    {
        indexes << model.index(row, 0);

        if (row < 5)
        {
            model.setData(indexes.constLast(), faces[row].toVariant(), ItemModel::ExtraDataRole);
        }
    }

    const auto confirm = peopleFaceShortcutTargets(indexes, QModelIndex(), AssignNameWidget::ConfirmFace);
    QCOMPARE(confirm.size(), 2);
    QCOMPARE(confirm.value(10), QList<QPersistentModelIndex>({ indexes[0] }));
    QCOMPARE(confirm.value(20), QList<QPersistentModelIndex>({ indexes[1] }));

    const auto reject = peopleFaceShortcutTargets(indexes, QModelIndex(), AssignNameWidget::RejectSuggestion);
    QCOMPARE(reject.value(0), QList<QPersistentModelIndex>({ indexes[0], indexes[1] }));

    const auto ignore = peopleFaceShortcutTargets(indexes, QModelIndex(), AssignNameWidget::IgnoreFace);
    QCOMPARE(ignore.value(0), QList<QPersistentModelIndex>({ indexes[0], indexes[1], indexes[2] }));

    const auto remove = peopleFaceShortcutTargets(indexes, QModelIndex(), AssignNameWidget::RemoveFace);
    QCOMPARE(remove.value(0), QList<QPersistentModelIndex>({ indexes[0], indexes[1], indexes[2], indexes[3], indexes[4] }));
}

void PeopleFaceShortcutsTest::fallbackFace()
{
    QStandardItemModel model(2, 1);
    const QModelIndex first  = model.index(0, 0);
    const QModelIndex second = model.index(1, 0);
    model.setData(first, FaceTagsIface(FaceTagsIface::UnconfirmedName, 1, 10, TagRegion()).toVariant(),
                  ItemModel::ExtraDataRole);
    model.setData(second, FaceTagsIface(FaceTagsIface::UnconfirmedName, 2, 20, TagRegion()).toVariant(),
                  ItemModel::ExtraDataRole);

    const auto selected = peopleFaceShortcutTargets({ first }, second, AssignNameWidget::ConfirmFace);
    QCOMPARE(selected.keys(), QList<int>({ 10 }));

    const auto current = peopleFaceShortcutTargets({}, second, AssignNameWidget::ConfirmFace);
    QCOMPARE(current.value(20), QList<QPersistentModelIndex>({ second }));
    QVERIFY(peopleFaceShortcutTargets({}, QModelIndex(), AssignNameWidget::ConfirmFace).isEmpty());
}

QTEST_GUILESS_MAIN(PeopleFaceShortcutsTest)

#include "peoplefaceshortcuts_utest.moc"
