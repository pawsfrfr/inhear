# inhear

A lightweight, open-source Outlook PST archive reader for Windows.

inhear is a desktop application built with C++ and Qt that lets you import, browse, and search email archives stored in Microsoft Outlook PST files.

## Features

- Import email messages from Outlook PST archives.
- Browse imported archives and their folder structure.
- Search across imported email archives.
- View email details, including sender, recipients, subject, date, and message body.
- View and access email attachments.
- Manage imported archives without deleting the original PST files.
- Paginated email browsing.

## Tech Stack

- **C++20**
- **Qt 6.12.1** - Widgets and SQL
- **CMake 3.20+**
- **libpff** - PST file parsing
- **SQLite** - Local email database

## Requirements

To build inhear from source on Windows, you will need:

- Windows 10/11, x64
- Visual Studio with the MSVC C++ toolchain
- CMake 3.20 or newer
- Qt 6.12.1 for MSVC x64, including Widgets and SQL
- A locally built libpff DLL and its corresponding import library

The repository includes the libpff source and its required supporting source dependencies. libpff must be built before configuring inhear.

## Building from Source

### 1. Clone the repository

powershell: 
git clone https://github.com/pawsfrfr/inhear.git
cd inhear


### 2. Build libpff

Build the vendored libpff source using the included build script and its build instructions.

The current CMake configuration expects these files after building:

external/libpff/vs2026/Release/x64/
    libpff.dll
    libpff.lib
    zlib.dll

### 3. Configure the project

Run the following from a Visual Studio Developer PowerShell with the MSVC x64 environment configured:

powershell: 
cmake -S . -B build -G Ninja `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/msvc2022_64"


### 4. Build

powershell: cmake --build build --config Release

The executable and required libpff runtime DLLs will be placed in the build output directory.

## Download

Prebuilt Windows x64 releases are available from the project's GitHub Releases page.

[GitHub Releases](https://github.com/pawsfrfr/inhear/releases)

## Data and Privacy

inhear is designed to work with locally imported PST archives. Your original PST files are not deleted when you remove an imported archive from the application.

Do not commit personal PST files, extracted attachments, databases, or other private email data to the repository.

## License

This project is licensed under the MIT License.

Third-party dependencies are subject to their respective licenses. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the `licenses/` directory for details.


