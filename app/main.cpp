#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "accountstore.h"
#include "discovery.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Colai"));
    app.setApplicationName(QStringLiteral("Colai"));

    AccountStore accountStore;
    Discovery discovery;
    discovery.setDisplayName(accountStore.accountName());
    discovery.start();
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(
        QStringLiteral("accountStore"), &accountStore);
    engine.rootContext()->setContextProperty(
        QStringLiteral("discovery"), &discovery);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("ColaiApp", "Main");

    return app.exec();
}
