#pragma once

#include <cstddef>
#include <filesystem>

#include <vector>

#ifdef _WIN32
#include <Windows.h>
#endif


#include <cstdint>
#include <string>

#include <libpff/features.h>
#include <libpff.h>
#include <optional>
#include <functional>

struct Attachment
{
    std::string filename;
    std::uint64_t size = 0;
    std::filesystem::path savedPath;
};

struct Recipient
{
    std::string name;
    std::string email;
};

struct Email
{
    std::string folderPath;

    std::string subject;
    std::string senderName;
    std::string senderEmail;
    std::string body;

    std::optional<std::uint64_t> deliveryTime;
    std::vector<Attachment> attachments;

    std::vector<Recipient> to;
    std::vector<Recipient> cc;
    std::vector<Recipient> bcc;
};

struct ImportStats
{
    std::size_t totalEmailsFound = 0;
    std::size_t skippedEmails = 0;
    std::size_t skippedAttachments = 0;
};

class PstReader
{
public:
    PstReader() = default;
    ~PstReader();
    bool getFirstEmail(Email& email);

    // A reader owns its PST handle, so don't accidentally copy it.
    PstReader(const PstReader&) = delete;
    PstReader& operator=(const PstReader&) = delete;

    bool open(const std::filesystem::path& path);
    bool getCounts(std::size_t& folderCount,
                   std::size_t& messageCount);

    void close();

    void setAttachmentDirectory(
        const std::filesystem::path& directory
    );

    bool getAllEmails(
        std::vector<Email>& emails,
        const std::function<void(std::size_t, std::size_t)>& progressCallback = {},
        ImportStats* stats = nullptr
    );

private:
    libpff_file_t* file_ = nullptr;
    bool isOpen_ = false;

    std::filesystem::path attachmentDirectory_ = "attachments";

    static bool countFolder(
        libpff_item_t* folder,
        std::size_t& folderCount,
        std::size_t& messageCount,
        libpff_error_t** error
    );

    static void clearError(libpff_error_t*& error);


    static bool extractEmailsFromFolder(
    libpff_item_t* folder,
    const std::string& parentPath,
    std::vector<Email>& emails,
    const std::filesystem::path& attachmentDirectory,
    libpff_error_t** error,
    const std::function<void(std::size_t, std::size_t)>& progressCallback,
    std::size_t totalMessages,
    std::size_t& processedMessageCount,
    ImportStats* stats
);
};