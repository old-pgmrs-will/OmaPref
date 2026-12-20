#include "cli.h"

#include "backend.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

#include <cstdio>

namespace {

QStringList withoutJson(const QStringList &args, bool *json) {
    QStringList kept;
    *json = false;
    for (const QString &arg : args) {
        if (arg == QLatin1String("--json"))
            *json = true;
        else
            kept.append(arg);
    }
    return kept;
}

QJsonObject snapshot(const Backend &backend) {
    QJsonObject values;
    const QStringList ids = {
        QStringLiteral("theme"), QStringLiteral("background"), QStringLiteral("font"), QStringLiteral("cjk"),
        QStringLiteral("textSize"), QStringLiteral("textDetail"), QStringLiteral("barPosition"),
        QStringLiteral("barBackground"), QStringLiteral("barVisible"), QStringLiteral("clockFormat"),
        QStringLiteral("clockVertical"), QStringLiteral("batteryPercent"), QStringLiteral("gaps"),
        QStringLiteral("corners"), QStringLiteral("transparency"), QStringLiteral("singleRatio"),
        QStringLiteral("animations"), QStringLiteral("layout"), QStringLiteral("dockPosition"),
        QStringLiteral("dockAutohide"), QStringLiteral("dockPins"), QStringLiteral("scale"),
        QStringLiteral("monitors"), QStringLiteral("nightlight"), QStringLiteral("stayAwake"),
        QStringLiteral("screensaver"), QStringLiteral("idleScreensaver"), QStringLiteral("idleLock"), QStringLiteral("displayOff"),
        QStringLiteral("kbLayout"), QStringLiteral("consoleKeymap"), QStringLiteral("x11Layout"),
        QStringLiteral("pointerSpeed"), QStringLiteral("touchpad"), QStringLiteral("touchscreen"),
        QStringLiteral("terminal"),
        QStringLiteral("browser"), QStringLiteral("editor"), QStringLiteral("agent"), QStringLiteral("dictation"),
        QStringLiteral("language"), QStringLiteral("sessionLocale"), QStringLiteral("systemLocale"),
        QStringLiteral("dns"), QStringLiteral("power"), QStringLiteral("autoSleep"), QStringLiteral("hibernation"),
        QStringLiteral("sleepTriggers"), QStringLiteral("sleepAbilities"), QStringLiteral("bluetooth"),
        QStringLiteral("notifications"), QStringLiteral("crashCapture"), QStringLiteral("suspendMenu"),
        QStringLiteral("fullscreen"),
    };
    for (const QString &id : ids)
        values.insert(id, backend.value(id));
    QJsonObject present;
    for (const QString &id : {QStringLiteral("bluetooth"), QStringLiteral("touchpad"), QStringLiteral("touchscreen")})
        present.insert(id, backend.present(id));
    QJsonObject root;
    root.insert(QStringLiteral("version"), backend.version());
    root.insert(QStringLiteral("supported"), backend.supported());
    root.insert(QStringLiteral("error"), backend.error());
    root.insert(QStringLiteral("notice"), backend.notice());
    root.insert(QStringLiteral("values"), values);
    root.insert(QStringLiteral("present"), present);
    return root;
}

void printUsage(QTextStream &out) {
    out << "omapref open\n"
           "omapref status [--json]\n"
           "omapref set <id> <value> [--json]\n"
           "omapref set idle <screensaver-seconds> <lock-seconds> [--json]\n"
           "omapref skill install [--json]\n"
           "omapref --version\n";
}

bool installSkill(QString *error) {
    QFile source(QStringLiteral(":/skill.md"));
    if (!source.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("The bundled skill is missing.");
        return false;
    }
    const QString destination = QDir::homePath() + QStringLiteral("/.agents/skills/omapref/SKILL.md");
    const QByteArray bytes = source.readAll();
    const QFileInfo info(destination);
    if (!QDir().mkpath(info.absolutePath())) {
        *error = QStringLiteral("Could not create the directory.");
        return false;
    }
    const QString temporary = destination + QStringLiteral(".omapref.tmp");
    QFile file(temporary);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.flush()) {
        *error = file.errorString();
        file.remove();
        return false;
    }
    file.close();
    if (::rename(QFile::encodeName(temporary).constData(), QFile::encodeName(destination).constData()) != 0) {
        *error = QStringLiteral("Could not replace the file.");
        QFile::remove(temporary);
        return false;
    }
    return true;
}

} // namespace

int runCli(Backend &backend, const QStringList &rawArgs) {
    bool json = false;
    const QStringList args = withoutJson(rawArgs, &json);
    QTextStream out(stdout);
    QTextStream err(stderr);
    if (args.size() == 1 && args.first() == QLatin1String("--version")) {
        out << "OmaPref v" << QCoreApplication::applicationVersion() << "\n";
        return 0;
    }
    if (args.isEmpty() || args.first() == QLatin1String("help") || args.first() == QLatin1String("--help")) {
        printUsage(out);
        return args.isEmpty() ? 1 : 0;
    }
    const QString command = args.first();
    if (command == QLatin1String("skill")) {
        if (args.size() != 2 || args.at(1) != QLatin1String("install")) {
            printUsage(err);
            return 1;
        }
        QString error;
        if (!installSkill(&error)) {
            err << error << "\n";
            return 1;
        }
        if (json)
            out << "{\"ok\":true}\n";
        else
            out << QDir::homePath() << "/.agents/skills/omapref/SKILL.md\n";
        return 0;
    }
    if (command == QLatin1String("status")) {
        if (args.size() != 1) {
            printUsage(err);
            return 1;
        }
        backend.refresh();
        const QJsonObject object = snapshot(backend);
        if (json)
            out << QJsonDocument(object).toJson(QJsonDocument::Compact) << "\n";
        else {
            out << "version=" << backend.version() << "\n";
            out << "supported=" << (backend.supported() ? "true" : "false") << "\n";
            const QJsonObject values = object.value(QStringLiteral("values")).toObject();
            for (auto it = values.begin(); it != values.end(); ++it)
                out << it.key() << "=" << it.value().toString() << "\n";
            if (!backend.error().isEmpty())
                err << backend.error() << "\n";
        }
        return backend.version().isEmpty() ? 1 : 0;
    }
    if (command == QLatin1String("set")) {
        backend.refresh();
        if (!backend.version().isEmpty() && !backend.supported()) {
            err << backend.error() << "\n";
            return 1;
        }
        if (args.size() == 4 && args.at(1) == QLatin1String("idle"))
            backend.setIdle(args.at(2), args.at(3));
        else if (args.size() == 3)
            backend.setChoice(args.at(1), args.at(2));
        else {
            printUsage(err);
            return 1;
        }
        const bool ok = backend.error().isEmpty();
        if (json) {
            QJsonObject object;
            object.insert(QStringLiteral("ok"), ok);
            object.insert(QStringLiteral("error"), backend.error());
            object.insert(QStringLiteral("notice"), backend.notice());
            if (args.at(1) == QLatin1String("idle")) {
                object.insert(QStringLiteral("idleScreensaver"), backend.value(QStringLiteral("idleScreensaver")));
                object.insert(QStringLiteral("idleLock"), backend.value(QStringLiteral("idleLock")));
            } else {
                object.insert(QStringLiteral("id"), args.at(1));
                object.insert(QStringLiteral("value"), backend.value(args.at(1)));
            }
            out << QJsonDocument(object).toJson(QJsonDocument::Compact) << "\n";
        } else if (!ok) {
            err << backend.error() << "\n";
        } else if (!backend.notice().isEmpty()) {
            out << backend.notice() << "\n";
        }
        return ok ? 0 : 1;
    }
    printUsage(err);
    return 1;
}
