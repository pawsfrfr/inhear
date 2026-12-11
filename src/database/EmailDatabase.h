
#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QStringList>
#include <QVector>
#include <vector>

#include "../importer/PstReader.h"

struct ArchiveInfo
{
    qint64 id = 0;
    QString name;
    QString sourcePath;
};

struct EmailSearchItem
{
    qint64 id = 0;
    qint64 archiveId = 0;

    QString archiveName;
    QString folderPath;
    QString subject;
    QString senderName;
    QString senderEmail;

    int attachmentCount = 0;
};

struct EmailListItem
{
    qint64 id = 0;
    QString subject;
    QString senderName;
    int attachmentCount = 0;
};

class EmailDatabase
{
public:
    EmailDatabase();
    ~EmailDatabase();

    bool open(const QString& databasePath);
    bool initialize();

    bool saveArchive(
        const QString& name,
        const QString& sourcePath,
        const std::vector<Email>& emails
    );

    bool loadArchives(QVector<ArchiveInfo>& archives);

    bool loadFolderPaths(
        qint64 archiveId,
        QStringList& folderPaths
    );

    bool loadEmailPage(
        qint64 archiveId,
        const QString& folderPath,
        QVector<EmailListItem>& items,
        int pageSize,
        int offset,
        bool& hasMore
    );

    bool loadEmailById(qint64 emailId, Email& email);

    bool loadEmails(
        qint64 archiveId,
        std::vector<Email>& emails
    );

    QString lastError() const;

    bool loadSearchPage(
        const QString& searchTerm,
        QVector<EmailSearchItem>& items,
        int pageSize,
        int offset,
        bool& hasMore
    );

    bool deleteArchive(qint64 archiveId);

private:
    QSqlDatabase db_;
    QString connectionName_;
    QString lastError_;
};
