#include <QApplication>

#include "appstyle.h"
#include "storage.h"
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    configureApplicationStyle(app);
    muatData();

    MainWindow window;
    window.show();

    return app.exec();
}
