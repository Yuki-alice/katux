#include "app/MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Katux"));
    QApplication::setOrganizationName(QStringLiteral("Katux"));
    QApplication::setApplicationVersion(QStringLiteral(KATUX_VERSION));

    MainWindow w;
    w.resize(1280, 800);
    w.show();

    const QStringList args = QApplication::arguments();
    if (args.size() > 1)
        w.openPdf(args.at(1));

    return app.exec();
}
