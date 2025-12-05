#include <QApplication>
#include <clocale>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    // Set C locale for numeric - required by libmpv
    std::setlocale(LC_NUMERIC, "C");
    
    QApplication app(argc, argv);
    
    app.setApplicationName("Tapo View");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("tapo-view");
    
    MainWindow window;
    window.show();
    
    return app.exec();
}
