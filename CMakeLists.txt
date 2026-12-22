cmake_minimum_required(VERSION 3.16)
project(spbu_ui_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS
    ${CMAKE_SOURCE_DIR}/ui ${CMAKE_SOURCE_DIR}/ui/halaman
    ${CMAKE_SOURCE_DIR}/ui/komponen ${CMAKE_SOURCE_DIR}/ui/dialog)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

include_directories(src src/halaman)

add_executable(spbu_ui_demo
    src/main.cpp
    Backend/models.cpp Backend/models.h
    Backend/budget.cpp Backend/budget.h
    Backend/storage.cpp Backend/storage.h
    src/appstyle.cpp src/appstyle.h
    src/demowindow.cpp src/demowindow.h
    src/doughnutchartwidget.cpp src/doughnutchartwidget.h
    # Header halaman harus didaftarkan agar AUTOUIC menemukannya
    src/halaman/halamanberanda.h src/halaman/halamanmutasi.h
    src/halaman/halamanchart.h src/halaman/halamancsv.h
    ui/ikon.qrc
    ui/jendelautama.ui
    ui/halaman/halamanberanda.ui ui/halaman/halamanmutasi.ui
    ui/halaman/halamanchart.ui ui/halaman/halamancsv.ui
    ui/komponen/itemtransaksi.ui ui/komponen/itemlegenda.ui
    ui/komponen/itemtetap.ui ui/komponen/toast.ui
    ui/dialog/dialogtransaksi.ui ui/dialog/dialogtetap.ui ui/dialog/dialogkonfirmasi.ui)

target_include_directories(spbu_ui_demo PRIVATE Backend)
target_link_libraries(spbu_ui_demo PRIVATE Qt6::Widgets)
