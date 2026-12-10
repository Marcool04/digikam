/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2015-06-05
 * Description : Manager for creating and starting DB jobs threads
 *
 * SPDX-FileCopyrightText: 2015 by Mohamed_Anwer <m_dot_anwer at gmx dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dbjobsmanager.h"

// Local includes

#include "digikam_debug.h"

namespace Digikam
{

class Q_DECL_HIDDEN DBJobsManagerCreator
{
public:

    DBJobsManager object;
};

Q_GLOBAL_STATIC(DBJobsManagerCreator, creator)

// -----------------------------------------------

DBJobsManager::DBJobsManager()
    : QObject()
{
}

DBJobsManager* DBJobsManager::instance()
{
    return &creator->object;
}

void DBJobsManager::shutDown()
{
    instance()->m_shutDown = true;

    const auto threads = instance()->findChildren<DBJobsThread*>();

    for (DBJobsThread* const thread : threads)
    {
        thread->cancel();
        thread->wait();
    }
}

void DBJobsManager::restart()
{
    instance()->m_shutDown = false;
}

AlbumsDBJobsThread* DBJobsManager::startAlbumsJobThread(const AlbumsDBJobInfo& jInfo)
{
    if (m_shutDown)
    {
        qCWarning(DIGIKAM_DBJOB_LOG) << "DB jobs manager is shut down, not starting an albums job thread";

        return nullptr;
    }

    AlbumsDBJobsThread* const thread = new AlbumsDBJobsThread(this);
    thread->albumsListing(jInfo);

    connect(thread, SIGNAL(finished()),
            thread, SLOT(deleteLater()),
            Qt::QueuedConnection);

    thread->start();

    return thread;
}

DatesDBJobsThread* DBJobsManager::startDatesJobThread(const DatesDBJobInfo& jInfo)
{
    if (m_shutDown)
    {
        qCWarning(DIGIKAM_DBJOB_LOG) << "DB jobs manager is shut down, not starting a dates job thread";

        return nullptr;
    }

    DatesDBJobsThread* const thread = new DatesDBJobsThread(this);
    thread->datesListing(jInfo);

    connect(thread, SIGNAL(finished()),
            thread, SLOT(deleteLater()),
            Qt::QueuedConnection);

    thread->start();

    return thread;
}

TagsDBJobsThread* DBJobsManager::startTagsJobThread(const TagsDBJobInfo& jInfo)
{
    if (m_shutDown)
    {
        qCWarning(DIGIKAM_DBJOB_LOG) << "DB jobs manager is shut down, not starting a tags job thread";

        return nullptr;
    }

    TagsDBJobsThread* const thread = new TagsDBJobsThread(this);
    thread->tagsListing(jInfo);

    connect(thread, SIGNAL(finished()),
            thread, SLOT(deleteLater()),
            Qt::QueuedConnection);

    thread->start();

    return thread;
}

SearchesDBJobsThread* DBJobsManager::startSearchesJobThread(const SearchesDBJobInfo& jInfo)
{
    if (m_shutDown)
    {
        qCWarning(DIGIKAM_DBJOB_LOG) << "DB jobs manager is shut down, not starting a searches job thread";

        return nullptr;
    }

    SearchesDBJobsThread* const thread = new SearchesDBJobsThread(this);
    thread->searchesListing(jInfo);

    connect(thread, SIGNAL(finished()),
            thread, SLOT(deleteLater()),
            Qt::QueuedConnection);

    thread->start();

    return thread;
}

GPSDBJobsThread* DBJobsManager::startGPSJobThread(const GPSDBJobInfo& jInfo)
{
    if (m_shutDown)
    {
        qCWarning(DIGIKAM_DBJOB_LOG) << "DB jobs manager is shut down, not starting a GPS job thread";

        return nullptr;
    }

    GPSDBJobsThread* const thread = new GPSDBJobsThread(this);
    thread->GPSListing(jInfo);

    connect(thread, SIGNAL(finished()),
            thread, SLOT(deleteLater()),
            Qt::QueuedConnection);

    thread->start();

    return thread;
}

} // namespace Digikam

#include "moc_dbjobsmanager.cpp"
