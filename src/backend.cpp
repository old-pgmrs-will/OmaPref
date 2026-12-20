#include "backend.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <cstdio>

namespace {

constexpr const char *displayOffPluginId = "omapref.display-off";

QVariantMap choice(const QString &label, const QString &value) {
    return {{QStringLiteral("label"), label}, {QStringLiteral("value"), value}};
}

bool writeAtomic(const QString &destination, const QByteArray &bytes, QString *error) {
    const QFileInfo info(destination);
    if (!QDir().mkpath(info.absolutePath())) {
        if (error)
            *error = QStringLiteral("Could not create the directory.");
        return false;
    }
    const QString temporary = destination + QStringLiteral(".omapref.tmp");
    QFile file(temporary);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    if (file.write(bytes) != bytes.size() || !file.flush()) {
        if (error)
            *error = file.errorString();
        file.close();
        file.remove();
        return false;
    }
    file.close();
    // rename replaces a file on the same filesystem, which is the whole save.
    if (::rename(QFile::encodeName(temporary).constData(), QFile::encodeName(destination).constData()) != 0) {
        if (error)
            *error = QStringLiteral("Could not replace the file.");
        QFile::remove(temporary);
        return false;
    }
    return true;
}

QString onOff(bool on) {
    return on ? QStringLiteral("on") : QStringLiteral("off");
}

QString failureText(const CommandResult &result) {
    const QString text = result.err.isEmpty() ? result.out : result.err;
    return text.size() > 500 ? text.left(500) : text;
}

} // namespace

PrefPaths defaultPrefPaths() {
    PrefPaths paths;
    const QString home = QDir::homePath();
    paths.configDir = home + QStringLiteral("/.config/omarchy");
    paths.stateDir = home + QStringLiteral("/.local/state/omarchy");
    paths.hyprInput = home + QStringLiteral("/.config/hypr/input.lua");
    paths.logindDropIn = powerDropInPath(QStringLiteral("autoSleep"));
    paths.sleepDropIn = powerDropInPath(QStringLiteral("hibernation"));
    const QString root = qEnvironmentVariable("OMARCHY_PATH", QStringLiteral("/usr/share/omarchy"));
    paths.shellDefaults = root + QStringLiteral("/config/omarchy/shell.json");
    return paths;
}

Backend::Backend(Runner *runner, const PrefPaths &paths, QObject *parent)
    : QObject(parent), m_runner(runner ? runner : &m_ownedRunner), m_paths(paths.configDir.isEmpty() ? defaultPrefPaths() : paths) {}

QString Backend::say(const QString &english) const {
    const QByteArray utf8 = english.toUtf8();
    return QCoreApplication::translate("Backend", utf8.constData());
}

void Backend::setError(const QString &error) {
    m_notice.clear();
    m_error = error;
    emit messagesChanged();
}

void Backend::setNotice(const QString &notice) {
    m_error.clear();
    m_notice = notice;
    emit messagesChanged();
}

void Backend::touch() {
    ++m_stamp;
    emit stampChanged();
}

void Backend::bumpBusy(bool busy) {
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
    if (busy && QCoreApplication::instance())
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
}

QString Backend::value(const QString &id) const {
    return m_values.value(id);
}

bool Backend::present(const QString &id) const {
    return m_present.value(id, false);
}

void Backend::setPage(const QString &page) {
    static const QStringList pages{QStringLiteral("appearance"), QStringLiteral("display"), QStringLiteral("input"),
                                   QStringLiteral("idle"), QStringLiteral("apps"), QStringLiteral("system"),
                                   QStringLiteral("power")};
    if (!pages.contains(page) || page == m_page)
        return;
    m_page = page;
    emit pageChanged();
}

void Backend::setTyping(bool typing) {
    if (m_typing == typing)
        return;
    m_typing = typing;
    emit typingChanged();
}

void Backend::setIdleDraft(const QString &screensaver, const QString &lock) {
    m_draftTouched = true;
    m_draftScreensaver = screensaver;
    m_draftLock = lock;
    emit idleDirtyChanged();
}

bool Backend::idleDirty() const {
    if (!m_draftTouched)
        return false;
    return m_draftScreensaver != m_values.value(QStringLiteral("idleScreensaver"))
        || m_draftLock != m_values.value(QStringLiteral("idleLock"));
}

CommandResult Backend::exec(const QString &program, const QStringList &args, int timeoutMs) {
    return m_runner->run(program, args, timeoutMs);
}

void Backend::put(const QString &id, const QString &next) {
    m_values.insert(id, next);
}

QVariantList Backend::fixedOptions(const QString &id) const {
    QVariantList list;
    auto add = [&](const QString &label, const QString &optionValue) { list.append(choice(label, optionValue)); };
    if (id == QLatin1String("cjk")) {
        add(say(QStringLiteral("Default")), QStringLiteral("default"));
        add(say(QStringLiteral("Japanese")), QStringLiteral("jp"));
        add(say(QStringLiteral("Korean")), QStringLiteral("kr"));
        add(say(QStringLiteral("Simplified Chinese")), QStringLiteral("sc"));
        add(say(QStringLiteral("Traditional Chinese")), QStringLiteral("tc"));
        add(say(QStringLiteral("Hong Kong")), QStringLiteral("hk"));
    } else if (id == QLatin1String("textSize")) {
        for (int size = 9; size <= 20; ++size)
            add(QLocale().toString(size), QString::number(size));
    } else if (id == QLatin1String("barPosition") || id == QLatin1String("dockPosition")) {
        add(say(QStringLiteral("Top")), QStringLiteral("top"));
        add(say(QStringLiteral("Bottom")), QStringLiteral("bottom"));
        add(say(QStringLiteral("Left")), QStringLiteral("left"));
        add(say(QStringLiteral("Right")), QStringLiteral("right"));
    } else if (id == QLatin1String("barBackground")) {
        add(say(QStringLiteral("Opaque")), QStringLiteral("opaque"));
        add(say(QStringLiteral("Glassy")), QStringLiteral("glassy"));
        add(say(QStringLiteral("None")), QStringLiteral("none"));
    } else if (id == QLatin1String("clockFormat")) {
        const QList<QPair<const char *, const char *>> formats = {
            {"Sunday 14:30", "dddd HH:mm"},
            {"Sunday 2:30 PM", "dddd h:mm AP"},
            {"Sunday 14:30:05", "dddd HH:mm:ss"},
            {"Sunday 2:30:05 PM", "dddd h:mm:ss AP"},
            {"14:30", "HH:mm"},
            {"2:30 PM", "h:mm AP"},
            {"Sun 3 May 14:30", "ddd d MMM HH:mm"},
            {"Sun 3 May 2:30 PM", "ddd d MMM h:mm AP"},
            {"3 May W18 2026", "d MMMM 'W'ww yyyy"},
            {"2026-05-03 14:30", "yyyy-MM-dd HH:mm"},
        };
        for (const auto &format : formats)
            add(say(QString::fromUtf8(format.first)), QString::fromUtf8(format.second));
    } else if (id == QLatin1String("clockVertical")) {
        const QList<QPair<const char *, const char *>> formats = {
            {"14 — 30", "HH\n—\nmm"},
            {"2 — 30 PM", "h\n—\nmm\nAP"},
            {"03 May W18 '26", "dd\nMMM\n'W'ww\n''yy"},
            {"14 30", "HH\nmm"},
        };
        for (const auto &format : formats)
            add(say(QString::fromUtf8(format.first)), QString::fromUtf8(format.second));
    } else if (id == QLatin1String("corners")) {
        add(say(QStringLiteral("Follow the theme")), QStringLiteral("theme"));
        add(say(QStringLiteral("Sharp")), QStringLiteral("sharp"));
        add(say(QStringLiteral("Rounded")), QStringLiteral("rounded"));
    } else if (id == QLatin1String("transparency")) {
        add(say(QStringLiteral("Opaque")), QStringLiteral("opaque"));
        add(say(QStringLiteral("Transparent")), QStringLiteral("transparent"));
        add(say(QStringLiteral("Glassy")), QStringLiteral("glassy"));
    } else if (id == QLatin1String("layout")) {
        add(say(QStringLiteral("Tiling")), QStringLiteral("dwindle"));
        add(say(QStringLiteral("Scrolling")), QStringLiteral("scrolling"));
        add(say(QStringLiteral("Floating")), QStringLiteral("floating"));
    } else if (id == QLatin1String("scale")) {
        for (const char *preset : {"1", "1.25", "1.6", "2", "3", "4"})
            add(QString::fromUtf8(preset), QString::fromUtf8(preset));
    } else if (id == QLatin1String("pointerSpeed")) {
        const QList<QPair<const char *, const char *>> speeds = {
            {"Slowest", "-1"}, {"Slower", "-0.75"}, {"Slow", "-0.5"}, {"Slightly slow", "-0.25"},
            {"Normal", "0"}, {"Slightly fast", "0.25"}, {"Fast", "0.5"}, {"Faster", "0.75"},
            {"Fastest", "1"},
        };
        for (const auto &speed : speeds)
            add(say(QString::fromUtf8(speed.first)), QString::fromUtf8(speed.second));
    } else if (id == QLatin1String("terminal")) {
        add(QStringLiteral("Alacritty"), QStringLiteral("alacritty"));
        add(QStringLiteral("Foot"), QStringLiteral("foot"));
        add(QStringLiteral("Ghostty"), QStringLiteral("ghostty"));
        add(QStringLiteral("Kitty"), QStringLiteral("kitty"));
    } else if (id == QLatin1String("browser")) {
        add(QStringLiteral("Chromium"), QStringLiteral("chromium"));
        add(QStringLiteral("Chrome"), QStringLiteral("chrome"));
        add(QStringLiteral("Brave"), QStringLiteral("brave"));
        add(QStringLiteral("Brave Origin"), QStringLiteral("brave-origin"));
        add(QStringLiteral("Edge"), QStringLiteral("edge"));
        add(QStringLiteral("Firefox"), QStringLiteral("firefox"));
        add(QStringLiteral("Zen"), QStringLiteral("zen"));
    } else if (id == QLatin1String("editor")) {
        add(QStringLiteral("Code"), QStringLiteral("code"));
        add(QStringLiteral("Cursor"), QStringLiteral("cursor"));
        add(QStringLiteral("Zed"), QStringLiteral("zed"));
        add(QStringLiteral("Sublime Text"), QStringLiteral("sublime_text"));
        add(QStringLiteral("Helix"), QStringLiteral("helix"));
        add(QStringLiteral("Vim"), QStringLiteral("vim"));
        add(QStringLiteral("Emacs"), QStringLiteral("emacs"));
        add(QStringLiteral("Neovim"), QStringLiteral("nvim"));
    } else if (id == QLatin1String("agent")) {
        const QList<QPair<const char *, const char *>> agents = {
            {"Pi", "pi"}, {"Oh My Pi", "omp"}, {"OpenCode", "opencode"}, {"Ori", "ori"},
            {"Claude Code", "claude"}, {"Codex", "codex"}, {"Grok", "grok"}, {"OpenClaw", "openclaw"},
            {"Antigravity", "agy"}, {"Hermes", "hermes"}, {"GitHub Copilot", "copilot"}, {"Crush", "crush"},
            {"Cursor CLI", "cursor-agent"}, {"Muse Code", "muse"}, {"Kimi", "kimi"}, {"Qwen Code", "qwen"},
            {"DeepSeek Harness", "dsh"}, {"MiniMax Code", "mcode"}, {"Kiro CLI", "kiro-cli"}, {"Freebuff", "freebuff"},
            {"Kilo", "kilo"}, {"Devin CLI", "devin"}, {"Amp", "amp"}, {"Command Code", "commandcode"},
        };
        for (const auto &agent : agents)
            add(QString::fromUtf8(agent.first), QString::fromUtf8(agent.second));
    } else if (id == QLatin1String("dictation")) {
        add(QStringLiteral("Superwhisper"), QStringLiteral("superwhisper"));
        add(QStringLiteral("Voxtype"), QStringLiteral("voxtype"));
    } else if (id == QLatin1String("power")) {
        add(say(QStringLiteral("Power saver")), QStringLiteral("power-saver"));
        add(say(QStringLiteral("Balanced")), QStringLiteral("balanced"));
        add(say(QStringLiteral("Performance")), QStringLiteral("performance"));
    }
    return list;
}

QVariantList Backend::options(const QString &id) const {
    QVariantList list = m_dynamic.value(id);
    if (list.isEmpty())
        list = fixedOptions(id);
    const QString current = m_values.value(id);
    if (current.isEmpty())
        return list;
    for (const QVariant &item : list)
        if (item.toMap().value(QStringLiteral("value")).toString() == current)
            return list;
    list.prepend(choice(current, current));
    return list;
}

void Backend::rebuildDerived() {
    if (!m_textPx.isEmpty())
        put(QStringLiteral("textDetail"),
            say(QStringLiteral("Shell %1 px, interface scale %2, terminal %3 pt."))
                .arg(m_textPx, m_textGtk.isEmpty() ? QStringLiteral("?") : m_textGtk,
                     m_textPt.isEmpty() ? QStringLiteral("?") : m_textPt));
    QStringList lines;
    for (const MonitorLine &monitor : m_monitors) {
        QString line = QStringLiteral("%1  %2×%3  %4")
                           .arg(monitor.name)
                           .arg(monitor.width)
                           .arg(monitor.height)
                           .arg(QString::number(monitor.scale));
        if (monitor.focused)
            line += QStringLiteral("  ") + say(QStringLiteral("focused"));
        lines.append(line);
    }
    if (!lines.isEmpty())
        put(QStringLiteral("monitors"), lines.join(QLatin1Char('\n')));
    if (m_logindActions.size() == 3)
        put(QStringLiteral("sleepTriggers"),
            say(QStringLiteral("Idle: %1. Suspend key: %2. Lid: %3."))
                .arg(m_logindActions.at(0), m_logindActions.at(1), m_logindActions.at(2)));
    if (m_sleepAbilities.size() == 3)
        put(QStringLiteral("sleepAbilities"),
            say(QStringLiteral("Suspend: %1. Hibernate: %2. Power off: %3."))
                .arg(m_sleepAbilities.at(0), m_sleepAbilities.at(1), m_sleepAbilities.at(2)));
}

void Backend::retranslate() {
    rebuildDerived();
    touch();
}

bool Backend::loadSnapshotFile(const QString &path, QString *error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    QVariantMap values;
    const QJsonObject valueObject = root.value(QStringLiteral("values")).toObject();
    for (auto it = valueObject.begin(); it != valueObject.end(); ++it)
        values.insert(it.key(), it.value().toString());
    QVariantMap present;
    const QJsonObject presentObject = root.value(QStringLiteral("present")).toObject();
    for (auto it = presentObject.begin(); it != presentObject.end(); ++it)
        present.insert(it.key(), it.value().toBool());
    m_dynamic.clear();
    const QJsonObject optionObject = root.value(QStringLiteral("options")).toObject();
    for (auto it = optionObject.begin(); it != optionObject.end(); ++it) {
        QVariantList list;
        for (const QJsonValue &entry : it.value().toArray()) {
            const QJsonObject choiceObject = entry.toObject();
            list.append(choice(choiceObject.value(QStringLiteral("label")).toString(),
                               choiceObject.value(QStringLiteral("value")).toString()));
        }
        m_dynamic.insert(it.key(), list);
    }
    if (root.contains(QStringLiteral("monitorLines"))) {
        m_monitors.clear();
        for (const QJsonValue &entry : root.value(QStringLiteral("monitorLines")).toArray()) {
            const QJsonObject object = entry.toObject();
            MonitorLine line;
            line.name = object.value(QStringLiteral("name")).toString();
            line.width = object.value(QStringLiteral("width")).toInt();
            line.height = object.value(QStringLiteral("height")).toInt();
            line.scale = object.value(QStringLiteral("scale")).toDouble(1);
            line.focused = object.value(QStringLiteral("focused")).toBool();
            if (!line.name.isEmpty())
                m_monitors.append(line);
        }
    }
    m_version = root.value(QStringLiteral("version")).toString(QStringLiteral("4.5.0"));
    m_versionKnown = true;
    m_supported = settingsVersionSupported(m_version);
    emit supportChanged();
    loadSnapshot(values, present);
    return true;
}

void Backend::loadSnapshot(const QVariantMap &values, const QVariantMap &present) {
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        m_values.insert(it.key(), it.value().toString());
    for (auto it = present.cbegin(); it != present.cend(); ++it)
        m_present.insert(it.key(), it.value().toBool());
    if (m_values.contains(QStringLiteral("textGtk")))
        m_textGtk = m_values.take(QStringLiteral("textGtk"));
    if (m_values.contains(QStringLiteral("textPt")))
        m_textPt = m_values.take(QStringLiteral("textPt"));
    m_textPx = m_values.value(QStringLiteral("textSize"));
    rebuildDerived();
    touch();
}

QString Backend::idleSource(QString *error) const {
    const QString user = m_paths.configDir + QStringLiteral("/shell.json");
    const QFileInfo userInfo(user);
    if (userInfo.exists() && userInfo.size() > 0)
        return user;
    const QFileInfo defaults(m_paths.shellDefaults);
    if (defaults.exists() && defaults.size() > 0)
        return m_paths.shellDefaults;
    if (error)
        *error = QStringLiteral("Shell config was not found.");
    return {};
}

bool Backend::applyIdle(int screensaver, int lock, QString *error, QString *warning) {
    QString sourceError;
    const QString source = idleSource(&sourceError);
    if (source.isEmpty()) {
        if (error)
            *error = say(sourceError);
        return false;
    }
    QFile file(source);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = say(QStringLiteral("Shell config was not found."));
        return false;
    }
    const IdlePatch patch = patchIdle(file.readAll(), screensaver, lock);
    file.close();
    if (patch.check != IdleCheck::Ok) {
        const char *message = "Shell config is not valid JSON.";
        if (patch.check == IdleCheck::NonPositive)
            message = "The screensaver must be more than 0 seconds. The lock must be 0 (off) or more.";
        else if (patch.check == IdleCheck::LockBeforeScreensaver)
            message = "Lock must be at least the screensaver time.";
        if (error)
            *error = say(QString::fromUtf8(message));
        return false;
    }
    QString writeError;
    const QString destination = m_paths.configDir + QStringLiteral("/shell.json");
    if (!writeAtomic(destination, patch.json, &writeError)) {
        if (error)
            *error = say(writeError);
        return false;
    }
    const CommandResult reload = exec(QStringLiteral("omarchy-shell"), {QStringLiteral("shell"), QStringLiteral("reloadConfig")}, 8000);
    if ((!reload.started || reload.code != 0) && warning) {
        const QString detail = failureText(reload);
        *warning = detail.isEmpty() ? say(QStringLiteral("Saved. The bar did not reload: %1")).arg(QStringLiteral("omarchy-shell"))
                                    : say(QStringLiteral("Saved. The bar did not reload: %1")).arg(detail);
    }
    return true;
}

QString Backend::displayOffConfigPath() const {
    return m_paths.configDir + QStringLiteral("/omapref/display-off.json");
}

bool Backend::applyDisplayOff(int seconds, QString *error, QString *warning) {
    const QString directory = m_paths.configDir + QStringLiteral("/plugins/") + QLatin1String(displayOffPluginId);
    QString writeError;
    bool pluginChanged = false;
    for (const QString &name : {QStringLiteral("manifest.json"), QStringLiteral("Service.qml")}) {
        QFile resource(QStringLiteral(":/displayoff/") + name);
        if (!resource.open(QIODevice::ReadOnly)) {
            if (error)
                *error = say(QStringLiteral("Could not replace the file."));
            return false;
        }
        const QByteArray bytes = resource.readAll();
        QFile current(directory + QLatin1Char('/') + name);
        // The shell reloads every plugin when a plugin file changes, so an unchanged file is left alone.
        if (current.open(QIODevice::ReadOnly) && current.readAll() == bytes)
            continue;
        current.close();
        pluginChanged = true;
        if (!writeAtomic(directory + QLatin1Char('/') + name, bytes, &writeError)) {
            if (error)
                *error = writeError.isEmpty() ? say(QStringLiteral("Could not replace the file.")) : say(writeError);
            return false;
        }
    }
    // Not inside the plugin folder: the shell reloads every plugin when a plugin file changes.
    QJsonObject config;
    config.insert(QStringLiteral("seconds"), seconds);
    if (!writeAtomic(displayOffConfigPath(), QJsonDocument(config).toJson(QJsonDocument::Indented), &writeError)) {
        if (error)
            *error = writeError.isEmpty() ? say(QStringLiteral("Could not replace the file.")) : say(writeError);
        return false;
    }
    if (seconds == 0)
        return true;
    QFile shellConfig(m_paths.configDir + QStringLiteral("/shell.json"));
    if (!pluginChanged && shellConfig.open(QIODevice::ReadOnly)) {
        const QJsonArray plugins = QJsonDocument::fromJson(shellConfig.readAll()).object().value(QStringLiteral("plugins")).toArray();
        for (const QJsonValue &entry : plugins)
            if (entry.toObject().value(QStringLiteral("id")).toString() == QLatin1String(displayOffPluginId))
                return true;
    }
    // The shell only loads a plugin it has scanned and listed in shell.json.
    exec(QStringLiteral("omarchy-shell"), {QStringLiteral("shell"), QStringLiteral("rescanPlugins")}, 8000);
    const CommandResult enable = exec(QStringLiteral("omarchy"),
                                      {QStringLiteral("plugin"), QStringLiteral("enable"), QLatin1String(displayOffPluginId)}, 15000);
    if (!enable.started || enable.code != 0) {
        const QString detail = failureText(enable);
        if (warning)
            *warning = detail.isEmpty() ? say(QStringLiteral("Saved. The display-off plugin was not enabled."))
                                        : say(QStringLiteral("Saved. The display-off plugin was not enabled: %1")).arg(detail);
    }
    return true;
}

bool Backend::applyAgent(const QString &agent, QString *error) {
    if (!agentAllowed(agent)) {
        if (error)
            *error = say(QStringLiteral("Choose one of the listed values."));
        return false;
    }
    QString writeError;
    if (!writeAtomic(m_paths.configDir + QStringLiteral("/defaults/agent"), agent.toUtf8() + '\n', &writeError)) {
        if (error)
            *error = writeError.isEmpty() ? say(QStringLiteral("Could not replace the file.")) : say(writeError);
        return false;
    }
    return true;
}

bool Backend::applyPointerSpeed(const QString &value, QString *error, QString *warning) {
    double sensitivity = 0;
    if (!parseSensitivity(value, &sensitivity)) {
        if (error)
            *error = say(QStringLiteral("Choose a pointer speed between -1 and 1."));
        return false;
    }
    QByteArray source;
    QFile existing(m_paths.hyprInput);
    if (existing.exists()) {
        if (!existing.open(QIODevice::ReadOnly)) {
            if (error)
                *error = say(QStringLiteral("Could not read the input file."));
            return false;
        }
        source = existing.readAll();
        existing.close();
    }
    const PointerPatch patch = patchPointerSensitivity(source, sensitivity);
    if (patch.check == PointerCheck::OutOfRange) {
        if (error)
            *error = say(QStringLiteral("Choose a pointer speed between -1 and 1."));
        return false;
    }
    if (patch.check == PointerCheck::Ambiguous) {
        if (error)
            *error = say(QStringLiteral("The input file has more than one active sensitivity line."));
        return false;
    }
    QString writeError;
    if (!writeAtomic(m_paths.hyprInput, patch.lua, &writeError)) {
        if (error)
            *error = writeError.isEmpty() ? say(QStringLiteral("Could not replace the file.")) : say(writeError);
        return false;
    }
    const QString formatted = formatSensitivity(sensitivity);
    const CommandResult live = exec(QStringLiteral("hyprctl"),
                                    {QStringLiteral("keyword"), QStringLiteral("input:sensitivity"), formatted}, 8000);
    if ((!live.started || live.code != 0) && warning) {
        const QString detail = failureText(live);
        *warning = detail.isEmpty() ? say(QStringLiteral("Saved. Hyprland did not take the new speed."))
                                    : say(QStringLiteral("Saved. Hyprland did not take the new speed: %1")).arg(detail);
    }
    return true;
}

namespace {

bool jsonEnabled(const QString &output, bool *ok) {
    const QJsonObject object = QJsonDocument::fromJson(output.toUtf8()).object();
    if (!object.contains(QStringLiteral("enabled"))) {
        *ok = false;
        return false;
    }
    *ok = true;
    return object.value(QStringLiteral("enabled")).toBool();
}

} // namespace

void Backend::readAll() {
    const CommandResult version = exec(QStringLiteral("omarchy"), {QStringLiteral("version")}, 8000);
    m_versionKnown = true;
    if (!version.started || version.code != 0 || version.out.trimmed().isEmpty()) {
        m_supported = false;
        m_version.clear();
        emit supportChanged();
        setError(say(QStringLiteral("omarchy was not found.")));
        return;
    }
    m_version = version.out.trimmed();
    m_supported = settingsVersionSupported(m_version);
    emit supportChanged();
    if (!m_supported)
        setError(say(QStringLiteral("This Omarchy version is %1. These pages know 4.5 and 4.6, so they stay read-only.")).arg(m_version));

    auto text = [&](const QStringList &args, int timeout = 8000) {
        return exec(QStringLiteral("omarchy"), args, timeout);
    };
    auto assignIf = [&](const QString &id, const CommandResult &result) {
        if (result.started && result.code == 0)
            put(id, result.out.trimmed());
    };

    const CommandResult theme = text({QStringLiteral("theme"), QStringLiteral("current")});
    if (!theme.started || theme.code != 0) {
        if (m_error.isEmpty())
            setError(failureText(theme).isEmpty()
                         ? say(QStringLiteral("Could not read the theme: %1")).arg(say(QStringLiteral("omarchy was not found.")))
                         : say(QStringLiteral("Could not read the theme: %1")).arg(failureText(theme)));
    } else {
        put(QStringLiteral("theme"), theme.out.trimmed());
    }
    const CommandResult themes = text({QStringLiteral("theme"), QStringLiteral("list")});
    if (themes.started && themes.code == 0) {
        QVariantList list;
        for (const QString &name : themes.out.split(QLatin1Char('\n'), Qt::SkipEmptyParts))
            list.append(choice(name.trimmed(), name.trimmed()));
        m_dynamic.insert(QStringLiteral("theme"), list);
    }
    assignIf(QStringLiteral("background"), text({QStringLiteral("theme"), QStringLiteral("bg"), QStringLiteral("current")}));

    assignIf(QStringLiteral("font"), text({QStringLiteral("font"), QStringLiteral("current")}));
    const CommandResult fonts = text({QStringLiteral("font"), QStringLiteral("list")});
    if (fonts.started && fonts.code == 0) {
        QVariantList list;
        for (const QString &name : fonts.out.split(QLatin1Char('\n'), Qt::SkipEmptyParts))
            list.append(choice(name.trimmed(), name.trimmed()));
        m_dynamic.insert(QStringLiteral("font"), list);
    }
    assignIf(QStringLiteral("cjk"), text({QStringLiteral("font"), QStringLiteral("cjk")}));
    const CommandResult textSize = text({QStringLiteral("display"), QStringLiteral("text"), QStringLiteral("size")});
    if (textSize.started && textSize.code == 0) {
        const TextScale scale = parseTextScale(textSize.out);
        if (scale.ok) {
            m_textPx = scale.px;
            m_textGtk = scale.gtk;
            m_textPt = scale.pt;
            put(QStringLiteral("textSize"), scale.px);
        }
    }

    assignIf(QStringLiteral("barPosition"), text({QStringLiteral("bar"), QStringLiteral("position")}));
    assignIf(QStringLiteral("barBackground"), text({QStringLiteral("bar"), QStringLiteral("background")}));
    const CommandResult barOff = text({QStringLiteral("toggle"), QStringLiteral("enabled"), QStringLiteral("bar-off")});
    if (barOff.started)
        put(QStringLiteral("barVisible"), onOff(barOff.code != 0));
    assignIf(QStringLiteral("clockFormat"), text({QStringLiteral("bar"), QStringLiteral("get"), QStringLiteral("omarchy.clock"), QStringLiteral("format")}));
    const CommandResult vertical = text({QStringLiteral("bar"), QStringLiteral("get"), QStringLiteral("omarchy.clock"), QStringLiteral("verticalFormat")});
    if (vertical.started && vertical.code == 0)
        put(QStringLiteral("clockVertical"), vertical.out);
    const CommandResult percent = text({QStringLiteral("bar"), QStringLiteral("get"), QStringLiteral("omarchy.power"), QStringLiteral("showPercentage")});
    if (percent.started)
        put(QStringLiteral("batteryPercent"), onOff(percent.code == 0 && percent.out.trimmed() == QLatin1String("true")));

    auto hyprFlag = [&](const QString &id, const QString &flag, bool zeroIsOn) {
        const CommandResult result = text({QStringLiteral("hyprland"), QStringLiteral("toggle"), QStringLiteral("enabled"), flag});
        if (result.started)
            put(id, onOff((result.code == 0) == zeroIsOn));
    };
    hyprFlag(QStringLiteral("gaps"), QStringLiteral("window-no-gaps"), false);
    hyprFlag(QStringLiteral("singleRatio"), QStringLiteral("single-window-aspect-ratio"), true);
    hyprFlag(QStringLiteral("animations"), QStringLiteral("no-animations"), false);
    assignIf(QStringLiteral("corners"), text({QStringLiteral("hyprland"), QStringLiteral("corners")}));
    assignIf(QStringLiteral("transparency"), text({QStringLiteral("hyprland"), QStringLiteral("window"), QStringLiteral("transparency")}));
    assignIf(QStringLiteral("layout"), text({QStringLiteral("hyprland"), QStringLiteral("workspace"), QStringLiteral("layout"), QStringLiteral("default")}));

    assignIf(QStringLiteral("dockPosition"), text({QStringLiteral("dock"), QStringLiteral("position")}));
    const CommandResult autohide = text({QStringLiteral("dock"), QStringLiteral("autohide")});
    if (autohide.started && autohide.code == 0)
        put(QStringLiteral("dockAutohide"), autohide.out.trimmed() == QLatin1String("on") ? QStringLiteral("on") : QStringLiteral("off"));
    const CommandResult pins = text({QStringLiteral("dock"), QStringLiteral("pinned")});
    if (pins.started && pins.code == 0)
        put(QStringLiteral("dockPins"), pins.out);

    assignIf(QStringLiteral("scale"), text({QStringLiteral("hyprland"), QStringLiteral("monitor"), QStringLiteral("scaling")}));
    const CommandResult monitors = exec(QStringLiteral("hyprctl"), {QStringLiteral("monitors"), QStringLiteral("-j")}, 8000);
    if (monitors.started && monitors.code == 0)
        m_monitors = parseMonitors(monitors.out.toUtf8());
    else if (m_error.isEmpty())
        setError(say(QStringLiteral("Could not read monitors.")));

    const CommandResult night = text({QStringLiteral("toggle"), QStringLiteral("nightlight"), QStringLiteral("--status")});
    if (night.started && night.code == 0) {
        bool ok = false;
        const bool enabled = jsonEnabled(night.out, &ok);
        if (ok)
            put(QStringLiteral("nightlight"), onOff(enabled));
    }
    const CommandResult idle = text({QStringLiteral("toggle"), QStringLiteral("idle"), QStringLiteral("status")});
    if (idle.started && idle.code == 0) {
        bool ok = false;
        const bool enabled = jsonEnabled(idle.out, &ok);
        if (ok)
            put(QStringLiteral("stayAwake"), onOff(enabled));
    }
    QString idleError;
    const QString source = idleSource(&idleError);
    if (!source.isEmpty()) {
        QFile file(source);
        if (file.open(QIODevice::ReadOnly)) {
            const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object().value(QStringLiteral("idle")).toObject();
            if (object.contains(QStringLiteral("screensaver")))
                put(QStringLiteral("idleScreensaver"), QString::number(object.value(QStringLiteral("screensaver")).toInt()));
            if (object.contains(QStringLiteral("lock")))
                put(QStringLiteral("idleLock"), QString::number(object.value(QStringLiteral("lock")).toInt()));
        }
    }
    {
        QFile config(displayOffConfigPath());
        int seconds = 0;
        if (config.open(QIODevice::ReadOnly))
            seconds = QJsonDocument::fromJson(config.readAll()).object().value(QStringLiteral("seconds")).toInt();
        put(QStringLiteral("displayOff"), QString::number(seconds > 0 ? seconds : 0));
    }
    const CommandResult screensaver = text({QStringLiteral("toggle"), QStringLiteral("enabled"), QStringLiteral("screensaver-off")});
    if (screensaver.started)
        put(QStringLiteral("screensaver"), onOff(screensaver.code != 0));

    const CommandResult keyboard = exec(QStringLiteral("hyprctl"), {QStringLiteral("-j"), QStringLiteral("getoption"), QStringLiteral("input:kb_layout")}, 8000);
    if (keyboard.started && keyboard.code == 0)
        put(QStringLiteral("kbLayout"), parseHyprString(keyboard.out.toUtf8()));
    const CommandResult sensitivity = exec(QStringLiteral("hyprctl"),
                                           {QStringLiteral("-j"), QStringLiteral("getoption"), QStringLiteral("input:sensitivity")}, 8000);
    if (sensitivity.started && sensitivity.code == 0) {
        bool ok = false;
        const double value = parseHyprFloat(sensitivity.out.toUtf8(), &ok);
        if (ok)
            put(QStringLiteral("pointerSpeed"), formatSensitivity(value));
    }
    const CommandResult locale = exec(QStringLiteral("localectl"), {QStringLiteral("status")}, 8000);
    if (locale.started && locale.code == 0) {
        put(QStringLiteral("systemLocale"), parseLocalectl(locale.out, QStringLiteral("System Locale")));
        put(QStringLiteral("consoleKeymap"), parseLocalectl(locale.out, QStringLiteral("VC Keymap")));
        put(QStringLiteral("x11Layout"), parseLocalectl(locale.out, QStringLiteral("X11 Layout")));
    }

    auto device = [&](const QString &kind) {
        const CommandResult found = exec(QStringLiteral("omarchy-hw-%1").arg(kind), {}, 8000);
        const bool hardware = found.started && found.code == 0 && !found.out.trimmed().isEmpty();
        m_present.insert(kind, hardware);
        if (!hardware)
            return;
        const bool disabled = QFileInfo::exists(m_paths.stateDir + QStringLiteral("/toggles/hypr/%1-disabled-name").arg(kind));
        put(kind, onOff(!disabled));
    };
    device(QStringLiteral("touchpad"));
    device(QStringLiteral("touchscreen"));

    assignIf(QStringLiteral("terminal"), text({QStringLiteral("default"), QStringLiteral("terminal")}));
    assignIf(QStringLiteral("browser"), text({QStringLiteral("default"), QStringLiteral("browser")}));
    assignIf(QStringLiteral("editor"), text({QStringLiteral("default"), QStringLiteral("editor")}));
    const CommandResult agent = text({QStringLiteral("default"), QStringLiteral("agent")});
    if (agent.started && agent.code == 0)
        put(QStringLiteral("agent"), agent.out.trimmed());
    const CommandResult dictation = text({QStringLiteral("default"), QStringLiteral("dictation")});
    if (dictation.started && dictation.code == 0)
        put(QStringLiteral("dictation"), dictation.out.trimmed());

    assignIf(QStringLiteral("language"), text({QStringLiteral("language")}));
    const CommandResult languages = text({QStringLiteral("language"), QStringLiteral("list")});
    if (languages.started && languages.code == 0) {
        QVariantList list;
        for (const LanguageChoice &language : parseLanguages(languages.out))
            list.append(choice(language.label, language.code));
        m_dynamic.insert(QStringLiteral("language"), list);
    }
    assignIf(QStringLiteral("sessionLocale"), text({QStringLiteral("language"), QStringLiteral("locale")}));
    assignIf(QStringLiteral("dns"), text({QStringLiteral("dns")}));
    const CommandResult power = text({QStringLiteral("powerprofiles"), QStringLiteral("list"), QStringLiteral("--active-state")});
    if (power.started && power.code == 0)
        put(QStringLiteral("power"), parsePowerProfile(power.out));

    put(QStringLiteral("autoSleep"), onOff(!QFileInfo::exists(m_paths.logindDropIn)));
    put(QStringLiteral("hibernation"), onOff(!QFileInfo::exists(m_paths.sleepDropIn)));
    const QStringList login1 = {QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
                                QStringLiteral("org.freedesktop.login1.Manager")};
    const CommandResult actions = exec(QStringLiteral("busctl"),
                                       QStringList{QStringLiteral("get-property")} + login1
                                           + QStringList{QStringLiteral("IdleAction"), QStringLiteral("HandleSuspendKey"),
                                                         QStringLiteral("HandleLidSwitch")},
                                       4000);
    m_logindActions.clear();
    if (actions.started && actions.code == 0)
        m_logindActions = parseBusctlStrings(actions.out);
    m_sleepAbilities.clear();
    for (const char *method : {"CanSuspend", "CanHibernate", "CanPowerOff"}) {
        const CommandResult can = exec(QStringLiteral("busctl"),
                                       QStringList{QStringLiteral("call")} + login1 + QStringList{QString::fromLatin1(method)}, 4000);
        const QStringList reply = can.started && can.code == 0 ? parseBusctlStrings(can.out) : QStringList();
        if (reply.size() != 1) {
            m_sleepAbilities.clear();
            break;
        }
        m_sleepAbilities.append(reply.first());
    }

    const CommandResult controllers = exec(QStringLiteral("bluetoothctl"), {QStringLiteral("list")}, 4000);
    const bool bluetooth = controllers.started && controllers.out.contains(QStringLiteral("Controller"));
    m_present.insert(QStringLiteral("bluetooth"), bluetooth);
    if (bluetooth) {
        const CommandResult powered = text({QStringLiteral("bluetooth"), QStringLiteral("power"), QStringLiteral("is-on")});
        if (powered.started)
            put(QStringLiteral("bluetooth"), onOff(powered.code == 0));
    }

    const CommandResult silencing = exec(QStringLiteral("omarchy-shell"), {QStringLiteral("notifications"), QStringLiteral("isDnd")}, 8000);
    if (silencing.started && (silencing.out.trimmed() == QLatin1String("on") || silencing.out.trimmed() == QLatin1String("off")))
        put(QStringLiteral("notifications"), silencing.out.trimmed());
    const CommandResult crash = text({QStringLiteral("toggle"), QStringLiteral("enabled"), QStringLiteral("crash-capture-off")});
    if (crash.started)
        put(QStringLiteral("crashCapture"), onOff(crash.code != 0));
    const CommandResult suspend = text({QStringLiteral("toggle"), QStringLiteral("enabled"), QStringLiteral("suspend-off")});
    if (suspend.started)
        put(QStringLiteral("suspendMenu"), onOff(suspend.code != 0));
    if (barOff.started) {
        const CommandResult gaps = text({QStringLiteral("hyprland"), QStringLiteral("toggle"), QStringLiteral("enabled"), QStringLiteral("window-no-gaps")});
        if (gaps.started)
            put(QStringLiteral("fullscreen"), onOff(barOff.code == 0 && gaps.code == 0));
    }
}

void Backend::reread(const QString &id) {
    // A second full pass is a few tenths of a second and keeps every control
    // aligned with the commands, including ones a single write changes together.
    Q_UNUSED(id);
    const QString savedError = m_error;
    const QString savedNotice = m_notice;
    readAll();
    if (!savedNotice.isEmpty() && m_error.isEmpty())
        m_notice = savedNotice;
    else if (!savedError.isEmpty() && m_error.isEmpty())
        m_error = savedError;
    rebuildDerived();
    touch();
    emit messagesChanged();
    emit idleDirtyChanged();
}

bool Backend::applyPlan(const QString &id, const QString &value, bool record) {
    if (m_busy) {
        setError(say(QStringLiteral("Still applying a change.")));
        return false;
    }
    if (m_versionKnown && !m_supported) {
        setError(say(QStringLiteral("This version of OmaPref cannot change settings on Omarchy %1.")).arg(m_version));
        return false;
    }
    const QString previous = m_values.value(id);
    const ApplyPlan plan = planApply(id, value, previous);
    if (!plan.error.isEmpty()) {
        setError(say(plan.error));
        return false;
    }
    if (plan.mode == ApplyMode::Noop)
        return true;

    bumpBusy(true);
    m_error.clear();
    m_notice.clear();
    emit messagesChanged();
    QString error;
    bool ok = true;
    if (plan.mode == ApplyMode::Command) {
        const CommandResult result = exec(plan.program, plan.args, plan.timeoutMs);
        if (!result.started || result.code != 0) {
            ok = false;
            const QString detail = failureText(result);
            error = detail.isEmpty() ? say(QStringLiteral("%1 failed.")).arg(id) : say(QStringLiteral("%1 failed: %2")).arg(id, detail);
        }
    } else if (plan.mode == ApplyMode::Detached) {
        QString program = plan.program;
        if (program == QLatin1String("omarchy-launch-floating-terminal-with-presentation"))
            program = m_paths.launchProgram;
        QString detachedError;
        if (!m_runner->detached(program, plan.args, &detachedError)) {
            ok = false;
            error = say(QStringLiteral("%1 failed: %2")).arg(id, detachedError);
        }
    } else if (plan.mode == ApplyMode::AgentFile) {
        ok = applyAgent(value, &error);
    } else if (plan.mode == ApplyMode::PointerSensitivity) {
        QString warning;
        ok = applyPointerSpeed(value, &error, &warning);
        if (ok && !warning.isEmpty())
            setNotice(warning);
    } else if (plan.mode == ApplyMode::DisplayOff) {
        QString warning;
        ok = applyDisplayOff(value.toInt(), &error, &warning);
        if (ok && !warning.isEmpty())
            setNotice(warning);
    } else if (plan.mode == ApplyMode::Idle) {
        ok = false;
        error = say(QStringLiteral("Unknown setting."));
    }
    bumpBusy(false);
    if (!ok) {
        setError(error);
        return false;
    }
    if (plan.mode == ApplyMode::Detached)
        setNotice(say(QStringLiteral("Confirm it in the terminal window.")));
    if (record && plan.recordUndo) {
        HistoryItem item;
        if (id == QLatin1String("dock.pin") || id == QLatin1String("dock.unpin")) {
            item.id = id == QLatin1String("dock.pin") ? QStringLiteral("dock.unpin") : QStringLiteral("dock.pin");
            item.value = value;
            item.redoId = id;
            item.redoValue = value;
        } else {
            item.id = id;
            item.value = previous;
            item.redoId = id;
            item.redoValue = value;
        }
        m_undo.append(item);
        if (m_undo.size() > 50)
            m_undo.removeFirst();
        m_redo.clear();
        emit historyChanged();
    }
    reread(id);
    return true;
}

void Backend::setChoice(const QString &id, const QString &next) {
    applyPlan(id, next, true);
}

void Backend::setIdle(const QString &screensaver, const QString &lock) {
    if (m_busy) {
        setError(say(QStringLiteral("Still applying a change.")));
        return;
    }
    if (m_versionKnown && !m_supported) {
        setError(say(QStringLiteral("This version of OmaPref cannot change settings on Omarchy %1.")).arg(m_version));
        return;
    }
    bool screensaverOk = false;
    bool lockOk = false;
    const int screensaverSeconds = screensaver.toInt(&screensaverOk);
    const int lockSeconds = lock.toInt(&lockOk);
    if (!screensaverOk || !lockOk) {
        setError(say(QStringLiteral("Enter a whole number of seconds.")));
        return;
    }
    const QString previousScreensaver = m_values.value(QStringLiteral("idleScreensaver"));
    const QString previousLock = m_values.value(QStringLiteral("idleLock"));
    bumpBusy(true);
    QString error;
    QString warning;
    const bool ok = applyIdle(screensaverSeconds, lockSeconds, &error, &warning);
    bumpBusy(false);
    if (!ok) {
        setError(error);
        return;
    }
    if (!warning.isEmpty())
        setNotice(warning);
    HistoryItem item;
    item.id = QStringLiteral("idle");
    item.value = previousScreensaver;
    item.extra = previousLock;
    item.redoId = QStringLiteral("idle");
    item.redoValue = QString::number(screensaverSeconds);
    item.redoExtra = QString::number(lockSeconds);
    m_undo.append(item);
    m_redo.clear();
    emit historyChanged();
    reread(QStringLiteral("idle"));
    m_draftScreensaver = m_values.value(QStringLiteral("idleScreensaver"));
    m_draftLock = m_values.value(QStringLiteral("idleLock"));
    m_draftTouched = true;
    emit idleDirtyChanged();
}

bool Backend::restore(const HistoryItem &item) {
    if (item.id == QLatin1String("idle")) {
        bool screensaverOk = false;
        bool lockOk = false;
        const int screensaver = item.value.toInt(&screensaverOk);
        const int lock = item.extra.toInt(&lockOk);
        if (!screensaverOk || !lockOk)
            return false;
        QString error;
        QString warning;
        bumpBusy(true);
        const bool ok = applyIdle(screensaver, lock, &error, &warning);
        bumpBusy(false);
        if (!ok) {
            setError(error);
            return false;
        }
        reread(QStringLiteral("idle"));
        return true;
    }
    if (item.id == QLatin1String("agent") && item.value.isEmpty()) {
        QFile::remove(m_paths.configDir + QStringLiteral("/defaults/agent"));
        reread(QStringLiteral("agent"));
        return true;
    }
    return applyPlan(item.id, item.value, false);
}

void Backend::undo() {
    if (m_undo.isEmpty() || m_busy)
        return;
    const HistoryItem item = m_undo.last();
    if (!restore(item))
        return;
    m_undo.removeLast();
    HistoryItem forward;
    forward.id = item.redoId;
    forward.value = item.redoValue;
    forward.extra = item.redoExtra;
    forward.redoId = item.id;
    forward.redoValue = item.value;
    forward.redoExtra = item.extra;
    m_redo.append(forward);
    emit historyChanged();
}

void Backend::redo() {
    if (m_redo.isEmpty() || m_busy)
        return;
    const HistoryItem item = m_redo.last();
    if (!restore(item))
        return;
    m_redo.removeLast();
    HistoryItem back;
    back.id = item.redoId;
    back.value = item.redoValue;
    back.extra = item.redoExtra;
    back.redoId = item.id;
    back.redoValue = item.value;
    back.redoExtra = item.extra;
    m_undo.append(back);
    emit historyChanged();
}

void Backend::refresh() {
    if (m_busy)
        return;
    bumpBusy(true);
    m_error.clear();
    m_notice.clear();
    emit messagesChanged();
    readAll();
    rebuildDerived();
    touch();
    emit idleDirtyChanged();
    bumpBusy(false);
}
