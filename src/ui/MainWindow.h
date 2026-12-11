#pragma once

#include <QMainWindow>
#include <vector>

#include <QVector>
#include <QTreeWidgetItem>

#include "../importer/PstReader.h"
#include "../database/EmailDatabase.h"

class QLineEdit;
class QPushButton;
class QLabel;
class QTreeWidget;
class QTableWidget;
class QTextBrowser;
class QTreeWidgetItem;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget* parent = nullptr);

    bool loadEmailPage(
        qint64 archiveId,
        const QString& folderPath,
        QVector<EmailListItem>& items,
        int pageSize,
        int offset,
        bool& hasMore
    );

    bool loadEmailById(qint64 emailId, Email& email);

private:
    QTreeWidget* folderTree_;
    QTableWidget* emailTable_;
    QTextBrowser* emailPreview_;

    std::vector<Email> emails_;
    EmailDatabase database_;

    QVector<ArchiveInfo> archives_;
    qint64 currentArchiveId_ = -1;
    void loadArchive(qint64 archiveId);


    QLineEdit* searchInput_;
    QPushButton* searchButton_;

    QPushButton* previousPageButton_;
    QPushButton* nextPageButton_;
    QLabel* pageLabel_;

    QString currentFolderPath_;
    QVector<EmailListItem> emailPage_;
    Email selectedEmail_;

    int currentPage_ = 0;
    const int pageSize_ = 100;
    bool hasMoreEmails_ = false;

    void loadFolderPage();

    QVector<EmailSearchItem> searchPage_;
    QString currentSearchTerm_;

    void loadSearchResultsPage();
    bool showingSearchResults_ = false;
    void performSearch();

    void importPst();
    void populateFolders();
    void populateEmails(const QString& folderPath);
    void showSelectedEmail();
};