cmake_minimum_required(VERSION 3.20)

project(PasswordManager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Network Concurrent)

# Эталонная структура: каждая подсистема — отдельная папка.
set(PROJECT_INCLUDE_DIRS
    src
    src/core
    src/models
    src/widgets
    src/windows
    src/storage
    src/network
    src/api
)

set(PROJECT_SOURCES
    src/core/CryptoService.cpp
    src/core/PasswordGenerator.cpp
    src/core/LogService.cpp
    src/core/ReminderService.cpp
    src/models/PasswordModel.cpp
    src/widgets/PasswordStrengthWidget.cpp
    src/windows/MainWindow.cpp
    src/windows/PasswordEntryDialog.cpp
    src/storage/PasswordRepository.cpp
    src/network/NetworkService.cpp
    src/api/ImportExportService.cpp
    resources/resources.qrc
)

add_executable(PasswordManager ${PROJECT_SOURCES} src/main.cpp)

target_include_directories(PasswordManager PRIVATE ${PROJECT_INCLUDE_DIRS})
target_link_libraries(PasswordManager PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    Qt6::Concurrent
)

# Чек-лист: предупреждения компилятора должны быть включены.
if(MSVC)
    target_compile_options(PasswordManager PRIVATE /W4)
else()
    target_compile_options(PasswordManager PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    set_target_properties(PasswordManager PROPERTIES WIN32_EXECUTABLE ON)
endif()

option(BUILD_SCREENSHOT_TOOL "Build the local UI screenshot capture helper" OFF)
if(BUILD_SCREENSHOT_TOOL)
    add_executable(ScreenshotCapture
        tools/ScreenshotCapture.cpp
        ${PROJECT_SOURCES}
    )
    target_include_directories(ScreenshotCapture PRIVATE ${PROJECT_INCLUDE_DIRS})
    target_link_libraries(ScreenshotCapture PRIVATE
        Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Sql Qt6::Network Qt6::Concurrent
    )
endif()

option(BUILD_DATABASE_POPULATOR "Build the local test-data database populator" OFF)
if(BUILD_DATABASE_POPULATOR)
    add_executable(PopulateDatabase
        tools/PopulateDatabase.cpp
        src/core/CryptoService.cpp
        src/storage/PasswordRepository.cpp
    )
    target_include_directories(PopulateDatabase PRIVATE ${PROJECT_INCLUDE_DIRS})
    target_link_libraries(PopulateDatabase PRIVATE Qt6::Core Qt6::Sql)
endif()

include(GNUInstallDirs)
install(TARGETS PasswordManager RUNTIME DESTINATION .)

if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE NAMES windeployqt HINTS "${QT_ROOT_DIR}/bin")
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_target(deploy_windows
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_SOURCE_DIR}/dist/windows"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:PasswordManager>" "${CMAKE_SOURCE_DIR}/dist/windows/"
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --compiler-runtime --no-translations "${CMAKE_SOURCE_DIR}/dist/windows/$<TARGET_FILE_NAME:PasswordManager>"
            COMMENT "Deploying Windows runtime"
            DEPENDS PasswordManager
        )
    endif()
endif()

if(UNIX AND NOT APPLE)
    add_custom_target(deploy_linux
        COMMAND "bash" "../../scripts/deploy_linux.sh" "$<TARGET_FILE_NAME:PasswordManager>" "../../dist/linux"
        COMMENT "Deploying Linux runtime"
        DEPENDS PasswordManager
    )
endif()

enable_testing()
add_subdirectory(tests)
