/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-18
 * Description : a digiKam plugin to sync albums with an Immich
 *               web-service (pull originals, push finished files,
 *               metadata round-trips through XMP sidecars).
 *
 * SPDX-FileCopyrightText: 2026 by Christian McHugh <mchugh19@users.noreply.github.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>

// Local includes

#include "immichitem.h"

namespace DigikamGenericImmichPlugin
{

/**
 * @brief Connection settings for one Immich server: base URL and API key.
 * The non-secret settings are persisted in digiKam's configuration
 * (group "Immich Settings"). The API key is stored in KWallet when
 * the plugin is built with KWallet and a wallet is available, with
 * the same configuration group kept as a fallback for builds and
 * systems where the wallet cannot be used.
 *
 * The wallet is opened asynchronously: a synchronous open blocks
 * until the user answers the unlock prompt, and a wallet whose
 * unlock stalls freezes the whole application. Until the wallet
 * answers, the configuration copy of the key (if any) is the
 * provisional one; apiKeyChanged() announces the wallet's key
 * when it arrives. Setting StoreApiKeyInConfig to true in the
 * configuration file keeps the key there and never opens the
 * wallet at all; there is deliberately no GUI for it.
 *
 * The API key needs these permissions on the Immich server
 * (names as of Immich 3.3.3):
 * asset.upload, asset.read, asset.download, asset.view,
 * album.read, album.create, albumAsset.create.
 */
class ImmichSession : public QObject
{
    Q_OBJECT

public:

    ImmichSession();
    ~ImmichSession();

    // One session per plugin instance, always used through a
    // pointer; copying it would duplicate the settings and the
    // listing cache by accident.

    ImmichSession(const ImmichSession&)            = delete;
    ImmichSession& operator=(const ImmichSession&) = delete;

    const QString& url()    const;
    const QString& apiKey() const;

    /**
     * @brief Last folder an album was downloaded to (dialog start).
     */
    const QString& downloadDir() const;

    /**
     * @brief What an export does with the previous copy of a photo
     * that was edited in digiKam: "stack" (the new version
     * becomes the primary of a stack over the old one) or
     * "trash" (overwrite: the old copy goes to Immich's trash).
     */
    const QString& replaceMode() const;

    /**
     * @brief Export destination choice: "library" (no album) or
     * "album" (the album picked in the export window).
     */
    const QString& exportTargetMode() const;

    void setUrl(const QString& newUrl);
    void setApiKey(const QString& newKey);
    void setDownloadDir(const QString& dir);
    void setReplaceMode(const QString& mode);
    void setExportTargetMode(const QString& mode);

    void save();
    void load();

    /**
     * @brief Contents listings by source key ("album:<id>" or
     * "tag:<id>"), cached for the session. The cache lives
     * here, not in a tool window, so it survives the windows,
     * which are created on demand and destroy themselves when
     * closed.
     */
    bool                  hasListing(const QString& key) const;
    QList<ImmichAssetRef> listing(const QString& key) const;
    void                  cacheListing(const QString& key,
                                       const QList<ImmichAssetRef>& assets);
    void                  invalidateListing(const QString& key);
    void                  clearListings();

Q_SIGNALS:

    /**
     * @brief The wallet opened after load() returned and its key
     * replaced the provisional configuration key.
     */
    void apiKeyChanged();

private Q_SLOTS:

    void slotWalletOpened(bool success);

private:

    void openWalletAsync();

    class Private;
    Private* const d = nullptr;
};

} // namespace DigikamGenericImmichPlugin

