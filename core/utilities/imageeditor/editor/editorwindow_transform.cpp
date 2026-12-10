/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2006-01-20
 * Description : core image editor GUI implementation
 *
 * SPDX-FileCopyrightText: 2006-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2009-2011 by Andi Clemens <andi dot clemens at gmail dot com>
 * SPDX-FileCopyrightText: 2015      by Mohamed_Anwer <m_dot_anwer at gmx dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "editorwindow_p.h"

namespace Digikam
{

void EditorWindow::slotRotateLeftIntoQue()
{
    m_transformQue.append(TransformType::RotateLeft);
}

void EditorWindow::slotRotateRightIntoQue()
{
    m_transformQue.append(TransformType::RotateRight);
}

void EditorWindow::slotRotateAutoIntoQue()
{
    m_transformQue.append(TransformType::RotateAuto);
}

void EditorWindow::slotFlipHIntoQue()
{
    m_transformQue.append(TransformType::FlipHorizontal);
}

void EditorWindow::slotFlipVIntoQue()
{
    m_transformQue.append(TransformType::FlipVertical);
}

} // namespace Digikam
