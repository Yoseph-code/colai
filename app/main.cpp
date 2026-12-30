#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "accountstore.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Colai"));
    app.setApplicationName(QStringLiteral("Colai"));

    AccountStore accountStore;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(
        QStringLiteral("accountStore"), &accountStore);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("ColaiApp", "Main");

    return app.exec();
}
