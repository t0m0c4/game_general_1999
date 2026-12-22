#include "MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("The General"));
    app.setOrganizationName(QStringLiteral("NewGamePort"));

    General::MainWindow window;
    window.show();
    return app.exec();
}
