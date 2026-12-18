cmake_minimum_required(VERSION 3.16)
project(FacultyWorkloadSystem VERSION 4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

set(_default_demo_buttons ON)
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(_default_demo_buttons OFF)
endif()
option(ENABLE_DEMO_BUTTONS "Show quick-fill demo credential buttons on LoginDialog" ${_default_demo_buttons})
option(BUILD_TESTING "Build unit tests" ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql PrintSupport Test)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql PrintSupport Test)
find_package(OpenSSL REQUIRED)

add_library(FacultyWorkloadCore STATIC
    src/models/Models.h
    src/db/DatabaseManager.h
    src/db/DatabaseManager.cpp
    src/db/Security.h
    src/db/Security.cpp
    src/db/UserRepository.h
    src/db/UserRepository.cpp
    src/db/FacultyRepository.h
    src/db/FacultyRepository.cpp
    src/db/CatalogRepository.h
    src/db/CatalogRepository.cpp
    src/db/AssignmentRepository.h
    src/db/AssignmentRepository.cpp
    src/db/RequestRepository.h
    src/db/RequestRepository.cpp
    src/db/AuditRepository.h
    src/db/AuditRepository.cpp
    src/services/WorkloadService.h
    src/services/WorkloadService.cpp
    src/services/SchedulerService.h
    src/services/SchedulerService.cpp
    src/services/ExportImportService.h
    src/services/ExportImportService.cpp
)

target_include_directories(FacultyWorkloadCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FacultyWorkloadCore PUBLIC
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Sql
    OpenSSL::Crypto
)

add_executable(FacultyWorkloadSystem
    src/main.cpp
    src/ui/ThemeManager.h
    src/ui/ThemeManager.cpp
    src/ui/PdfReportService.h
    src/ui/PdfReportService.cpp
    src/ui/LoginDialog.h
    src/ui/LoginDialog.cpp
    src/ui/ChangePasswordDialog.h
    src/ui/ChangePasswordDialog.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/widgets/DepartmentChartWidget.h
    src/ui/widgets/DepartmentChartWidget.cpp
    src/ui/widgets/TimetableGridWidget.h
    src/ui/widgets/TimetableGridWidget.cpp
    src/ui/pages/DashboardPage.h
    src/ui/pages/DashboardPage.cpp
    src/ui/pages/SchedulerPage.h
    src/ui/pages/SchedulerPage.cpp
    src/ui/pages/TimetablePage.h
    src/ui/pages/TimetablePage.cpp
    src/ui/pages/RequestsPage.h
    src/ui/pages/RequestsPage.cpp
    src/ui/pages/CatalogPage.h
    src/ui/pages/CatalogPage.cpp
    src/ui/pages/AdminUsersPage.h
    src/ui/pages/AdminUsersPage.cpp
    src/ui/pages/AuditPage.h
    src/ui/pages/AuditPage.cpp
)

target_include_directories(FacultyWorkloadSystem PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FacultyWorkloadSystem PRIVATE
    FacultyWorkloadCore
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::PrintSupport
)

if(ENABLE_DEMO_BUTTONS)
    target_compile_definitions(FacultyWorkloadSystem PRIVATE ENABLE_DEMO_BUTTONS)
endif()

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
