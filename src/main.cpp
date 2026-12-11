#include <QApplication>
#include <QCoreApplication>
#include <QFont>
#include "ui/MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // Use Segoe UI for normal text, with emoji and symbol fallbacks.
    QFont appFont;
    appFont.setFamilies({
        "Segoe UI",
        "Segoe UI Emoji",
        "Segoe UI Symbol"
    });

    app.setFont(appFont);

    QCoreApplication::setOrganizationName("inhear");
    QCoreApplication::setApplicationName("inhear");

    MainWindow window;
    window.show();

    return app.exec();
}