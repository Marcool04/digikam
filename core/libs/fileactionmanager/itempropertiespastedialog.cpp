/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-23
 * Description : Dialog to select which properties to paste
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot
 * com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "itempropertiespastedialog.h"

// Qt includes

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

// KDE includes

#include <klocalizedstring.h>

// Local includes

#include "digikam_globals.h"
#include "itempropertiesclipboard.h"

namespace Digikam
{

class Q_DECL_HIDDEN ItemPropertiesPasteDialog::Private
{
public:

    Private() = default;

public:

    QTreeWidget* treeWidget         = nullptr;
    QTreeWidgetItem* ratingItem     = nullptr;
    QTreeWidgetItem* labelsItem     = nullptr;
    QTreeWidgetItem* dateTimeItem   = nullptr;
    QTreeWidgetItem* tagsItem       = nullptr;
    QTreeWidgetItem* titlesItem     = nullptr;
    QTreeWidgetItem* templateItem   = nullptr;

    QDialogButtonBox* buttonBox     = nullptr;
    QPushButton* selectAllBtn       = nullptr;
    QPushButton* selectNoneBtn      = nullptr;
    QPushButton* invertSelectionBtn = nullptr;
    QLabel* descLabel               = nullptr;
};

ItemPropertiesPasteDialog::ItemPropertiesPasteDialog(QWidget* const parent)
    : QDialog(parent),
      d      (new Private)
{
    setWindowTitle(i18nc("@title:window", "Paste Properties"));
    setWindowIcon(QIcon::fromTheme(QLatin1String("edit-paste")));
    setAttribute(Qt::WA_DeleteOnClose, false);

    QVBoxLayout *const mainLayout   = new QVBoxLayout(this);

    // Header with icon and descriptive text

    QHBoxLayout *const headerLayout = new QHBoxLayout();
    QLabel *const iconLabel         = new QLabel(this);

    iconLabel->setPixmap(QIcon::fromTheme(QLatin1String("edit-paste")).pixmap(32, 32));
    d->descLabel = new QLabel(i18nc("@label", "Select the properties to apply to the target images:"), this);
    d->descLabel->setWordWrap(true);

    headerLayout->addWidget(iconLabel);
    headerLayout->addWidget(d->descLabel, 1);
    mainLayout->addLayout(headerLayout);

    // Flat checkable QTreeWidget for properties

    d->treeWidget = new QTreeWidget(this);
    d->treeWidget->setColumnCount(3);
    d->treeWidget->setHeaderLabels(QStringList()
                                    << i18nc("@title:column", "Property")
                                    << i18nc("@title:column", "Amount")
                                    << i18nc("@title:column", "Values"));
    d->treeWidget->setRootIsDecorated(false);
    d->treeWidget->setAlternatingRowColors(true);
    d->treeWidget->setAllColumnsShowFocus(true);
    d->treeWidget->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    d->treeWidget->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    d->treeWidget->header()->setSectionResizeMode(2, QHeaderView::Stretch);
    d->treeWidget->setMinimumWidth(620);
    d->treeWidget->setMinimumHeight(240);

    const ItemPropertiesClipboard* const clipboard = ItemPropertiesClipboard::instance();

    // 1. Rating

    d->ratingItem = new QTreeWidgetItem(d->treeWidget);
    d->ratingItem->setText(0, i18nc("@item:property", "Rating"));

    if (clipboard->rating() >= 0)
    {
        d->ratingItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        d->ratingItem->setText(1, QString::number(1));
        d->ratingItem->setText(2, i18ncp("@info:rating", "%1 star", "%1 stars", clipboard->rating()));
        d->ratingItem->setCheckState(0, Qt::Checked);
    }
    else
    {
        d->ratingItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        d->ratingItem->setText(1, QString::fromUtf8("0"));
        d->ratingItem->setText(2, i18nc("@info:rating", "Clear rating (unrated)"));
        d->ratingItem->setCheckState(0, Qt::Unchecked);
    }

    // 2. Color and Pick Labels

    d->labelsItem        = new QTreeWidgetItem(d->treeWidget);
    d->labelsItem->setText(0, i18nc("@item:property", "Color and Pick Labels"));
    const int colorLbl   = clipboard->colorLabel();
    const int pickLbl    = clipboard->pickLabel();
    const int activeLbls = (colorLbl > 0 ? 1 : 0) + (pickLbl > 0 ? 1 : 0);

    if (activeLbls > 0)
    {
        d->labelsItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        d->labelsItem->setText(1, QString::number(activeLbls));
        QStringList lblParts;

        if (colorLbl > 0)
        {
            lblParts << i18nc("@info:label", "Color: %1", colorLbl);
        }

        if (pickLbl > 0)
        {
            lblParts << i18nc("@info:label", "Pick: %1", pickLbl);
        }

        d->labelsItem->setText(2, lblParts.join(QLatin1String(", ")));
        d->labelsItem->setCheckState(0, Qt::Checked);
    }
    else
    {
        d->labelsItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        d->labelsItem->setText(1, QString::fromUtf8("0"));
        d->labelsItem->setText(2, i18nc("@info:labels", "Clear labels (none set)"));
        d->labelsItem->setCheckState(0, Qt::Unchecked);
    }

    // 3. Date and Time

    d->dateTimeItem = new QTreeWidgetItem(d->treeWidget);
    d->dateTimeItem->setText(0, i18nc("@item:property", "Date and Time"));

    if (clipboard->dateTime().isValid())
    {
        d->dateTimeItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        d->dateTimeItem->setText(1, QString::number(1));
        const QString dtStr = QLocale().toString(clipboard->dateTime(), QLocale::ShortFormat);
        d->dateTimeItem->setText(2, dtStr);
        d->dateTimeItem->setCheckState(0, Qt::Unchecked);
        const QString tip = i18nc("@info:tooltip",
                                  "Caution: Pasting Date and Time will overwrite the original "
                                  "capture timestamps of all target images.");
        d->dateTimeItem->setToolTip(0, tip);
        d->dateTimeItem->setToolTip(2, tip);
    }
    else
    {
        d->dateTimeItem->setFlags(Qt::NoItemFlags);
        d->dateTimeItem->setText(1, QString::fromUtf8("0"));
        d->dateTimeItem->setText(2, i18nc("@info:datetime", "None"));
        d->dateTimeItem->setCheckState(0, Qt::Unchecked);
    }

    // 4. Tags

    d->tagsItem                = new QTreeWidgetItem(d->treeWidget);
    d->tagsItem->setText(0, i18nc("@item:property", "Tags"));
    const QStringList tagPaths = clipboard->tagPaths();

    if (!tagPaths.isEmpty())
    {
        d->tagsItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        d->tagsItem->setText(1, QString::number(tagPaths.count()));
        const QString fullTags = tagPaths.join(QLatin1String(", "));
        d->tagsItem->setText(2, fullTags);
        d->tagsItem->setToolTip(2, fullTags);
        d->tagsItem->setCheckState(0, Qt::Checked);
    }
    else
    {
        d->tagsItem->setFlags(Qt::NoItemFlags);
        d->tagsItem->setText(1, QString::fromUtf8("0"));
        d->tagsItem->setText(2, i18nc("@info:tags", "None"));
        d->tagsItem->setCheckState(0, Qt::Unchecked);
    }

    // 5. Titles and Captions

    d->titlesItem           = new QTreeWidgetItem(d->treeWidget);
    d->titlesItem->setText(0, i18nc("@item:property", "Titles and Comments"));
    const int titleCount    = clipboard->titles().count();
    const int commCount     = clipboard->captions().count();
    const int totalComments = titleCount + commCount;

    if (totalComments > 0)
    {
        d->titlesItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        d->titlesItem->setText(1, QString::number(totalComments));
        QStringList parts;

        auto tt = clipboard->titles();

        for (auto it = tt.constBegin() ; it != tt.constEnd() ; ++it)
        {
            parts << i18nc("@info", "Title: %1", it.value().caption);
        }

        auto cp = clipboard->captions();

        for (auto it = cp.constBegin() ; it != cp.constEnd() ; ++it)
        {
            parts << i18nc("@info", "Comment: %1", it.value().caption);
        }

        const QString fullComments = parts.join(QLatin1String(" | "));
        d->titlesItem->setText(2, fullComments);
        d->titlesItem->setToolTip(2, fullComments);
        d->titlesItem->setCheckState(0, Qt::Checked);
    }
    else
    {
        d->titlesItem->setFlags(Qt::NoItemFlags);
        d->titlesItem->setText(1, QString::fromUtf8("0"));
        d->titlesItem->setText(2, i18nc("@info:comments", "None"));
        d->titlesItem->setCheckState(0, Qt::Unchecked);
    }

    // 6. Metadata Template

    d->templateItem = new QTreeWidgetItem(d->treeWidget);
    d->templateItem->setText(0, i18nc("@item:property", "Metadata Template"));

    if (!clipboard->metadataTemplate().isEmpty())
    {
        d->templateItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        d->templateItem->setText(1, QString::number(1));
        d->templateItem->setText(2, clipboard->metadataTemplate().templateTitle());
        d->templateItem->setCheckState(0, Qt::Checked);
    }
    else
    {
        d->templateItem->setFlags(Qt::NoItemFlags);
        d->templateItem->setText(1, QString::fromUtf8("0"));
        d->templateItem->setText(2, i18nc("@info:template", "None"));
        d->templateItem->setCheckState(0, Qt::Unchecked);
    }

    mainLayout->addWidget(d->treeWidget);

    // Select All / Select None / Invert Selection buttons

    QHBoxLayout* const selectLayout = new QHBoxLayout();
    d->selectAllBtn                 = new QPushButton(i18nc("@action:button", "Select All"), this);
    d->selectAllBtn->setToolTip(i18nc("@info:tooltip", "Select all properties (including Date and Time, "
                                      "which will overwrite target timestamps)."));
    d->selectNoneBtn                = new QPushButton(i18nc("@action:button", "Select None"), this);
    d->invertSelectionBtn           = new QPushButton(i18nc("@action:button", "Invert Selection"), this);
    selectLayout->addWidget(d->selectAllBtn);
    selectLayout->addWidget(d->selectNoneBtn);
    selectLayout->addWidget(d->invertSelectionBtn);
    selectLayout->addStretch(1);
    mainLayout->addLayout(selectLayout);

    // Dialog Button Box (Help, OK, Cancel)

    d->buttonBox = new QDialogButtonBox(QDialogButtonBox::Help | QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mainLayout->addWidget(d->buttonBox);

    // Connect signals

    connect(d->treeWidget, &QTreeWidget::itemChanged, this,
            &ItemPropertiesPasteDialog::slotSelectionChanged);

    connect(d->selectAllBtn, &QPushButton::clicked, this,
            &ItemPropertiesPasteDialog::slotSelectAll);

    connect(d->selectNoneBtn, &QPushButton::clicked, this,
            &ItemPropertiesPasteDialog::slotSelectNone);

    connect(d->invertSelectionBtn, &QPushButton::clicked, this,
            &ItemPropertiesPasteDialog::slotInvertSelection);

    connect(d->buttonBox, &QDialogButtonBox::accepted,
            this, &QDialog::accept);

    connect(d->buttonBox, &QDialogButtonBox::rejected,
            this, &QDialog::reject);

    connect(d->buttonBox->button(QDialogButtonBox::Help), &QPushButton::clicked,
            this, &ItemPropertiesPasteDialog::slotHelp);

    slotSelectionChanged();
}

ItemPropertiesPasteDialog::~ItemPropertiesPasteDialog()
{
    delete d;
}

ItemPropertiesPasteDialog::PasteOptions ItemPropertiesPasteDialog::options() const
{
    PasteOptions opts;

    opts.pasteRating            = d->ratingItem   && (d->ratingItem->checkState(0) == Qt::Checked);
    opts.pasteLabels            = d->labelsItem   && (d->labelsItem->checkState(0) == Qt::Checked);
    opts.pasteDateTime          = d->dateTimeItem && (d->dateTimeItem->checkState(0) == Qt::Checked);
    opts.pasteTags              = d->tagsItem     && (d->tagsItem->checkState(0) == Qt::Checked);
    opts.pasteTitlesAndComments = d->titlesItem   && (d->titlesItem->checkState(0) == Qt::Checked);
    opts.pasteTemplate          = d->templateItem && (d->templateItem->checkState(0) == Qt::Checked);

    return opts;
}

void ItemPropertiesPasteDialog::setTargetInfo(int targetCount, const QString& destinationName)
{
    if      (!destinationName.isEmpty())
    {
        setWindowTitle(i18ncp("@title:window",
                              "Assign Properties to Album (%1 Item)",
                              "Assign Properties to Album (%1 Items)",
                              targetCount));

        if (d->descLabel)
        {
            d->descLabel->setText(i18ncp("@label",
                                         "Select the properties to assign to the item in album \"%2\":",
                                         "Select the properties to assign to all %1 items in album \"%2\":",
                                         targetCount,
                                         destinationName));
        }
    }
    else if (targetCount > 1)
    {
        setWindowTitle(i18ncp("@title:window",
                              "Paste Properties (%1 Item)",
                              "Paste Properties (%1 Items)",
                              targetCount));

        if (d->descLabel)
        {
            d->descLabel->setText(i18ncp("@label",
                                         "Select the properties to apply to the target image:",
                                         "Select the properties to apply to all %1 target images:",
                                         targetCount));
        }
    }
}

void ItemPropertiesPasteDialog::slotSelectionChanged()
{
    QPushButton* const okBtn = d->buttonBox->button(QDialogButtonBox::Ok);

    if (okBtn)
    {
        okBtn->setEnabled(options().hasAny());
    }
}

void ItemPropertiesPasteDialog::slotSelectAll()
{
    const QSignalBlocker blocker(d->treeWidget);

    for (int i = 0 ; i < d->treeWidget->topLevelItemCount() ; ++i)
    {
        QTreeWidgetItem* const item = d->treeWidget->topLevelItem(i);

        if (item && (item->flags() & Qt::ItemIsUserCheckable))
        {
            item->setCheckState(0, Qt::Checked);
        }
    }

    slotSelectionChanged();
}

void ItemPropertiesPasteDialog::slotSelectNone()
{
    const QSignalBlocker blocker(d->treeWidget);

    for (int i = 0 ; i < d->treeWidget->topLevelItemCount() ; ++i)
    {
        QTreeWidgetItem* const item = d->treeWidget->topLevelItem(i);

        if (item && (item->flags() & Qt::ItemIsUserCheckable))
        {
            item->setCheckState(0, Qt::Unchecked);
        }
    }

    slotSelectionChanged();
}

void ItemPropertiesPasteDialog::slotInvertSelection()
{
    const QSignalBlocker blocker(d->treeWidget);

    for (int i = 0 ; i < d->treeWidget->topLevelItemCount() ; ++i)
    {
        QTreeWidgetItem *const item = d->treeWidget->topLevelItem(i);

        if (item && (item->flags() & Qt::ItemIsUserCheckable))
        {
            const Qt::CheckState current = item->checkState(0);
            item->setCheckState(0, (current == Qt::Checked) ? Qt::Unchecked
                                                            : Qt::Checked);
        }
    }

    slotSelectionChanged();
}

void ItemPropertiesPasteDialog::slotHelp()
{
    openOnlineDocumentation(QLatin1String("main_window"),
                            QLatin1String("image_view"));
}

} // namespace Digikam

#include "moc_itempropertiespastedialog.cpp"
