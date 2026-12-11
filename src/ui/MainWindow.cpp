#include "MainWindow.h"

#include <QTreeWidget>
#include <QTableWidget>
#include <QTextBrowser>
#include <QSplitter>
#include <QHeaderView>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QTableWidgetItem>
#include <QAbstractItemView>
#include <QCoreApplication>
#include <QDir>
#include <QDesktopServices>
#include <QUrl>
#include <QFileInfo>
#include <QLineEdit>
#include <QPushButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include <QDebug>
#include <QCryptographicHash>
#include <QApplication>
#include <QPalette>
#include <QColor>
#include <QStandardPaths>
#include <QProgressDialog>


#include <set>



MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    {
        setWindowTitle("inhear");
    resize(1350, 850);
    setMinimumSize(1050, 650);

    QPalette palette;

    palette.setColor(QPalette::Window, QColor("#F5F6F8"));
    palette.setColor(QPalette::WindowText, QColor("#202631"));

    palette.setColor(QPalette::Base, QColor("#FFFFFF"));
    palette.setColor(QPalette::AlternateBase, QColor("#F5F6F8"));

    palette.setColor(QPalette::Text, QColor("#202631"));

    palette.setColor(QPalette::Button, QColor("#FFFFFF"));
    palette.setColor(QPalette::ButtonText, QColor("#202631"));

    palette.setColor(QPalette::Highlight, QColor("#E8EEF8"));
    palette.setColor(QPalette::HighlightedText, QColor("#202631"));

    qApp->setPalette(palette);

    setStyleSheet(R"(
        QMainWindow {
        background-color: #F5F6F8;
        color: #202631;
        font-size: 10pt;
    }

    QScrollBar:vertical {
        background-color: #E5E7EB;
        width: 14px;
        margin: 0px;
        border: none;
    }

    QScrollBar::handle:vertical {
        background-color: #8492A6;
        min-height: 40px;
        border-radius: 6px;
        margin: 2px;
    }

    QScrollBar::handle:vertical:hover {
        background-color: #64748B;
    }

    QScrollBar::add-line:vertical,
    QScrollBar::sub-line:vertical {
        height: 0px;
        border: none;
    }

    QScrollBar::add-page:vertical,
    QScrollBar::sub-page:vertical {
        background-color: #E5E7EB;
    }

    QTextBrowser QScrollBar::handle:vertical {
        background: #B8C1CE;
        min-height: 30px;
        border-radius: 6px;
    }

    QTextBrowser QScrollBar::handle:vertical:hover {
        background: #8D99AA;
    }

    QTextBrowser QScrollBar::add-line:vertical,
    QTextBrowser QScrollBar::sub-line:vertical {
        height: 0px;
    }

    QTextBrowser QScrollBar::add-page:vertical,
    QTextBrowser QScrollBar::sub-page:vertical {
        background: transparent;
    }

        QWidget {
            color: #202631;
        }

        QMenu {
        background-color: #FFFFFF;
        color: #202631;
        border: 1px solid #E5E7EB;
        padding: 5px;
    }

    QMenu::item {
        background-color: transparent;
        color: #202631;
        padding: 8px 24px;
        border-radius: 4px;
    }

    QMenu::item:selected {
        background-color: #E8EEF8;
        color: #202631;
    }

    QMessageBox {
        background-color: #FFFFFF;
        color: #202631;
    }

    QMessageBox QLabel {
        color: #202631;
    }

    QMessageBox QPushButton {
        background-color: #315B91;
        color: #FFFFFF;
        padding: 7px 16px;
        min-width: 70px;
    }

        QLabel {
            color: #202631;
        }

        QTreeWidget,
        QTableWidget,
        QTextBrowser,
        QLineEdit {
            color: #202631;
        }

        QMenuBar {
            background-color: #FFFFFF;
            border-bottom: 1px solid #E5E7EB;
            padding: 5px;
        }

        QMenuBar::item {
            padding: 6px 10px;
            background: transparent;
        }

        QMenuBar::item:selected {
            background-color: #F0F2F5;
            border-radius: 4px;
        }

        QTreeWidget,
        QTableWidget,
        QTextBrowser {
            background-color: #FFFFFF;
            border: 1px solid #E5E7EB;
            border-radius: 6px;
            outline: none;
        }

        QTreeWidget {
            padding: 8px;
        }

        QTreeWidget::item {
            padding: 7px 5px;
            border-radius: 4px;
        }

        QTreeWidget::item:hover {
            background-color: #F3F5F8;
        }

        QTreeWidget::item:selected {
            background-color: #E8EEF8;
            color: #315B91;
        }

        QTableWidget {
            gridline-color: #F0F1F3;
            selection-background-color: #E8EEF8;
            selection-color: #202631;
        }

        QTableWidget::item {
            padding: 8px;
            border: none;
        }

        QHeaderView::section {
            background-color: #FAFBFC;
            color: #687386;
            padding: 10px 8px;
            border: none;
            border-bottom: 1px solid #E5E7EB;
            font-weight: 600;
        }

        QLineEdit {
            background-color: #FFFFFF;
            border: 1px solid #DDE1E7;
            border-radius: 6px;
            padding: 9px 12px;
            color: #202631;
            selection-background-color: #DCE7F7;
        }

        QLineEdit:focus {
            border: 1px solid #668BB9;
        }

        QPushButton {
            background-color: #315B91;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 9px 18px;
            font-weight: 600;
        }

        QPushButton:hover {
            background-color: #274C7D;
        }

        QPushButton:pressed {
            background-color: #1F3F69;
        }

        QStatusBar {
            background-color: #FFFFFF;
            color: #687386;
            border-top: 1px solid #E5E7EB;
        }

        QSplitter::handle {
            background-color: #E5E7EB;
        }

        QSplitter::handle:horizontal {
            width: 1px;
        }

        QSplitter::handle:vertical {
            height: 1px;
        }
    )");

    // File menu
    QMenu* fileMenu = menuBar()->addMenu("&File");

    QAction* importAction = fileMenu->addAction("&Import PST...");
    connect(importAction, &QAction::triggered,
            this, [this]() { importPst(); });

    // Main layout
    auto* mainSplitter = new QSplitter(Qt::Horizontal, this);

    folderTree_ = new QTreeWidget(mainSplitter);
    folderTree_->setHeaderLabel("Mail Folders");
    folderTree_->setMinimumWidth(180);

    connect(folderTree_, &QTreeWidget::itemExpanded,
        this, [this](QTreeWidgetItem* expandedItem)
    {
        // Only apply this to top-level archive items.
        if (expandedItem->parent())
            return;

        for (int i = 0; i < folderTree_->topLevelItemCount(); ++i)
        {
            auto* item = folderTree_->topLevelItem(i);

            if (item != expandedItem)
                item->setExpanded(false);
        }
    });

    auto* rightSplitter = new QSplitter(Qt::Vertical, mainSplitter);

    // Search bar + email table container
    auto* emailListWidget = new QWidget(rightSplitter);
    auto* emailListLayout = new QVBoxLayout(emailListWidget);

    emailListLayout->setContentsMargins(0, 0, 0, 0);

    // Search bar
    auto* searchLayout = new QHBoxLayout();

    searchInput_ = new QLineEdit(emailListWidget);
    searchInput_->setPlaceholderText("Search all imported PSTs...");

    searchButton_ = new QPushButton("Search", emailListWidget);

    searchLayout->addWidget(searchInput_);
    searchLayout->addWidget(searchButton_);

    emailListLayout->addLayout(searchLayout);

    // Email table
    emailTable_ = new QTableWidget(0, 5, emailListWidget);

    emailTable_->setHorizontalHeaderLabels({
        "Archive", "Sender", "Subject", "Date", "Attachments"
    });

    emailTable_->horizontalHeader()->setStretchLastSection(true);

    emailTable_->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    emailTable_->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    emailListLayout->addWidget(emailTable_);

    // Email pagination controls
    auto* paginationLayout = new QHBoxLayout();

    previousPageButton_ = new QPushButton("Previous", emailListWidget);
    pageLabel_ = new QLabel("Page 1", emailListWidget);
    nextPageButton_ = new QPushButton("Next", emailListWidget);

    paginationLayout->addStretch();
    paginationLayout->addWidget(previousPageButton_);
    paginationLayout->addWidget(pageLabel_);
    paginationLayout->addWidget(nextPageButton_);

    emailListLayout->addLayout(paginationLayout);

    emailPreview_ = new QTextBrowser(rightSplitter);
    emailPreview_->setPlaceholderText(
        "Select an email to read it here."
    );

    emailPreview_->setOpenLinks(false);
    emailPreview_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    connect(emailPreview_, &QTextBrowser::anchorClicked,
            this, [](const QUrl& url)
    {
        QDesktopServices::openUrl(url);
    });

    rightSplitter->addWidget(emailListWidget);
    rightSplitter->addWidget(emailPreview_);

    rightSplitter->setStretchFactor(0, 2);
    rightSplitter->setStretchFactor(1, 3);

    mainSplitter->addWidget(folderTree_);
    mainSplitter->addWidget(rightSplitter);

    mainSplitter->setStretchFactor(0, 1);
    mainSplitter->setStretchFactor(1, 4);

    setCentralWidget(mainSplitter);

    // Folder selection filters the email list.
    connect(folderTree_, &QTreeWidget::itemClicked,
        this, [this](QTreeWidgetItem* item, int)
    {
        if (!item->parent())
        {
            loadArchive(item->data(0, Qt::UserRole).toLongLong());
        }
        else
        {
            currentArchiveId_ =
                item->parent()->data(0, Qt::UserRole).toLongLong();

            populateEmails(item->data(0, Qt::UserRole).toString());
        }
    });

    // Right-click an archive to remove it.
    folderTree_->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(folderTree_, &QTreeWidget::customContextMenuRequested,
            this, [this](const QPoint& position)
    {
        QTreeWidgetItem* item = folderTree_->itemAt(position);

        // Only show the menu for archive items, not folders.
        if (!item || item->parent())
            return;

        const qint64 archiveId =
            item->data(0, Qt::UserRole).toLongLong();

        const QString archiveName = item->text(0);

        QMenu contextMenu(this);

        QAction* removeAction =
            contextMenu.addAction("Remove Archive");

        QAction* selectedAction =
            contextMenu.exec(folderTree_->viewport()->mapToGlobal(position));

        if (selectedAction != removeAction)
            return;

        const auto confirmation = QMessageBox::question(
            this,
            "Remove Archive",
            QString(
                "Are you sure you want to remove '%1' from inhear?\n\n"
                "Its emails and extracted attachments will be removed "
                "where safe to do so.\n\n"
                "The original PST file will NOT be deleted."
            ).arg(archiveName),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );

        if (confirmation != QMessageBox::Yes)
            return;

        if (!database_.deleteArchive(archiveId))
        {
            QMessageBox::critical(
                this,
                "Deletion Error",
                database_.lastError()
            );
            return;
        }

        // Refresh the archive list.
        if (!database_.loadArchives(archives_))
        {
            QMessageBox::critical(
                this,
                "Database Error",
                database_.lastError()
            );
            return;
        }

        currentArchiveId_ = -1;
        showingSearchResults_ = false;
        searchPage_.clear();
        emails_.clear();

        emailTable_->setRowCount(0);
        emailPreview_->clear();

        populateFolders();

        // Automatically select the next available archive.
        if (folderTree_->topLevelItemCount() > 0)
        {
            auto* firstArchive = folderTree_->topLevelItem(0);

            loadArchive(
                firstArchive->data(0, Qt::UserRole).toLongLong()
            );
        }

        statusBar()->showMessage(
            QString("Removed archive: %1").arg(archiveName)
        );
    });

    // Selecting an email displays its body.
    connect(emailTable_, &QTableWidget::itemSelectionChanged,
            this, [this]() {
        showSelectedEmail();
    });

    // Navigate between email pages.
    connect(previousPageButton_, &QPushButton::clicked,
            this, [this]()
    {
        if (currentPage_ > 0)
        {
            --currentPage_;
            if (showingSearchResults_)
        loadSearchResultsPage();
    else
        loadFolderPage();
        }
    });

    connect(nextPageButton_, &QPushButton::clicked,
            this, [this]()
    {
        if (hasMoreEmails_)
        {
            ++currentPage_;
            if (showingSearchResults_)
        loadSearchResultsPage();
    else
        loadFolderPage();
        }
    });

    // Trigger global search when button is clicked.
    connect(searchButton_, &QPushButton::clicked,
            this, [this]() {
        performSearch();
    });

    // Also allow pressing Enter in the search box.
    connect(searchInput_, &QLineEdit::returnPressed,
            this, [this]() {
        performSearch();
    });

    statusBar()->showMessage("Ready - No PST imported");

    const QString dataDirectory =
        QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation
        );

    QDir().mkpath(dataDirectory);

    const QString dbPath = dataDirectory + "/inhear.db";

    if (!database_.open(dbPath))
    {
        QMessageBox::critical(this, "Database Error",
                            database_.lastError());
    }
    else if (!database_.loadArchives(archives_))
    {
        QMessageBox::critical(this, "Database Error",
                            database_.lastError());
    }
    else
    {
        populateFolders();
    }
}

void MainWindow::importPst()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "Open Outlook PST",
        QString(),
        "Outlook Personal Storage (*.pst)"
    );

    if (filePath.isEmpty())
        return;
    QProgressDialog progress(
        "Importing PST file...\nPlease wait, this may take a while.",
        QString(),
        0,
        0,
        this
    );

    progress.setWindowTitle("Importing");
    progress.setWindowModality(Qt::WindowModal);
    progress.setCancelButton(nullptr);
    progress.setMinimumDuration(0);
    progress.setAutoClose(false);
    progress.setAutoReset(false);

    progress.show();
    QApplication::processEvents();

    PstReader reader;

    const QString nativeFilePath =
        QDir::toNativeSeparators(filePath);

    const std::filesystem::path pstPath(
        nativeFilePath.toStdWString()
    );

    const QFileInfo fileInfo(filePath);

    const QString archiveName = fileInfo.completeBaseName();
    const QString sourcePath = fileInfo.absoluteFilePath();

    // Generate a stable, unique folder name from the PST's absolute path.
    const QByteArray pathHash =
        QCryptographicHash::hash(
            sourcePath.toUtf8(),
            QCryptographicHash::Sha256
        ).toHex().left(16);

    const QString dataDirectory =
        QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation
        );

    const QString attachmentDirectory =
        dataDirectory
        + "/attachments/archive_"
    + QString::fromLatin1(pathHash);

    reader.setAttachmentDirectory(
        std::filesystem::path(
            QDir::toNativeSeparators(attachmentDirectory).toStdWString()
        )
    );

    if (!reader.open(pstPath))
    {
        progress.close();
        QMessageBox::critical(
            this, "Import failed",
            "Could not open the selected PST file."
        );
        return;
    }

    std::vector<Email> importedEmails;
    ImportStats importStats;

    progress.setLabelText("Counting emails in PST...");
    QApplication::processEvents();

    if (!reader.getAllEmails(
            importedEmails,
            [&progress](std::size_t completed, std::size_t total)
            {
                progress.setMaximum(static_cast<int>(total));
                progress.setValue(static_cast<int>(completed));

                progress.setLabelText(
                    QString("Importing emails: %1 / %2")
                        .arg(static_cast<qulonglong>(completed))
                        .arg(static_cast<qulonglong>(total))
                );

                // Keep the UI responsive while importing.
                if (completed % 25 == 0 || completed == total)
                {
                    QApplication::processEvents();
                }
            },
            &importStats
        ))
    {
        reader.close();
        progress.close();

        QMessageBox::critical(
            this,
            "Import failed",
            "Could not extract emails from this PST."
        );

        return;
    }

    reader.close();

    if (!database_.saveArchive(
            archiveName, sourcePath, importedEmails))
    {
        progress.close();
        QMessageBox::critical(
            this, "Database Error", database_.lastError()
        );
        return;
    }

    if (!database_.loadArchives(archives_))
    {
        progress.close();
        QMessageBox::critical(
            this, "Database Error", database_.lastError()
        );
        return;
    }

    populateFolders();

    // Select the archive we just imported.
    for (int i = 0; i < folderTree_->topLevelItemCount(); ++i)
    {
        auto* item = folderTree_->topLevelItem(i);

        if (item->text(0) == archiveName)
        {
            loadArchive(
                item->data(0, Qt::UserRole).toLongLong()
            );
            break;
        }
    }

    statusBar()->showMessage(
        QString("Imported %1 emails").arg(importedEmails.size())
    );

        progress.close();

        const std::size_t importedCount = importedEmails.size();

        const QString summary =
            QString(
                "PST import completed!\n\n"
                "Total emails found: %1\n"
                "Successfully imported: %2\n"
                "Skipped emails: %3\n"
                "Skipped attachments: %4"
            )
            .arg(static_cast<qulonglong>(importStats.totalEmailsFound))
            .arg(static_cast<qulonglong>(importedCount))
            .arg(static_cast<qulonglong>(importStats.skippedEmails))
            .arg(static_cast<qulonglong>(importStats.skippedAttachments));

        QMessageBox::information(
            this,
            "Import completed",
            summary
        );
}


void MainWindow::populateFolders()
{
    folderTree_->clear();

    for (const auto& archive : archives_)
    {
        // Create the archive as a top-level tree item.
        auto* archiveItem = new QTreeWidgetItem(folderTree_);

        archiveItem->setText(0, archive.name);
        archiveItem->setData(
            0, Qt::UserRole, archive.id
        );

        // Retrieve only folder names, not complete emails.
        QStringList folderPaths;

        if (!database_.loadFolderPaths(archive.id, folderPaths))
        {
            QMessageBox::critical(
                this,
                "Database Error",
                database_.lastError()
            );

            continue;
        }

        // Add folders as children of the archive.
        for (const auto& folderPath : folderPaths)
        {
            auto* folderItem =
                new QTreeWidgetItem(archiveItem);

            folderItem->setText(0, folderPath);
            folderItem->setData(
                0,
                Qt::UserRole,
                folderPath
            );
        }

        archiveItem->setExpanded(false);
    }
}


void MainWindow::populateEmails(const QString& folderPath)
{
    showingSearchResults_ = false;
    currentFolderPath_ = folderPath;
    currentPage_ = 0;

    previousPageButton_->setEnabled(true);
    nextPageButton_->setEnabled(true);

    if (showingSearchResults_)
        loadSearchResultsPage();
    else
        loadFolderPage();
}

void MainWindow::loadFolderPage()
{
    emailPage_.clear();

    emailTable_->setRowCount(0);
    emailPreview_->clear();

    bool hasMore = false;

    const int offset = currentPage_ * pageSize_;

    if (!database_.loadEmailPage(
            currentArchiveId_,
            currentFolderPath_,
            emailPage_,
            pageSize_,
            offset,
            hasMore))
    {
        QMessageBox::critical(
            this,
            "Database Error",
            database_.lastError()
        );
        return;
    }

    hasMoreEmails_ = hasMore;

    QString archiveName;

    for (const auto& archive : archives_)
    {
        if (archive.id == currentArchiveId_)
        {
            archiveName = archive.name;
            break;
        }
    }

    for (const auto& email : emailPage_)
    {
        const int row = emailTable_->rowCount();
        emailTable_->insertRow(row);

        emailTable_->setItem(
            row, 0,
            new QTableWidgetItem(archiveName)
        );

        auto* senderItem = new QTableWidgetItem(email.senderName);

        // Store the database email ID, not a vector index.
        senderItem->setData(
            Qt::UserRole,
            QVariant::fromValue(email.id)
        );

        emailTable_->setItem(row, 1, senderItem);

        emailTable_->setItem(
            row, 2,
            new QTableWidgetItem(email.subject)
        );

        emailTable_->setItem(
            row, 3,
            new QTableWidgetItem("-")
        );

        emailTable_->setItem(
            row, 4,
            new QTableWidgetItem(
                QString::number(email.attachmentCount)
            )
        );
    }

    previousPageButton_->setEnabled(currentPage_ > 0);
    nextPageButton_->setEnabled(hasMoreEmails_);

    pageLabel_->setText(
        QString("Page %1").arg(currentPage_ + 1)
    );

    emailTable_->resizeColumnsToContents();
}

void MainWindow::loadArchive(qint64 archiveId)
{
    currentArchiveId_ = archiveId;
    emails_.clear();
    showingSearchResults_ = false;

    emailTable_->setRowCount(0);
    emailPreview_->clear();

    for (int i = 0; i < folderTree_->topLevelItemCount(); ++i)
    {
        auto* archiveItem = folderTree_->topLevelItem(i);

        if (archiveItem->data(0, Qt::UserRole).toLongLong()
            != archiveId)
        {
            continue;
        }

        if (archiveItem->childCount() > 0)
        {
            auto* firstFolder = archiveItem->child(0);

            folderTree_->setCurrentItem(firstFolder);

            populateEmails(
                firstFolder->data(0, Qt::UserRole).toString()
            );
        }
        else
        {
            currentFolderPath_.clear();
            emailPage_.clear();
            emailTable_->setRowCount(0);
            emailPreview_->clear();

            previousPageButton_->setEnabled(false);
            nextPageButton_->setEnabled(false);
            pageLabel_->setText("No folders");
        }

        return;
    }
}

void MainWindow::performSearch()
{
    const QString term = searchInput_->text().trimmed();

    if (term.isEmpty())
    {
        showingSearchResults_ = false;

        if (currentArchiveId_ != -1)
            loadArchive(currentArchiveId_);

        return;
    }

    currentSearchTerm_ = term;
    currentPage_ = 0;
    showingSearchResults_ = true;

    loadSearchResultsPage();
}

void MainWindow::loadSearchResultsPage()
{
    if (!database_.loadSearchPage(
            currentSearchTerm_,
            searchPage_,
            pageSize_,
            currentPage_ * pageSize_,
            hasMoreEmails_))
    {
        QMessageBox::critical(
            this,
            "Search Error",
            database_.lastError()
        );

        return;
    }

    emailTable_->setRowCount(0);
    emailPreview_->clear();

    for (const auto& result : searchPage_)
    {
        const int row = emailTable_->rowCount();
        emailTable_->insertRow(row);

        emailTable_->setItem(
            row, 0,
            new QTableWidgetItem(result.archiveName)
        );

        auto* senderItem = new QTableWidgetItem(
            result.senderName
        );

        // Store the actual database email ID.
        senderItem->setData(
            Qt::UserRole,
            result.id
        );

        emailTable_->setItem(row, 1, senderItem);

        emailTable_->setItem(
            row, 2,
            new QTableWidgetItem(result.subject)
        );

        emailTable_->setItem(
            row, 3,
            new QTableWidgetItem("-")
        );

        emailTable_->setItem(
            row, 4,
            new QTableWidgetItem(
                QString::number(result.attachmentCount)
            )
        );
    }

    previousPageButton_->setEnabled(currentPage_ > 0);
    nextPageButton_->setEnabled(hasMoreEmails_);

    pageLabel_->setText(
        QString("Search page %1").arg(currentPage_ + 1)
    );

    statusBar()->showMessage(
        QString("Showing %1 search results")
            .arg(searchPage_.size())
    );
}

void MainWindow::showSelectedEmail()
{
    const int row = emailTable_->currentRow();

    if (row < 0)
        return;

    auto* item = emailTable_->item(row, 1);

    if (!item)
        return;

    const qint64 emailId =
        item->data(Qt::UserRole).toLongLong();

    if (!database_.loadEmailById(emailId, selectedEmail_))
    {
        QMessageBox::critical(
            this,
            "Database Error",
            database_.lastError()
        );

        return;
    }

    const Email* emailPtr = &selectedEmail_;

    const auto& email = *emailPtr;

    QString html =
        "<html><body style='"
        "margin: 16px;"
        "color: #202631;"
        "font-size: 10pt;"
        "line-height: 1.5;'>"
        "<pre style='"
        "white-space: pre-wrap;"
        "margin: 0;"
        "padding: 0;'>";

    html += QString::fromStdString(email.body).toHtmlEscaped();

    html += "</pre>";

    if (!email.attachments.empty())
    {
        html +=
        "<hr style='border: 0; border-top: 1px solid #E5E7EB;'>"
        "<h3 style='color: #202631;'>Attachments</h3>"
        "<ul style='padding-left: 20px;'>"
        "<style>"
        "a { color: #2563EB; text-decoration: none; }"
        "a:hover { color: #1D4ED8; text-decoration: underline; }"
        "</style>";

        for (const auto& attachment : email.attachments)
        {
            const QString filename =
                QString::fromStdString(attachment.filename);

            const QString path =
                QString::fromStdWString(attachment.savedPath.wstring());

            const QFileInfo fileInfo(path);

            if (fileInfo.exists())
            {
                const QString url =
                    QUrl::fromLocalFile(fileInfo.absoluteFilePath())
                        .toString(QUrl::FullyEncoded)
                        .toHtmlEscaped();

                html += QString(
                    "<li><a href='%1'>%2</a> (%3 bytes)</li>"
                ).arg(url, filename.toHtmlEscaped())
                 .arg(attachment.size);
            }
            else
            {
                html += QString(
                    "<li>%1 — file not found</li>"
                ).arg(filename.toHtmlEscaped());
            }
        }

        html += "</ul>";
    }

    html += "</body></html>";

    emailPreview_->setHtml(html);
}
