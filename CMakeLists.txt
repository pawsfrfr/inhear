cmake_minimum_required(VERSION 3.20)

project(inhear
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

# Location of our locally built libpff.
set(LIBPFF_ROOT "${CMAKE_SOURCE_DIR}/external/libpff")
set(LIBPFF_BIN "${LIBPFF_ROOT}/vs2026/Release/x64")

# libpff is a DLL, so we import its linker library and runtime DLL.
add_library(libpff SHARED IMPORTED GLOBAL)

set_target_properties(libpff PROPERTIES
    IMPORTED_IMPLIB "${LIBPFF_BIN}/libpff.lib"
    IMPORTED_LOCATION "${LIBPFF_BIN}/libpff.dll"
    INTERFACE_INCLUDE_DIRECTORIES "${LIBPFF_ROOT}/include"
)

add_executable(inhear
    src/main.cpp
    src/importer/PstReader.cpp
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/database/EmailDatabase.cpp
    src/database/EmailDatabase.h
)

target_link_libraries(inhear PRIVATE
    libpff
    Qt6::Widgets
    Qt6::Sql
)

# Copy runtime dependencies beside the executable.
add_custom_command(TARGET inhear POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${LIBPFF_BIN}/libpff.dll"
        "$<TARGET_FILE_DIR:inhear>"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${LIBPFF_BIN}/zlib.dll"
        "$<TARGET_FILE_DIR:inhear>"
)





