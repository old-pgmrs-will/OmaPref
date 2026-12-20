// omapref — desktop settings for Omarchy 4.5/4.6.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTextStream>
#include <QTimer>
#include <QUrl>

#include "backend.h"
#include "cli.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    QStringList arguments;
    for (int i = 1; i < argc; ++i)
        arguments << QString::fromLocal8Bit(argv[i]);
    const bool gui = arguments.isEmpty() || arguments.first() == QLatin1String("open");
    // Status and set must not open a window or touch the compositor.
    if (!gui)
        qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));

    // Desktop file name must be set before QGuiApplication constructs, or the
    // platform theme's portal Settings call associates the D-Bus connection
    // first and host.portal.Registry.Register is refused.
    QGuiApplication::setDesktopFileName(QStringLiteral("omapref"));
    QGuiApplication::setApplicationName(QStringLiteral("omapref"));
    QGuiApplication app(argc, argv);
    app.setApplicationVersion(QStringLiteral("1.0.0"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("omapref")));
    QQuickStyle::setStyle(QStringLiteral("Material"));

    const QString languageFile = qEnvironmentVariable("OMAPREF_LANGUAGE_FILE");
    const QString catalogs = qEnvironmentVariable("OMAPREF_CATALOG_DIR");
    Translator translator(languageFile, catalogs.isEmpty() ? QStringLiteral(":/i18n") : catalogs);
    app.installTranslator(&translator);

    Theme theme(qEnvironmentVariable("OMAPREF_THEME_DIR"));
    Backend backend;
    QObject::connect(&translator, &Translator::changed, &backend, &Backend::retranslate);

    if (!gui)
        return runCli(backend, arguments);

    const QString fixture = qEnvironmentVariable("OMAPREF_FIXTURE");
    if (!fixture.isEmpty()) {
        QString error;
        if (!backend.loadSnapshotFile(fixture, &error)) {
            QTextStream(stderr) << error << "\n";
            return 1;
        }
    }
    if (const QString page = qEnvironmentVariable("OMAPREF_PAGE"); !page.isEmpty())
        backend.setPage(page);

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty(QStringLiteral("translator"), &translator);
    engine.rootContext()->setContextProperty(QStringLiteral("theme"), &theme);
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.rootContext()->setContextProperty(QStringLiteral("prefWidth"), qEnvironmentVariable("OMAPREF_WIDTH").toInt());
    engine.rootContext()->setContextProperty(QStringLiteral("prefHeight"), qEnvironmentVariable("OMAPREF_HEIGHT").toInt());
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    if (fixture.isEmpty())
        QTimer::singleShot(0, &backend, &Backend::refresh);

    if (const QString grab = qEnvironmentVariable("OMAPREF_GRAB"); !grab.isEmpty()) {
        auto *timer = new QTimer(&app);
        timer->setInterval(300);
        QObject::connect(timer, &QTimer::timeout, &app, [&engine, &backend, timer, grab] {
            if (backend.busy())
                return;
            auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
            if (!window) {
                QCoreApplication::exit(1);
                return;
            }
            const bool saved = window->grabWindow().save(grab);
            timer->stop();
            QCoreApplication::exit(saved ? 0 : 1);
        });
        timer->start();
    }

    return app.exec();
}
