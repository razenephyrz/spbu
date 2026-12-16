cmake_minimum_required(VERSION 3.16)

project(UAS VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

qt_add_executable(UAS
    src/main.cpp
    src/ui/mainwindow.cpp
    src/ui/dashboard_page.cpp
    src/ui/transactions_page.cpp
    src/ui/budget_page.cpp
    src/ui/ui_helpers.cpp
    src/services/expense_service.cpp
    src/data/persistence.cpp
    include/ui/mainwindow.h
    include/model/expense.h
    include/services/expense_service.h
    include/ui/helpers.h
    mainwindow.ui
)

target_include_directories(UAS PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(UAS PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(UAS PROPERTIES
    AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS UAS
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
