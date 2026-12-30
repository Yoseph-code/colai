#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "accountstore.h"
#include "discovery.h"
#include "updater.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Colai"));
    app.setApplicationName(QStringLiteral("Colai"));
    app.setApplicationVersion(QStringLiteral("0.2.0"));

    AccountStore accountStore;
    Discovery discovery;
    discovery.setDisplayName(accountStore.accountName());
    discovery.start();
    Updater updater;
    updater.check();
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(
        QStringLiteral("accountStore"), &accountStore);
    engine.rootContext()->setContextProperty(
        QStringLiteral("discovery"), &discovery);
    engine.rootContext()->setContextProperty(
        QStringLiteral("updater"), &updater);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("ColaiApp", "Main");

    return app.exec();
}
