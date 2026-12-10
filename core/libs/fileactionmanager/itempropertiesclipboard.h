/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-23
 * Description : Clipboard for copying and pasting item properties
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot
 * com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QDateTime>
#include <QObject>
#include <QStringList>

// Local includes

#include "captionvalues.h"
#include "digikam_export.h"
#include "iteminfo.h"
#include "template.h"

namespace Digikam
{

class DIGIKAM_GUI_EXPORT ItemPropertiesClipboard : public QObject
{
  Q_OBJECT

public:

  static ItemPropertiesClipboard *instance();

public:

    ~ItemPropertiesClipboard()            override;

public:

    bool hasData()                  const;
    void clear();

    static QString itemPropertiesMimeType();

    void copy(const ItemInfo& info);
    void copyAsText(const ItemInfo& info);

    void paste(const QList<ItemInfo>& targets, 
               QWidget* const parent = nullptr,
               const QString& destinationTitle = QString());

    QString formattedText()         const;

    QByteArray toJson()             const;
    bool fromJson(const QByteArray& data);

    int rating()                    const;
    int colorLabel()                const;
    int pickLabel()                 const;
    QDateTime dateTime()            const;
    QStringList tagPaths()          const;
    CaptionsMap captions()          const;
    CaptionsMap titles()            const;
    Template metadataTemplate()     const;

Q_SIGNALS:

    void signalClipboardChanged(bool hasData);

private:

    // @note disable
    ItemPropertiesClipboard();
    explicit ItemPropertiesClipboard(QObject*) = delete;

private:

    class Private;
    Private *const d = nullptr;

    friend class ItemPropertiesClipboardCreator;
};

} // namespace Digikam
