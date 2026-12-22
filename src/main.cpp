#include <QApplication>

#include "appstyle.h"
#include "storage.h"
#include "demowindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    configureApplicationStyle(app);
    muatData();

    DemoWindow window;
    window.show();

    return app.exec();
}
