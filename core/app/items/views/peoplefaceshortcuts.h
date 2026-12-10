/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * SPDX-FileCopyrightText: 2026 digiKam contributors
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

#include <QMap>
#include <QPersistentModelIndex>

#include <utility>

#include "assignnamewidget.h"
#include "facetagsiface.h"
#include "itemmodel.h"

namespace Digikam
{

inline QMap<int, QList<QPersistentModelIndex> > peopleFaceShortcutTargets(
    QList<QModelIndex> indexes, const QModelIndex& fallback,
    AssignNameWidget::ShortcutAction action)
{
    if (indexes.isEmpty() && fallback.isValid())
    {
        indexes << fallback;
    }

    QMap<int, QList<QPersistentModelIndex> > targets;

    for (const QModelIndex& index : std::as_const(indexes))
    {
        const FaceTagsIface face = FaceTagsIface::fromVariant(index.data(ItemModel::ExtraDataRole));

        if (((action == AssignNameWidget::ConfirmFace) && face.isUnconfirmedName() && (face.tagId() > 0)) ||
            ((action == AssignNameWidget::RemoveFace) && !face.isNull()) ||
            ((action == AssignNameWidget::RejectSuggestion) && face.isUnconfirmedName()) ||
            ((action == AssignNameWidget::IgnoreFace) && face.isUnconfirmedType()))
        {
            const int key = (action == AssignNameWidget::ConfirmFace) ? face.tagId() : 0;
            targets[key] << QPersistentModelIndex(index);
        }
    }

    return targets;
}

} // namespace Digikam
