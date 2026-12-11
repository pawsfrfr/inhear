
#include "EmailDatabase.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QStringList>
#include <QDebug>

#include <filesystem>
#include <utility>

EmailDatabase::EmailDatabase()
{
    connectionName_ = "inhear_database";
}

EmailDatabase::~EmailDatabase()
{
    if (db_.isValid())
    {
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(connectionName_);
    }
}

bool EmailDatabase::open(const QString& databasePath)
{
    if (QSqlDatabase::contains(connectionName_))
        db_ = QSqlDatabase::database(connectionName_);
    else
        db_ = QSqlDatabase::addDatabase("QSQLITE", connectionName_);

    db_.setDatabaseName(databasePath);

    if (!db_.open())
    {
        lastError_ = db_.lastError().text();
        return false;
    }

    QSqlQuery pragma(db_);
    if (!pragma.exec("PRAGMA foreign_keys = ON"))
    {
        lastError_ = pragma.lastError().text();
        return false;
    }

    return initialize();
}

bool EmailDatabase::initialize()
{
    QSqlQuery query(db_);

    if (!query.exec(R"(
        CREATE TABLE IF NOT EXISTS archives (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            source_path TEXT NOT NULL UNIQUE
        )
    )"))
    {
        lastError_ = query.lastError().text();
        return false;
    }

    if (!query.exec(R"(
        CREATE TABLE IF NOT EXISTS emails (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            archive_id INTEGER NOT NULL,
            folder_path TEXT NOT NULL,
            subject TEXT,
            sender_name TEXT,
            sender_email TEXT,
            body TEXT,
            delivery_time INTEGER,
            FOREIGN KEY(archive_id) REFERENCES archives(id)
                ON DELETE CASCADE
        )
    )"))
    {
        lastError_ = query.lastError().text();
        return false;
    }

    // Migrate databases created by the earlier single-PST version.

    QSqlQuery debugQuery(db_);
    debugQuery.exec(R"(
        SELECT type, name, sql
        FROM sqlite_master
        WHERE tbl_name = 'emails'
        AND type IN ('index', 'trigger')
    )");

    while (debugQuery.next())
    {
        qDebug() << debugQuery.value(0).toString()
                << debugQuery.value(1).toString()
                << debugQuery.value(2).toString();
    }
    bool hasArchiveId = false;

    if (!query.exec("PRAGMA table_info(emails)"))
    {
        lastError_ = query.lastError().text();
        return false;
    }

    while (query.next())
    {
        if (query.value("name").toString() == "archive_id")
        {
            hasArchiveId = true;
            break;
        }
    }

    if (!hasArchiveId)
    {
        if (!query.exec(
            "ALTER TABLE emails ADD COLUMN archive_id INTEGER REFERENCES archives(id)"
        ))
        {
            lastError_ = query.lastError().text();
            return false;
        }
    }

    // Preserve existing emails by assigning them to a default archive.
    if (!query.exec(
        "SELECT COUNT(*) FROM emails WHERE archive_id IS NULL"
    ))
    {
        lastError_ = query.lastError().text();
        return false;
    }

    query.next();
    const qint64 legacyCount = query.value(0).toLongLong();

    if (legacyCount > 0)
    {
        QSqlQuery insertArchive(db_);
        insertArchive.prepare(R"(
            INSERT OR IGNORE INTO archives (name, source_path)
            VALUES (?, ?)
        )");

        insertArchive.addBindValue("Imported Archive");
        insertArchive.addBindValue("legacy://imported");

        if (!insertArchive.exec())
        {
            lastError_ = insertArchive.lastError().text();
            return false;
        }

        QSqlQuery updateEmails(db_);
        updateEmails.prepare(R"(
            UPDATE emails
            SET archive_id = (
                SELECT id FROM archives
                WHERE source_path = ?
            )
            WHERE archive_id IS NULL
        )");

        updateEmails.addBindValue("legacy://imported");

        if (!updateEmails.exec())
        {
            lastError_ = updateEmails.lastError().text();
            return false;
        }
    }

        if (!query.exec(
        "CREATE INDEX IF NOT EXISTS idx_emails_archive "
        "ON emails(archive_id)"
    ))
    {
        lastError_ = query.lastError().text();
        return false;
    }

    if (!query.exec(
        "CREATE INDEX IF NOT EXISTS idx_emails_archive_folder "
        "ON emails(archive_id, folder_path)"
    ))
    {
        lastError_ = query.lastError().text();
        return false;
    }

    if (!query.exec(R"(
        CREATE TABLE IF NOT EXISTS attachments (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            email_id INTEGER NOT NULL,
            filename TEXT,
            size INTEGER,
            saved_path TEXT,
            FOREIGN KEY(email_id) REFERENCES emails(id)
                ON DELETE CASCADE
        )
    )"))
    {
        lastError_ = query.lastError().text();
        return false;
    }

    if (!query.exec(
        "CREATE INDEX IF NOT EXISTS idx_attachments_email "
        "ON attachments(email_id)"
    ))
    {
        lastError_ = query.lastError().text();
        return false;
    }

    return true;
}

bool EmailDatabase::loadEmailPage(
    qint64 archiveId,
    const QString& folderPath,
    QVector<EmailListItem>& items,
    int pageSize,
    int offset,
    bool& hasMore)
{
    items.clear();
    hasMore = false;

    QSqlQuery query(db_);

    query.prepare(R"(
        SELECT
            e.id,
            e.subject,
            e.sender_name,
            (
                SELECT COUNT(*)
                FROM attachments a
                WHERE a.email_id = e.id
            )
        FROM emails e
        WHERE e.archive_id = ?
          AND e.folder_path = ?
        ORDER BY e.id
        LIMIT ? OFFSET ?
    )");

    query.addBindValue(archiveId);
    query.addBindValue(folderPath);
    query.addBindValue(pageSize + 1);
    query.addBindValue(offset);

    if (!query.exec())
    {
        lastError_ = query.lastError().text();
        return false;
    }

    while (query.next())
    {
        // Fetch one extra row to determine whether another page exists.
        if (items.size() == pageSize)
        {
            hasMore = true;
            break;
        }

        EmailListItem item;
        item.id = query.value(0).toLongLong();
        item.subject = query.value(1).toString();
        item.senderName = query.value(2).toString();
        item.attachmentCount = query.value(3).toInt();

        items.push_back(item);
    }

    return true;
}


bool EmailDatabase::loadEmailById(qint64 emailId, Email& email)
{
    email = Email{};

    QSqlQuery query(db_);

    query.prepare(R"(
        SELECT
            folder_path,
            subject,
            sender_name,
            sender_email,
            body,
            delivery_time
        FROM emails
        WHERE id = ?
    )");

    query.addBindValue(emailId);

    if (!query.exec())
    {
        lastError_ = query.lastError().text();
        return false;
    }

    if (!query.next())
    {
        lastError_ = "Email not found.";
        return false;
    }

    email.folderPath = query.value(0).toString().toStdString();
    email.subject = query.value(1).toString().toStdString();
    email.senderName = query.value(2).toString().toStdString();
    email.senderEmail = query.value(3).toString().toStdString();
    email.body = query.value(4).toString().toStdString();

    if (!query.value(5).isNull())
    {
        email.deliveryTime = query.value(5).toULongLong();
    }

    QSqlQuery attachmentQuery(db_);

    attachmentQuery.prepare(R"(
        SELECT filename, size, saved_path
        FROM attachments
        WHERE email_id = ?
    )");

    attachmentQuery.addBindValue(emailId);

    if (!attachmentQuery.exec())
    {
        lastError_ = attachmentQuery.lastError().text();
        return false;
    }

    while (attachmentQuery.next())
    {
        Attachment attachment;

        attachment.filename =
            attachmentQuery.value(0).toString().toStdString();

        attachment.size =
            attachmentQuery.value(1).toULongLong();

        attachment.savedPath =
            std::filesystem::path(
                attachmentQuery.value(2).toString().toStdString()
            );

        email.attachments.push_back(std::move(attachment));
    }

    return true;
}

bool EmailDatabase::saveArchive(
    const QString& name,
    const QString& sourcePath,
    const std::vector<Email>& emails)
{
    if (!db_.transaction())
    {
        lastError_ = db_.lastError().text();
        return false;
    }

    QSqlQuery archiveQuery(db_);
    archiveQuery.prepare(R"(
        INSERT INTO archives (name, source_path)
        VALUES (?, ?)
        ON CONFLICT(source_path)
        DO UPDATE SET name = excluded.name
    )");

    archiveQuery.addBindValue(name);
    archiveQuery.addBindValue(sourcePath);

    if (!archiveQuery.exec())
    {
        lastError_ = archiveQuery.lastError().text();
        db_.rollback();
        return false;
    }

    QSqlQuery findArchive(db_);
    findArchive.prepare(
        "SELECT id FROM archives WHERE source_path = ?"
    );
    findArchive.addBindValue(sourcePath);

    if (!findArchive.exec() || !findArchive.next())
    {
        lastError_ = findArchive.lastError().text();
        db_.rollback();
        return false;
    }

    const qint64 archiveId = findArchive.value(0).toLongLong();

    // Replace only this archive's old emails, not other archives.
    QSqlQuery deleteEmails(db_);
    deleteEmails.prepare("DELETE FROM emails WHERE archive_id = ?");
    deleteEmails.addBindValue(archiveId);

    if (!deleteEmails.exec())
    {
        lastError_ = deleteEmails.lastError().text();
        db_.rollback();
        return false;
    }

    QSqlQuery emailQuery(db_);
    emailQuery.prepare(R"(
        INSERT INTO emails (
            archive_id, folder_path, subject, sender_name,
            sender_email, body, delivery_time
        )
        VALUES (?, ?, ?, ?, ?, ?, ?)
    )");

    QSqlQuery attachmentQuery(db_);
    attachmentQuery.prepare(R"(
        INSERT INTO attachments (
            email_id, filename, size, saved_path
        )
        VALUES (?, ?, ?, ?)
    )");

    for (const auto& email : emails)
    {
        emailQuery.bindValue(0, archiveId);
        emailQuery.bindValue(1, QString::fromStdString(email.folderPath));
        emailQuery.bindValue(2, QString::fromStdString(email.subject));
        emailQuery.bindValue(3, QString::fromStdString(email.senderName));
        emailQuery.bindValue(4, QString::fromStdString(email.senderEmail));
        emailQuery.bindValue(5, QString::fromStdString(email.body));

        if (email.deliveryTime)
            emailQuery.bindValue(
                6, QVariant::fromValue<qulonglong>(*email.deliveryTime)
            );
        else
            emailQuery.bindValue(6, QVariant());

        if (!emailQuery.exec())
        {
            lastError_ = emailQuery.lastError().text();
            db_.rollback();
            return false;
        }

        const qint64 emailId =
            emailQuery.lastInsertId().toLongLong();

        for (const auto& attachment : email.attachments)
        {
            attachmentQuery.bindValue(0, emailId);
            attachmentQuery.bindValue(
                1, QString::fromStdString(attachment.filename)
            );
            attachmentQuery.bindValue(
                2, QVariant::fromValue<qulonglong>(attachment.size)
            );
            attachmentQuery.bindValue(
                3, QString::fromStdWString(
                    attachment.savedPath.wstring()
                )
            );

            if (!attachmentQuery.exec())
            {
                lastError_ = attachmentQuery.lastError().text();
                db_.rollback();
                return false;
            }
        }
    }

    if (!db_.commit())
    {
        lastError_ = db_.lastError().text();
        db_.rollback();
        return false;
    }

    return true;
}

bool EmailDatabase::loadArchives(QVector<ArchiveInfo>& archives)
{
    archives.clear();

    QSqlQuery query(db_);

    if (!query.exec(
        "SELECT id, name, source_path FROM archives ORDER BY id"
    ))
    {
        lastError_ = query.lastError().text();
        return false;
    }

    while (query.next())
    {
        ArchiveInfo archive;
        archive.id = query.value(0).toLongLong();
        archive.name = query.value(1).toString();
        archive.sourcePath = query.value(2).toString();

        archives.push_back(archive);
    }

    return true;
}

bool EmailDatabase::loadFolderPaths(
    qint64 archiveId,
    QStringList& folderPaths)
{
    folderPaths.clear();

    QSqlQuery query(db_);

    query.prepare(R"(
        SELECT DISTINCT folder_path
        FROM emails
        WHERE archive_id = ?
        ORDER BY folder_path
    )");

    query.addBindValue(archiveId);

    if (!query.exec())
    {
        lastError_ = query.lastError().text();
        return false;
    }

    while (query.next())
    {
        folderPaths.push_back(query.value(0).toString());
    }

    return true;
}

bool EmailDatabase::loadEmails(
    qint64 archiveId,
    std::vector<Email>& emails)
{
    emails.clear();

    QSqlQuery query(db_);
    query.prepare(R"(
        SELECT id, folder_path, subject, sender_name,
               sender_email, body, delivery_time
        FROM emails
        WHERE archive_id = ?
        ORDER BY id
    )");

    query.addBindValue(archiveId);

    if (!query.exec())
    {
        lastError_ = query.lastError().text();
        return false;
    }

    while (query.next())
    {
        Email email;
        const qint64 emailId = query.value(0).toLongLong();

        email.folderPath = query.value(1).toString().toStdString();
        email.subject = query.value(2).toString().toStdString();
        email.senderName = query.value(3).toString().toStdString();
        email.senderEmail = query.value(4).toString().toStdString();
        email.body = query.value(5).toString().toStdString();

        if (!query.value(6).isNull())
            email.deliveryTime = query.value(6).toULongLong();

        QSqlQuery attachmentQuery(db_);
        attachmentQuery.prepare(R"(
            SELECT filename, size, saved_path
            FROM attachments
            WHERE email_id = ?
        )");
        attachmentQuery.addBindValue(emailId);

        if (!attachmentQuery.exec())
        {
            lastError_ = attachmentQuery.lastError().text();
            return false;
        }

        while (attachmentQuery.next())
        {
            Attachment attachment;

            attachment.filename =
                attachmentQuery.value(0).toString().toStdString();

            attachment.size =
                attachmentQuery.value(1).toULongLong();

            attachment.savedPath = std::filesystem::path(
                attachmentQuery.value(2).toString().toStdWString()
            );

            email.attachments.push_back(std::move(attachment));
        }

        emails.push_back(std::move(email));
    }

    return true;
}

bool EmailDatabase::loadSearchPage(
    const QString& searchTerm,
    QVector<EmailSearchItem>& items,
    int pageSize,
    int offset,
    bool& hasMore)
{
    items.clear();
    hasMore = false;

    if (pageSize <= 0 || offset < 0)
    {
        lastError_ = "Invalid search pagination values.";
        return false;
    }

    const QString pattern = "%" + searchTerm + "%";

    QSqlQuery query(db_);

    query.prepare(R"(
        SELECT
            e.id,
            e.archive_id,
            a.name,
            e.folder_path,
            e.subject,
            e.sender_name,
            e.sender_email,
            (
                SELECT COUNT(*)
                FROM attachments at
                WHERE at.email_id = e.id
            )
        FROM emails e
        JOIN archives a ON a.id = e.archive_id
        WHERE
            e.subject LIKE ?
            OR e.sender_name LIKE ?
            OR e.sender_email LIKE ?
            OR e.body LIKE ?
        ORDER BY e.id DESC
        LIMIT ? OFFSET ?
    )");

    query.addBindValue(pattern);
    query.addBindValue(pattern);
    query.addBindValue(pattern);
    query.addBindValue(pattern);
    query.addBindValue(pageSize + 1);
    query.addBindValue(offset);

    if (!query.exec())
    {
        lastError_ = query.lastError().text();
        return false;
    }

    while (query.next())
    {
        // The extra record tells us whether another page exists.
        if (items.size() == pageSize)
        {
            hasMore = true;
            break;
        }

        EmailSearchItem item;

        item.id = query.value(0).toLongLong();
        item.archiveId = query.value(1).toLongLong();
        item.archiveName = query.value(2).toString();
        item.folderPath = query.value(3).toString();
        item.subject = query.value(4).toString();
        item.senderName = query.value(5).toString();
        item.senderEmail = query.value(6).toString();
        item.attachmentCount = query.value(7).toInt();

        items.push_back(item);
    }

    return true;
}

QString EmailDatabase::lastError() const
{
    return lastError_;
}

bool EmailDatabase::deleteArchive(qint64 archiveId)
{
    if (!db_.transaction())
    {
        lastError_ = db_.lastError().text();
        return false;
    }

    // Collect attachment paths before deleting database records.
    QStringList attachmentPaths;

    QSqlQuery pathQuery(db_);

    pathQuery.prepare(R"(
        SELECT at.saved_path
        FROM attachments at
        JOIN emails e ON e.id = at.email_id
        WHERE e.archive_id = ?
    )");

    pathQuery.addBindValue(archiveId);

    if (!pathQuery.exec())
    {
        lastError_ = pathQuery.lastError().text();
        db_.rollback();
        return false;
    }

    while (pathQuery.next())
        attachmentPaths.push_back(pathQuery.value(0).toString());

    // First delete attachment records belonging to this archive.
QSqlQuery deleteAttachments(db_);

deleteAttachments.prepare(R"(
    DELETE FROM attachments
    WHERE email_id IN (
        SELECT id FROM emails
        WHERE archive_id = ?
    )
)");

deleteAttachments.addBindValue(archiveId);

if (!deleteAttachments.exec())
{
    lastError_ = deleteAttachments.lastError().text();
    db_.rollback();
    return false;
}

// Then delete the archive's emails.
QSqlQuery deleteEmails(db_);

deleteEmails.prepare(
    "DELETE FROM emails WHERE archive_id = ?"
);

deleteEmails.addBindValue(archiveId);

if (!deleteEmails.exec())
{
    lastError_ = deleteEmails.lastError().text();
    db_.rollback();
    return false;
}

    // Finally delete the archive itself.
    QSqlQuery deleteArchiveQuery(db_);

    deleteArchiveQuery.prepare(
        "DELETE FROM archives WHERE id = ?"
    );

    deleteArchiveQuery.addBindValue(archiveId);

    if (!deleteArchiveQuery.exec())
    {
        lastError_ = deleteArchiveQuery.lastError().text();
        db_.rollback();
        return false;
    }

    if (deleteArchiveQuery.numRowsAffected() == 0)
    {
        lastError_ = "Archive not found.";
        db_.rollback();
        return false;
    }

    if (!db_.commit())
    {
        lastError_ = db_.lastError().text();
        db_.rollback();
        return false;
    }

    // Delete physical files only if no remaining archive references them.
    for (const QString& path : attachmentPaths)
    {
        QSqlQuery referenceQuery(db_);

        referenceQuery.prepare(R"(
            SELECT COUNT(*)
            FROM attachments
            WHERE saved_path = ?
        )");

        referenceQuery.addBindValue(path);

        if (!referenceQuery.exec() || !referenceQuery.next())
            continue;

        if (referenceQuery.value(0).toInt() == 0)
        {
            std::error_code error;

            std::filesystem::remove(
                std::filesystem::path(path.toStdWString()),
                error
            );
        }
    }

    return true;
}