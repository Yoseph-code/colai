#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "accountstore.h"
#include "discovery.h"
#include "updater.h"
#include "link.h"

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
    Link link;
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    link.setIdentity(accountStore.accountName(), QStringLiteral("Celular"));
#else
    link.setIdentity(accountStore.accountName(), QStringLiteral("PC"));
#endif
    link.start();
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(
        QStringLiteral("accountStore"), &accountStore);
    engine.rootContext()->setContextProperty(
        QStringLiteral("discovery"), &discovery);
    engine.rootContext()->setContextProperty(
        QStringLiteral("updater"), &updater);
    engine.rootContext()->setContextProperty(
        QStringLiteral("link"), &link);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("ColaiApp", "Main");

    return app.exec();
}
