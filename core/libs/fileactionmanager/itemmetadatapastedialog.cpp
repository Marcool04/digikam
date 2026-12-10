/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-27
 * Description : Dialog to selectively paste image metadata tags
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "itemmetadatapastedialog.h"

// Qt includes

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QIcon>

// KDE includes

#include <klocalizedstring.h>

// Local includes

#include "metadataselector.h"
#include "digikam_globals.h"

namespace Digikam
{

class Q_DECL_HIDDEN ItemMetadataPasteDialog::Private
{
public:

    Private() = default;

public:

    QLabel*               descLabel    = nullptr;
    MetadataSelectorView* selectorView = nullptr;
    QDialogButtonBox*     buttonBox    = nullptr;
};

ItemMetadataPasteDialog::ItemMetadataPasteDialog(QWidget* const parent)
    : QDialog(parent),
      d      (new Private)
{
    setWindowTitle(i18nc("@title:window", "Paste Metadata"));
    setWindowIcon(QIcon::fromTheme(QLatin1String("document-properties")));
    setAttribute(Qt::WA_DeleteOnClose, false);

    QVBoxLayout* const mainLayout = new QVBoxLayout(this);

    // Header with icon and descriptive text

    QHBoxLayout* const headerLayout = new QHBoxLayout();
    QLabel* const iconLabel         = new QLabel(this);
    iconLabel->setPixmap(QIcon::fromTheme(QLatin1String("document-properties")).pixmap(32, 32));

    d->descLabel                    = new QLabel(i18nc("@label",
                                                       "Select the metadata tags to apply to the target images:"),
                                                 this);
    d->descLabel->setWordWrap(true);

    headerLayout->addWidget(iconLabel);
    headerLayout->addWidget(d->descLabel, 1);
    mainLayout->addLayout(headerLayout);

    // Metadata selector view reusing existing digiKam config component

    d->selectorView = new MetadataSelectorView(this, MetadataSelectorView::Exiv2Backend);
    d->selectorView->setControlElements(MetadataSelectorView::SelectAllBtn |
                                        MetadataSelectorView::ClearBtn     |
                                        MetadataSelectorView::SearchBar);
    mainLayout->addWidget(d->selectorView, 1);

    // Dialog buttons

    d->buttonBox = new QDialogButtonBox(QDialogButtonBox::Help | QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mainLayout->addWidget(d->buttonBox);

    connect(d->buttonBox, &QDialogButtonBox::accepted,
            this, &QDialog::accept);

    connect(d->buttonBox, &QDialogButtonBox::rejected,
            this, &QDialog::reject);

    connect(d->buttonBox->button(QDialogButtonBox::Help), &QPushButton::clicked,
            this, &ItemMetadataPasteDialog::slotHelp);

    resize(640, 480);
}

ItemMetadataPasteDialog::~ItemMetadataPasteDialog()
{
    delete d;
}

void ItemMetadataPasteDialog::setAvailableTags(const DMetadata::TagsMap& tagsMap)
{
    if (d->selectorView)
    {
        d->selectorView->setTagsMap(tagsMap);
        d->selectorView->selectAll();
    }
}

QStringList ItemMetadataPasteDialog::selectedTags() const
{
    if (d->selectorView)
    {
        return d->selectorView->checkedTagsList();
    }

    return QStringList();
}

void ItemMetadataPasteDialog::slotHelp()
{
    openOnlineDocumentation(QLatin1String("main_window"),
                            QLatin1String("image_view"));
}

} // namespace Digikam
