/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-27
 * Description : Clipboard for copying and pasting image metadata tags
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>
#include <QStringList>

// Local includes

#include "digikam_export.h"
#include "iteminfo.h"
#include "dmetadata.h"

namespace Digikam
{

class DIGIKAM_GUI_EXPORT ItemMetadataClipboard : public QObject
{
    Q_OBJECT

public:

    static ItemMetadataClipboard* instance();

    ~ItemMetadataClipboard()                      override;

public:

    bool hasData()                          const;
    void clear();

    void copy(const ItemInfo& info);
    void copy(const QString& filePath);
    void copy(const DMetadata& meta);

    void paste(const QList<ItemInfo>& targets, QWidget* const parent = nullptr);

    /**
     * Programmatic batch apply method for write path and unit tests
     */
    void applyMetadata(const QList<ItemInfo>& targets, const QStringList& selectedTags);
    void applyMetadata(const QStringList& targetFilePaths, const QStringList& selectedTags);
    bool applyMetadata(DMetadata& targetMeta, const QStringList& selectedTags);

    DMetadata::TagsMap metadataTags()       const;

    /**
     * Human-readable plain text formatting of copied metadata tags for external clipboards (e.g. Kate)
     */
    QString formattedText()                 const;

    /**
     * Standard initial whitelist of tags supported for copying
     */
    static QStringList defaultWhiteList();

    /**
     * Forbidden tags that must never be copied (geometry, camera model, encoding)
     */
    static QStringList blackList();

    /**
     * Check if an Exiv2 key is allowed according to whitelist and blacklist
     */
    static bool isTagAllowed(const QString& exiv2Key);

Q_SIGNALS:

    void signalClipboardChanged(bool hasData);

private:

    ItemMetadataClipboard();
    explicit ItemMetadataClipboard(QObject*) = delete;

private:

    class Private;
    Private* const d = nullptr;

    friend class ItemMetadataClipboardCreator;
};

} // namespace Digikam
