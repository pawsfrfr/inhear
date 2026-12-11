#include "PstReader.h"

#include <iostream>

#include <utility>

#include <string>
#include <vector>
#include <libpff/mapi.h>

#include <cstdint>

#include <fstream>
#include <filesystem>
#include <algorithm>

namespace
{
        bool readUtf8Entry(
        libpff_item_t* message,
        uint32_t entryType,
        std::string& output,
        libpff_error_t** error)
    {
        output.clear();

        size_t size = 0;

        const int sizeResult =
            libpff_message_get_entry_value_utf8_string_size(
                message,
                entryType,
                &size,
                error
            );

        // 0 means this property doesn't exist on this message.
        if (sizeResult == 0)
        {
            return true;
        }

        if (sizeResult != 1)
        {
            return false;
        }

        if (size == 0)
        {
            return true;
        }

        std::vector<uint8_t> buffer(size);

        const int readResult =
            libpff_message_get_entry_value_utf8_string(
                message,
                entryType,
                buffer.data(),
                buffer.size(),
                error
            );

        if (readResult == 0)
        {
            return true;
        }

        if (readResult != 1)
        {
            return false;
        }

        // The buffer is null-terminated, as documented by libpff.
        output = reinterpret_cast<const char*>(buffer.data());

        return true;
    }

        bool readRecipientString(
        libpff_item_t* recipients,
        int recipientIndex,
        uint32_t entryType,
        std::string& output,
        libpff_error_t** error)
{
    output.clear();

    size_t size = 0;

    int result =
        libpff_item_get_entry_value_utf8_string_size(
            recipients,
            recipientIndex,
            entryType,
            &size,
            0,
            error
        );

    if (result == 0)
    {
        return true;
    }

    if (result != 1)
    {
        return false;
    }

    if (size == 0)
    {
        return true;
    }

    std::vector<uint8_t> buffer(size);

    result = libpff_item_get_entry_value_utf8_string(
        recipients,
        recipientIndex,
        entryType,
        buffer.data(),
        buffer.size(),
        0,
        error
    );

    if (result == 0)
    {
        return true;
    }

    if (result != 1)
    {
        return false;
    }

    output.assign(
        reinterpret_cast<const char*>(buffer.data()),
        size - 1
    );

    return true;
}

        bool readPlainTextBody(
        libpff_item_t* message,
        std::string& output,
        libpff_error_t** error)
    {
        output.clear();

        size_t size = 0;

        const int sizeResult =
            libpff_message_get_plain_text_body_size(
                message,
                &size,
                error
            );

        if (sizeResult == 0)
        {
            return true; // No plain-text body available.
        }

        if (sizeResult != 1)
        {
            return false;
        }

        if (size == 0)
        {
            return true;
        }

        std::vector<uint8_t> buffer(size);

        const int readResult =
            libpff_message_get_plain_text_body(
                message,
                buffer.data(),
                buffer.size(),
                error
            );

        if (readResult == 0)
        {
            return true;
        }

        if (readResult != 1)
        {
            return false;
        }

        // libpff includes the null terminator in the reported size.
        output.assign(
            reinterpret_cast<const char*>(buffer.data()),
            size - 1
        );

        return true;
    }


        bool readFolderName(
        libpff_item_t* folder,
        std::string& output,
        libpff_error_t** error)
{
    output.clear();

    size_t size = 0;

    const int sizeResult =
        libpff_folder_get_utf8_name_size(
            folder,
            &size,
            error
        );

    if (sizeResult == 0)
        return true;

    if (sizeResult != 1)
        return false;

    if (size == 0)
        return true;

    std::vector<uint8_t> buffer(size);

    const int readResult =
        libpff_folder_get_utf8_name(
            folder,
            buffer.data(),
            buffer.size(),
            error
        );

    if (readResult == 0)
        return true;

    if (readResult != 1)
        return false;

    output.assign(
        reinterpret_cast<const char*>(buffer.data()),
        size - 1
    );

    return true;
}

        bool readAttachmentFilename(
        libpff_item_t* attachment,
        std::string& filename,
        libpff_error_t** error)
{
    filename.clear();

    // Try the long filename first.
    size_t size = 0;

    int result = libpff_item_get_entry_value_utf8_string_size(
        attachment,
        0,
        LIBPFF_ENTRY_TYPE_ATTACHMENT_FILENAME_LONG,
        &size,
        0,
        error
    );

    // Fall back to the short filename if the long one is absent.
    uint32_t entryType = LIBPFF_ENTRY_TYPE_ATTACHMENT_FILENAME_LONG;

    if (result == 0)
    {
        entryType = LIBPFF_ENTRY_TYPE_ATTACHMENT_FILENAME_SHORT;

        result = libpff_item_get_entry_value_utf8_string_size(
            attachment,
            0,
            entryType,
            &size,
            0,
            error
        );
    }

    if (result == 0)
    {
        filename = "attachment.bin";
        return true;
    }

    if (result != 1)
    {
        return false;
    }

    std::vector<uint8_t> buffer(size);

    result = libpff_item_get_entry_value_utf8_string(
        attachment,
        0,
        entryType,
        buffer.data(),
        buffer.size(),
        0,
        error
    );

    if (result != 1)
    {
        return false;
    }

    filename = reinterpret_cast<const char*>(buffer.data());

    return true;
}

        bool saveAttachmentData(
        libpff_item_t* attachment,
        const std::filesystem::path& outputPath,
        std::uint64_t& attachmentSize,
        libpff_error_t** error)
{
    size64_t size = 0;

    const int sizeResult =
        libpff_attachment_get_data_size(
            attachment,
            &size,
            error
        );

    if (sizeResult != 1)
    {
        return false;
    }

    attachmentSize = static_cast<std::uint64_t>(size);

    std::ofstream output(outputPath, std::ios::binary);

    if (!output)
    {
        return false;
    }

    constexpr size_t CHUNK_SIZE = 64 * 1024;

    std::vector<uint8_t> buffer(CHUNK_SIZE);

    std::uint64_t remaining = attachmentSize;

    while (remaining > 0)
    {
        const size_t bytesToRead =
            static_cast<size_t>(
                std::min<std::uint64_t>(remaining, CHUNK_SIZE)
            );

        const ssize_t bytesRead =
            libpff_attachment_data_read_buffer(
                attachment,
                buffer.data(),
                bytesToRead,
                error
            );

        if (bytesRead <= 0)
        {
            return false;
        }

        output.write(
            reinterpret_cast<const char*>(buffer.data()),
            bytesRead
        );

        if (!output)
        {
            return false;
        }

        remaining -= static_cast<std::uint64_t>(bytesRead);
    }

    return true;
}

    bool extractAttachments(
    libpff_item_t* message,
    std::size_t emailIndex,
    Email& email,
    const std::filesystem::path& attachmentDirectory,
    ImportStats* stats,
    libpff_error_t** error)
{
    int attachmentCount = 0;

    const int countResult =
        libpff_message_get_number_of_attachments(
            message,
            &attachmentCount,
            error
        );

    if (countResult != 1)
    {
        return false;
    }

    // Nothing to extract. This is a perfectly valid email.
    if (attachmentCount == 0)
    {
        return true;
    }

    const std::filesystem::path emailDirectory =
        attachmentDirectory /
        ("email_" + std::to_string(emailIndex));

    std::error_code filesystemError;

    std::filesystem::create_directories(
        emailDirectory,
        filesystemError
    );

    if (filesystemError)
    {
        return false;
    }

    for (int i = 0; i < attachmentCount; ++i)
    {
        libpff_item_t* attachment = nullptr;

        if (libpff_message_get_attachment(
        message, i, &attachment, error) != 1)
        {
            std::cerr << "Skipping attachment " << i
                    << " for email " << emailIndex
                    << ": could not retrieve attachment.\n";

            // Release a partially returned attachment, if any.
            if (attachment != nullptr)
            {
                libpff_error_t* freeError = nullptr;
                libpff_item_free(&attachment, &freeError);

                if (freeError != nullptr)
                {
                    libpff_error_free(&freeError);
                }
            }

            if (stats != nullptr)
            {
                ++stats->skippedAttachments;
            }

            if (*error != nullptr)
            {
                libpff_error_free(error);
            }

            continue;
        }

        Attachment extracted;

        bool success = readAttachmentFilename(
            attachment,
            extracted.filename,
            error
        );

        // Strip any directory components from the original filename.
        std::string safeName =
            std::filesystem::path(extracted.filename)
                .filename().string();

        // Replace characters Windows doesn't allow in filenames.
        for (char& character : safeName)
        {
            if (character == '<' || character == '>' ||
                character == ':' || character == '"' ||
                character == '/' || character == '\\' ||
                character == '|' || character == '?' ||
                character == '*')
            {
                character = '_';
            }
        }

        if (safeName.empty() || safeName == "." || safeName == "..")
        {
            safeName = "attachment.bin";
        }

        // The index prevents duplicate filenames from overwriting each other.
        const std::string outputName =
            "attachment_" + std::to_string(i) + "_" + safeName;

        extracted.savedPath = emailDirectory / outputName;

        if (success)
        {
            success = saveAttachmentData(
                attachment,
                extracted.savedPath,
                extracted.size,
                error
            );
        }

        libpff_error_t* freeError = nullptr;

        libpff_item_free(&attachment, &freeError);

        if (freeError != nullptr)
        {
            libpff_error_free(&freeError);
        }
        if (!success)
        {
            std::cerr << "Skipping attachment: "
                    << extracted.filename
                    << " (email " << emailIndex
                    << ", attachment " << i << ")\n";

            std::filesystem::remove(
                extracted.savedPath,
                filesystemError
            );

            if (stats != nullptr)
            {
                ++stats->skippedAttachments;
            }

            if (*error != nullptr)
            {
                libpff_error_free(error);
            }

            continue;
        }

        email.attachments.push_back(std::move(extracted));
    }

    return true;
}

}



bool PstReader::extractEmailsFromFolder(
    libpff_item_t* folder,
    const std::string& parentPath,
    std::vector<Email>& emails,
    const std::filesystem::path& attachmentDirectory,
    libpff_error_t** error,
    const std::function<void(std::size_t, std::size_t)>& progressCallback,
    std::size_t totalMessages,
    std::size_t& processedMessageCount,
    ImportStats* stats
)
{
    // Read this folder's name.
    std::string folderName;

    if (!readFolderName(folder, folderName, error))
    {
        return false;
    }

    // Build the full folder path.
    std::string currentPath = parentPath;

    if (!folderName.empty())
    {
        if (!currentPath.empty())
        {
            currentPath += "/";
        }

        currentPath += folderName;
    }

    int numberOfMessages = 0;
    int numberOfFolders = 0;

    if (libpff_folder_get_number_of_sub_messages(
            folder, &numberOfMessages, error) != 1)
    {
        return false;
    }

    if (libpff_folder_get_number_of_sub_folders(
            folder, &numberOfFolders, error) != 1)
    {
        return false;
    }

    // Extract every message directly inside this folder.
    for (int i = 0; i < numberOfMessages; ++i)
    {
        const std::size_t currentEmailIndex = processedMessageCount++;
        libpff_item_t* message = nullptr;

        if (libpff_folder_get_sub_message(
            folder, i, &message, error) != 1)
    {
        std::cerr << "Skipping email at folder "
                << currentPath
                << ", message index " << i
                << ": could not retrieve message.\n";

        if (*error != nullptr)
        {
            libpff_error_free(error);
        }

        if (stats != nullptr)
        {
            ++stats->skippedEmails;
        }

        if (progressCallback)
        {
            progressCallback(processedMessageCount, totalMessages);
        }

        continue;
    }

        // A fresh object for every email.
        Email email;
        email.folderPath = currentPath;

        std::string failureStage = "Subject";

        bool readSuccess = readUtf8Entry(
            message,
            LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
            email.subject,
            error
        );

        if (readSuccess)
        {
            failureStage = "Sender name";

            readSuccess = readUtf8Entry(
                message,
                LIBPFF_ENTRY_TYPE_MESSAGE_SENDER_NAME,
                email.senderName,
                error
            );
        }

        if (readSuccess)
        {
            failureStage = "Sender email";

            readSuccess = readUtf8Entry(
                message,
                LIBPFF_ENTRY_TYPE_MESSAGE_SENDER_EMAIL_ADDRESS,
                email.senderEmail,
                error
            );
        }

        if (readSuccess)
        {
            failureStage = "Email body";

            readSuccess = readPlainTextBody(
                message,
                email.body,
                error
            );
        }

        // Extract delivery time.
        if (readSuccess)
        {
            std::uint64_t deliveryTime = 0;

            failureStage = "Delivery time";
            

            const int timeResult =
                libpff_message_get_delivery_time(
                    message,
                    &deliveryTime,
                    error
                );

            if (timeResult == -1)
            {
                readSuccess = false;
            }
            else if (timeResult == 1)
            {
                email.deliveryTime = deliveryTime;
            }
            else
            {
                email.deliveryTime = std::nullopt;
            }
        }

        // Extract recipients.
        if (readSuccess)
        {
            libpff_item_t* recipients = nullptr;

            failureStage = "Recipients";

            const int recipientsResult =
                libpff_message_get_recipients(
                    message,
                    &recipients,
                    error
                );

            if (recipientsResult == -1)
            {
                readSuccess = false;
            }
            else if (recipientsResult == 1)
            {
                int numberOfRecipients = 0;

                if (libpff_item_get_number_of_record_sets(
                        recipients,
                        &numberOfRecipients,
                        error) != 1)
                {
                    readSuccess = false;
                }

                for (int j = 0;
                     readSuccess && j < numberOfRecipients;
                     ++j)
                {
                    std::uint32_t recipientType = 0;

                    const int typeResult =
                        libpff_recipients_get_type(
                            recipients,
                            j,
                            &recipientType,
                            error
                        );

                    if (typeResult == -1)
                    {
                        readSuccess = false;
                        break;
                    }

                    if (typeResult == 0)
                    {
                        continue;
                    }

                    Recipient recipient;

                    failureStage = "Recipient name";

                    const bool nameRead =
                        readRecipientString(
                            recipients,
                            j,
                            LIBPFF_ENTRY_TYPE_DISPLAY_NAME,
                            recipient.name,
                            error
                        );

                    bool emailRead = false;

                    if (nameRead)
                    {
                        failureStage = "Recipient email";

                        emailRead = readRecipientString(
                            recipients,
                            j,
                            LIBPFF_ENTRY_TYPE_EMAIL_ADDRESS,
                            recipient.email,
                            error
                        );
                    }

                    if (!emailRead)
                    {
                        readSuccess = false;
                        break;
                    }

                    switch (recipientType)
                    {
                    case LIBPFF_RECIPIENT_TYPE_TO:
                        email.to.push_back(recipient);
                        break;

                    case LIBPFF_RECIPIENT_TYPE_CC:
                        email.cc.push_back(recipient);
                        break;

                    case LIBPFF_RECIPIENT_TYPE_BCC:
                        email.bcc.push_back(recipient);
                        break;

                    case LIBPFF_RECIPIENT_TYPE_ORIGINATOR:
                    default:
                        break;
                    }
                }

                libpff_error_t* recipientFreeError = nullptr;

                libpff_item_free(
                    &recipients,
                    &recipientFreeError
                );

                clearError(recipientFreeError);
            }


        }

                // Extract this email's attachments.
                
        if (readSuccess)
        {
            failureStage = "Attachments";
            readSuccess = extractAttachments(
                message,
                currentEmailIndex,
                email,
                attachmentDirectory,
                stats,
                error
            );  
        }

        // Release the message before checking success.
        libpff_error_t* freeError = nullptr;

        libpff_item_free(&message, &freeError);
        clearError(freeError);

        if (!readSuccess)
        {
            std::cerr << "\nSkipping email\n";
            std::cerr << "Folder: " << currentPath << '\n';
            std::cerr << "Message index: " << i << '\n';
            std::cerr << "Failed operation: " << failureStage << '\n';

            if (*error != nullptr)
            {
                libpff_error_free(error);
            }

            if (stats != nullptr)
            {
                ++stats->skippedEmails;
            }

            continue;
        }

        // Store this completed email.
        emails.push_back(std::move(email));

        // Report progress after each completed email.
        if (progressCallback)
        {
            progressCallback(processedMessageCount, totalMessages);
        }
    }

    // Now recursively process every child folder.
    for (int i = 0; i < numberOfFolders; ++i)
    {
        libpff_item_t* subFolder = nullptr;

        if (libpff_folder_get_sub_folder(
                folder, i, &subFolder, error) != 1)
        {
            return false;
        }

        const bool success = extractEmailsFromFolder(
            subFolder,
            currentPath,
            emails,
            attachmentDirectory,
            error,
            progressCallback,
            totalMessages,
            processedMessageCount,
            stats
        );

        libpff_error_t* freeError = nullptr;

        libpff_item_free(&subFolder, &freeError);
        clearError(freeError);

        if (!success)
        {
            return false;
        }
    }

    return true;
}



bool PstReader::getFirstEmail(Email& email)
{
    std::vector<Email> emails;

    if (!getAllEmails(emails) || emails.empty())
    {
        return false;
    }

    email = std::move(emails.front());

    return true;
}

bool PstReader::getAllEmails(
    std::vector<Email>& emails,
    const std::function<void(std::size_t, std::size_t)>& progressCallback,
    ImportStats* stats
)
{
    emails.clear();

    if (stats != nullptr)
    {
        *stats = {};
    }

    if (!isOpen_)
    {
        std::cerr << "No PST file is currently open.\n";
        return false;
    }

    // First, count the total number of emails in the PST.
    std::size_t folderCount = 0;
    std::size_t totalMessages = 0;

    if (!getCounts(folderCount, totalMessages))
    {
        std::cerr << "Failed to count emails in PST.\n";
        return false;
    }

    if (stats != nullptr)
    {
        *stats = ImportStats{};
        stats->totalEmailsFound = totalMessages;
    }

    std::cout << "Total emails to import: "
              << totalMessages << '\n';

    libpff_error_t* error = nullptr;
    libpff_item_t* rootFolder = nullptr;

    if (libpff_file_get_root_folder(
            file_, &rootFolder, &error) != 1)
    {
        std::cerr << "Failed to retrieve PST root folder.\n";
        clearError(error);
        return false;
    }

    std::size_t processedMessageCount = 0;

    const bool success = extractEmailsFromFolder(
        rootFolder,
        "",
        emails,
        attachmentDirectory_,
        &error,
        progressCallback,
        totalMessages,
        processedMessageCount,
        stats
    );

    libpff_error_t* freeError = nullptr;

    libpff_item_free(&rootFolder, &freeError);
    clearError(freeError);

    if (!success)
    {
        std::cerr << "\n========== PST IMPORT ERROR ==========\n";
        std::cerr << "Failed after extracting "
                  << emails.size() << " emails.\n";

        if (error != nullptr)
        {
            char errorMessage[4096] = {};

            libpff_error_backtrace_sprint(
                error,
                errorMessage,
                sizeof(errorMessage)
            );

            std::cerr << "libpff error details:\n"
                      << errorMessage << '\n';
        }
        else
        {
            std::cerr << "No libpff error details available.\n";
        }

        std::cerr << "======================================\n";

        clearError(error);
        emails.clear();
        return false;
    }

    clearError(error);

    return true;
}

PstReader::~PstReader()
{
    close();
}

void PstReader::clearError(libpff_error_t*& error)
{
    if (error != nullptr)
    {
        libpff_error_free(&error);
    }
}

bool PstReader::open(const std::filesystem::path& path)
{
    close();

    libpff_error_t* error = nullptr;

    if (libpff_file_initialize(&file_, &error) != 1)
    {
        std::cerr << "Failed to initialize libpff.\n";
        clearError(error);
        return false;
    }

    int result = -1;

#ifdef _WIN32
    result = libpff_file_open_wide(
        file_,
        path.c_str(),
        libpff_get_access_flags_read(),
        &error
    );
#else
    const std::string nativePath = path.string();

    result = libpff_file_open(
        file_,
        nativePath.c_str(),
        libpff_get_access_flags_read(),
        &error
    );
#endif

    if (result != 1)
{
    std::cerr << "Failed to open PST file: "
              << path << '\n';

    if (error != nullptr)
    {
        char errorMessage[4096] = {};

        libpff_error_backtrace_sprint(
            error,
            errorMessage,
            sizeof(errorMessage)
        );

        std::cerr << "libpff error:\n"
                  << errorMessage << '\n';
    }

    clearError(error);

    libpff_file_free(&file_, &error);
    clearError(error);

    return false;
    }

    isOpen_ = true;
    return true;
}

void PstReader::setAttachmentDirectory(
    const std::filesystem::path& directory)
{
    attachmentDirectory_ = directory;
}

void PstReader::close()
{
    if (file_ == nullptr)
    {
        return;
    }

    libpff_error_t* error = nullptr;

    if (isOpen_)
    {
        libpff_file_close(file_, &error);
        clearError(error);
        isOpen_ = false;
    }

    libpff_file_free(&file_, &error);
    clearError(error);
}

bool PstReader::getCounts(
    std::size_t& folderCount,
    std::size_t& messageCount)
{
    folderCount = 0;
    messageCount = 0;

    if (!isOpen_)
    {
        std::cerr << "No PST file is currently open.\n";
        return false;
    }

    libpff_error_t* error = nullptr;
    libpff_item_t* rootFolder = nullptr;

    if (libpff_file_get_root_folder(
            file_, &rootFolder, &error) != 1)
    {
        std::cerr << "Failed to retrieve PST root folder.\n";
        clearError(error);
        return false;
    }

    const bool success = countFolder(
        rootFolder,
        folderCount,
        messageCount,
        &error
    );

    libpff_error_t* freeError = nullptr;
    libpff_item_free(&rootFolder, &freeError);
    clearError(freeError);
    clearError(error);

    return success;
}

bool PstReader::countFolder(
    libpff_item_t* folder,
    std::size_t& folderCount,
    std::size_t& messageCount,
    libpff_error_t** error)
{
    int numberOfMessages = 0;
    int numberOfFolders = 0;

    if (libpff_folder_get_number_of_sub_messages(
            folder, &numberOfMessages, error) != 1)
    {
        return false;
    }

    if (libpff_folder_get_number_of_sub_folders(
            folder, &numberOfFolders, error) != 1)
    {
        return false;
    }

    messageCount += static_cast<std::size_t>(numberOfMessages);

    for (int i = 0; i < numberOfFolders; ++i)
    {
        libpff_item_t* subFolder = nullptr;

        if (libpff_folder_get_sub_folder(
                folder, i, &subFolder, error) != 1)
        {
            return false;
        }

        ++folderCount;

        const bool success = countFolder(
            subFolder,
            folderCount,
            messageCount,
            error
        );

        libpff_error_t* freeError = nullptr;
    libpff_item_free(&subFolder, &freeError);
    clearError(freeError);

        if (!success)
        {
            return false;
        }
    }

    return true;
}