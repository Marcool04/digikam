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

// Self includes

#include "immichsession.h"

// C++ includes

#include <memory>

// KDE includes

#ifdef HAVE_KF6WALLET
#include <KWallet>
#endif
#include <kconfiggroup.h>
#include <ksharedconfig.h>

#ifndef HAVE_KF6WALLET

// The wallet helpers take a wallet pointer in both build
// flavours; without KWallet the type is only a name here and
// the helpers are stubs that report failure.

namespace KWallet
{
class Wallet;
}

#endif

namespace DigikamGenericImmichPlugin
{

namespace
{

/**
 * @note Function-local statics, not namespace-scope QStrings: a
 * non-POD global is constructed before main() and destroyed
 ¨ after it, which clazy rightly flags.
 */
#ifdef HAVE_KF6WALLET
const QString& walletFolder()
{
    static const QString folder = QStringLiteral("digiKam Immich");
    return folder;
}

const QString& walletEntry()
{
    static const QString entry = QStringLiteral("ApiKey");
    return entry;
}

#endif

// The two helpers take an already-open wallet. Opening is the
// session's job and is always asynchronous (see load()): a
// synchronous open blocks the calling thread until the unlock
// prompt is answered, and a wallet whose unlock stalls (a GPG
// wallet waiting on a pinentry that never comes up, the usual
// case under GNOME) freezes the whole application with it.

bool readWalletApiKey(KWallet::Wallet* const wallet, QString& apiKey)
{
#ifdef HAVE_KF6WALLET
    if (!wallet || !wallet->hasFolder(walletFolder())
        || !wallet->setFolder(walletFolder()))
    {
        return false;
    }

    return wallet->readPassword(walletEntry(), apiKey) == 0;
#else
    Q_UNUSED(wallet)
    Q_UNUSED(apiKey)
    return false;
#endif
}

bool writeWalletApiKey(KWallet::Wallet* const wallet, const QString& apiKey)
{
#ifdef HAVE_KF6WALLET
    if (!wallet)
    {
        return false;
    }

    if (!wallet->hasFolder(walletFolder()) && !wallet->createFolder(walletFolder()))
    {
        return false;
    }

    if (!wallet->setFolder(walletFolder()))
    {
        return false;
    }

    if (apiKey.isEmpty())
    {
        return !wallet->hasEntry(walletEntry())
               || wallet->removeEntry(walletEntry()) == 0;
    }

    return wallet->writePassword(walletEntry(), apiKey) == 0;
#else
    Q_UNUSED(wallet)
    Q_UNUSED(apiKey)
    return false;
#endif
}

} // namespace

class Q_DECL_HIDDEN ImmichSession::Private
{
public:

    QString                                 url;
    QString                                 apiKey;
    QString                                 downloadDir;
    QString                                 replaceMode         = QStringLiteral("stack");
    QString                                 exportTargetMode    = QStringLiteral("library");
    bool                                    storeApiKeyInConfig = false;

    // Wallet resolution, started by load() and finished in
    // slotWalletOpened(): until the wallet answers, the
    // configuration copy of the key is the provisional one.

    enum class WalletState { NotTried, Opening, Open, Unavailable };
    WalletState                             walletState         = WalletState::NotTried;
    QString                                 apiKeyAtLoad;

#ifdef HAVE_KF6WALLET
    std::unique_ptr<KWallet::Wallet>        wallet;
#endif

    QHash<QString, QList<ImmichAssetRef> >  listingCache;
};

ImmichSession::ImmichSession()
    : d(new Private)
{
}

ImmichSession::~ImmichSession()
{
    delete d;
}

const QString& ImmichSession::url() const
{
    return d->url;
}

const QString& ImmichSession::apiKey() const
{
    return d->apiKey;
}

const QString& ImmichSession::downloadDir() const
{
    return d->downloadDir;
}

const QString& ImmichSession::replaceMode() const
{
    return d->replaceMode;
}

const QString& ImmichSession::exportTargetMode() const
{
    return d->exportTargetMode;
}

void ImmichSession::setUrl(const QString& newUrl)
{
    // Store the server root, normalized once here so every
    // consumer sees the same shape: no trailing slash, and no
    // /api suffix (the talker appends it; a user pasting the
    // API base URL gets the root they meant).

    QString cleaned = newUrl.trimmed();

    while (cleaned.endsWith(QLatin1Char('/')))
    {
        cleaned.chop(1);
    }

    if (cleaned.endsWith(QStringLiteral("/api")))
    {
        cleaned.chop(4);
    }

    d->url = cleaned;
}

void ImmichSession::setApiKey(const QString& newKey)
{
    d->apiKey = newKey;
}

void ImmichSession::setDownloadDir(const QString& dir)
{
    d->downloadDir = dir;
}

void ImmichSession::setReplaceMode(const QString& mode)
{
    d->replaceMode = (mode == QStringLiteral("trash")) ? mode : QStringLiteral("stack");
}

void ImmichSession::setExportTargetMode(const QString& mode)
{
    d->exportTargetMode = (mode == QStringLiteral("album")) ? mode : QStringLiteral("library");
}

bool ImmichSession::hasListing(const QString& key) const
{
    return d->listingCache.contains(key);
}

QList<ImmichAssetRef> ImmichSession::listing(const QString& key) const
{
    return d->listingCache.value(key);
}

void ImmichSession::cacheListing(const QString& key,
                                 const QList<ImmichAssetRef>& assets)
{
    d->listingCache.insert(key, assets);
}

void ImmichSession::invalidateListing(const QString& key)
{
    d->listingCache.remove(key);
}

void ImmichSession::clearListings()
{
    d->listingCache.clear();
}

void ImmichSession::openWalletAsync()
{
#ifdef HAVE_KF6WALLET
    if (d->walletState != Private::WalletState::NotTried)
    {
        return;
    }

    if (!KWallet::Wallet::isEnabled())
    {
        d->walletState = Private::WalletState::Unavailable;
        return;
    }

    d->wallet.reset(KWallet::Wallet::openWallet(KWallet::Wallet::NetworkWallet(),
                                                0, KWallet::Wallet::Asynchronous));

    if (!d->wallet)
    {
        d->walletState = Private::WalletState::Unavailable;
        return;
    }

    d->walletState = Private::WalletState::Opening;
    connect(d->wallet.get(), &KWallet::Wallet::walletOpened,
            this, &ImmichSession::slotWalletOpened);
#else
    d->walletState = Private::WalletState::Unavailable;
#endif
}

void ImmichSession::slotWalletOpened(bool success)
{
#ifdef HAVE_KF6WALLET
    if (!success || !d->wallet)
    {
        d->wallet.reset();
        d->walletState = Private::WalletState::Unavailable;
        return;
    }

    d->walletState = Private::WalletState::Open;

    KConfigGroup group = KSharedConfig::openConfig()->group(QStringLiteral("Immich Settings"));
    QString      walletApiKey;

    if (readWalletApiKey(d->wallet.get(), walletApiKey))
    {
        if ((d->apiKey != walletApiKey) && (d->apiKey != d->apiKeyAtLoad))
        {
            // The key changed after load(): it is newer than the wallet's copy.

            writeWalletApiKey(d->wallet.get(), d->apiKey);
        }
        else if (walletApiKey != d->apiKey)
        {
            // The wallet wins when it has the key. Any plaintext copy
            // is dropped so the secret does not live in both places.

            d->apiKey = walletApiKey;
            Q_EMIT apiKeyChanged();
        }

        if (group.hasKey(QStringLiteral("ApiKey")))
        {
            group.deleteEntry("ApiKey");
            group.sync();
        }
    }
    else if (!d->apiKey.isEmpty() && writeWalletApiKey(d->wallet.get(), d->apiKey))
    {
        // A config-only key migrates into the wallet now that the
        // wallet is available, as in the old synchronous flow.

        group.deleteEntry("ApiKey");
        group.sync();
    }
#else
    Q_UNUSED(success)
    d->walletState = Private::WalletState::Unavailable;
#endif
}

void ImmichSession::save()
{
    KConfigGroup group = KSharedConfig::openConfig()->group(QStringLiteral("Immich Settings"));
    group.writeEntry("ServerUrl", d->url);
    group.writeEntry("StoreApiKeyInConfig", d->storeApiKeyInConfig);

    // Where the key lands: the configuration in config-storage
    // mode, the wallet when it is already open, and the
    // configuration again while the wallet is still opening or
    // cannot be used. That copy is provisional, not a second
    // home: slotWalletOpened() migrates it into the wallet and
    // deletes it there once the wallet answers.

    bool inWallet = false;

#ifdef HAVE_KF6WALLET
    inWallet = !d->storeApiKeyInConfig
               && (d->walletState == Private::WalletState::Open)
               && writeWalletApiKey(d->wallet.get(), d->apiKey);
#endif

    if (inWallet || d->apiKey.isEmpty())
    {
        group.deleteEntry("ApiKey");
    }
    else
    {
        group.writeEntry("ApiKey", d->apiKey);
    }

    group.writeEntry("DownloadDir", d->downloadDir);
    group.writeEntry("ReplaceMode", d->replaceMode);
    group.writeEntry("ExportTargetMode", d->exportTargetMode);
    group.sync();
}

void ImmichSession::load()
{
    KConfigGroup group = KSharedConfig::openConfig()->group(QStringLiteral("Immich Settings"));
    setUrl(group.readEntry("ServerUrl", QString()));

    d->storeApiKeyInConfig = group.readEntry("StoreApiKeyInConfig", false);

    // The configuration copy, when there is one, is the
    // provisional key: load() never waits for the wallet. With
    // wallet storage the wallet opens asynchronously and
    // slotWalletOpened() settles the key when it answers; with
    // config storage the wallet is not touched at all.

    d->apiKey       = group.readEntry("ApiKey", QString());
    d->apiKeyAtLoad = d->apiKey;

    if (!d->storeApiKeyInConfig)
    {
        openWalletAsync();
    }

    d->downloadDir = group.readEntry("DownloadDir", QString());
    setReplaceMode(group.readEntry("ReplaceMode", QStringLiteral("stack")));
    setExportTargetMode(group.readEntry("ExportTargetMode", QStringLiteral("library")));
}

} // namespace DigikamGenericImmichPlugin
