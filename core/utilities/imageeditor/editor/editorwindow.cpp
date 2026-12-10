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

EditorWindow::EditorWindow(const QString& name, QWidget* const parent)
    : DXmlGuiWindow(parent),
      d            (new Private)
{
    setConfigGroupName(QLatin1String("ImageViewer Settings"));
    setObjectName(name);
    setFullScreenOptions(FS_EDITOR);

    // Settings containers instance.

    d->exposureSettings            = new ExposureSettingsContainer();
    d->toolIface                   = new EditorToolIface(this);
    m_IOFileSettings               = new IOFileSettings();
/*
    d->waitingLoop                 = new QEventLoop(this);
*/
}

EditorWindow::~EditorWindow()
{
    delete m_canvas;
    delete m_IOFileSettings;
    delete d->toolIface;
    delete d->exposureSettings;
    delete d;
}

SidebarSplitter* EditorWindow::sidebarSplitter() const
{
    return m_splitter;
}

EditorStackView* EditorWindow::editorStackView() const
{
    return m_stackView;
}

ExposureSettingsContainer* EditorWindow::exposureSettings() const
{
    return d->exposureSettings;
}

bool EditorWindow::actionEnabledState() const
{
    return m_actionEnabledState;
}

void EditorWindow::slotComponentsInfo()
{
    LibsInfoDlg* const dlg = new LibsInfoDlg(this);
    dlg->show();
}

void EditorWindow::registerExtraPluginsActions(QString& dom)
{
    DPluginLoader* const dpl      = DPluginLoader::instance();
    dpl->registerEditorPlugins(this);
    dpl->registerRawImportPlugins(this);

    QList<DPluginAction*> actions = dpl->pluginsActions(DPluginAction::Editor, this);

    for (DPluginAction* const ac : std::as_const(actions))
    {
        actionCollection()->addActions(QList<QAction*>() << ac);
        actionCollection()->setDefaultShortcuts(ac, ac->shortcuts());
    }

    dom.replace(QLatin1String("<!-- _DPLUGINS_EDITOR_FILES_ACTIONS_ -->"),     dpl->pluginXmlSections(DPluginAction::EditorFile,     this));
    dom.replace(QLatin1String("<!-- _DPLUGINS_EDITOR_COLORS_ACTIONS_ -->"),    dpl->pluginXmlSections(DPluginAction::EditorColors,   this));
    dom.replace(QLatin1String("<!-- _DPLUGINS_EDITOR_ENHANCE_ACTIONS_ -->"),   dpl->pluginXmlSections(DPluginAction::EditorEnhance,  this));

    QString transformActions;
    transformActions.append(QLatin1String("<Action name=\"editorwindow_transform_rotateauto\" />\n"));
    transformActions.append(QLatin1String("<Action name=\"editorwindow_transform_rotateleft\" />\n"));
    transformActions.append(QLatin1String("<Action name=\"editorwindow_transform_rotateright\" />\n"));
    transformActions.append(QLatin1String("<Action name=\"editorwindow_transform_fliphoriz\" />\n"));
    transformActions.append(QLatin1String("<Action name=\"editorwindow_transform_flipvert\" />\n"));
    transformActions.append(QLatin1String("<Action name=\"editorwindow_transform_crop\" />\n"));
    transformActions.append(QLatin1String("<Separator/>\n"));
    transformActions.append(dpl->pluginXmlSections(DPluginAction::EditorTransform, this));

    dom.replace(QLatin1String("<!-- _DPLUGINS_EDITOR_TRANSFORM_ACTIONS_ -->"), transformActions);
    dom.replace(QLatin1String("<!-- _DPLUGINS_EDITOR_DECORATE_ACTIONS_ -->"),  dpl->pluginXmlSections(DPluginAction::EditorDecorate, this));
    dom.replace(QLatin1String("<!-- _DPLUGINS_EDITOR_FILTERS_ACTIONS_ -->"),   dpl->pluginXmlSections(DPluginAction::EditorFilters,  this));
}

} // namespace Digikam

#include "moc_editorwindow.cpp"
