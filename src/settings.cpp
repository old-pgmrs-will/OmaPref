#include "settings.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace {

bool oneOf(const QString &value, std::initializer_list<const char *> allowed) {
    for (const char *item : allowed)
        if (value == QLatin1String(item))
            return true;
    return false;
}

bool printableToken(const QString &value, int maxLen) {
    if (value.isEmpty() || value.size() > maxLen || value.startsWith(QLatin1Char('-')))
        return false;
    for (const QChar c : value) {
        if (c.unicode() < 0x20 || c.unicode() == 0x7f)
            return false;
    }
    return true;
}

QStringList clockFormats() {
    return {
        QStringLiteral("dddd HH:mm"),
        QStringLiteral("dddd h:mm AP"),
        QStringLiteral("dddd HH:mm:ss"),
        QStringLiteral("dddd h:mm:ss AP"),
        QStringLiteral("HH:mm"),
        QStringLiteral("h:mm AP"),
        QStringLiteral("ddd d MMM HH:mm"),
        QStringLiteral("ddd d MMM h:mm AP"),
        QStringLiteral("d MMMM 'W'ww yyyy"),
        QStringLiteral("yyyy-MM-dd HH:mm"),
    };
}

ApplyPlan command(const QString &program, const QStringList &args, int timeoutMs = 20000) {
    ApplyPlan plan;
    plan.mode = ApplyMode::Command;
    plan.program = program;
    plan.args = args;
    plan.recordUndo = true;
    plan.timeoutMs = timeoutMs;
    return plan;
}

ApplyPlan omarchy(const QStringList &args, int timeoutMs = 20000) {
    return command(QStringLiteral("omarchy"), args, timeoutMs);
}

ApplyPlan refuse(const QString &error) {
    ApplyPlan plan;
    plan.error = error;
    return plan;
}

ApplyPlan noop() {
    ApplyPlan plan;
    plan.mode = ApplyMode::Noop;
    return plan;
}

ApplyPlan needsKnown(const QString &value, const QString &current, const QStringList &args) {
    if (value != QLatin1String("on") && value != QLatin1String("off"))
        return refuse(QStringLiteral("Choose one of the listed values."));
    if (current != QLatin1String("on") && current != QLatin1String("off"))
        return refuse(QStringLiteral("The current value is unknown. Refresh and try again."));
    if (current == value)
        return noop();
    return omarchy(args);
}

} // namespace

bool settingsVersionSupported(const QString &version) {
    static const QRegularExpression pattern(QStringLiteral("^4\\.(?:5|6)(?:\\.|$)"));
    return pattern.match(version.trimmed()).hasMatch();
}

TextScale parseTextScale(const QString &output) {
    TextScale scale;
    static const QRegularExpression px(QStringLiteral("text size:\\s*(\\d+)"));
    static const QRegularExpression gtk(QStringLiteral("text-scaling-factor:\\s*([0-9.]+)"));
    static const QRegularExpression pt(QStringLiteral("terminal font:\\s*(\\d+)"));
    const auto pxMatch = px.match(output);
    const auto gtkMatch = gtk.match(output);
    const auto ptMatch = pt.match(output);
    if (!pxMatch.hasMatch())
        return scale;
    scale.ok = true;
    scale.px = pxMatch.captured(1);
    if (gtkMatch.hasMatch())
        scale.gtk = QString::number(gtkMatch.captured(1).toDouble(), 'g', 4);
    if (ptMatch.hasMatch())
        scale.pt = ptMatch.captured(1);
    return scale;
}

QString parsePowerProfile(const QString &output) {
    const QStringList lines = output.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QStringList parts = line.split(QLatin1Char('\t'));
        if (parts.size() >= 2 && parts.at(1).trimmed() == QLatin1String("1"))
            return parts.at(0).trimmed();
    }
    return {};
}

QString parseHyprString(const QByteArray &json) {
    const QJsonObject object = QJsonDocument::fromJson(json).object();
    return object.value(QStringLiteral("str")).toString();
}

double parseHyprFloat(const QByteArray &json, bool *ok) {
    const QJsonObject object = QJsonDocument::fromJson(json).object();
    if (!object.contains(QStringLiteral("float"))) {
        if (ok)
            *ok = false;
        return 0;
    }
    if (ok)
        *ok = true;
    return object.value(QStringLiteral("float")).toDouble();
}

QString formatSensitivity(double value) {
    QString text = QString::number(value, 'f', 2);
    if (text.contains(QLatin1Char('.'))) {
        while (text.endsWith(QLatin1Char('0')))
            text.chop(1);
        if (text.endsWith(QLatin1Char('.')))
            text.chop(1);
    }
    if (text == QLatin1String("-0"))
        return QStringLiteral("0");
    return text;
}

bool parseSensitivity(const QString &text, double *value) {
    bool ok = false;
    const double parsed = text.trimmed().toDouble(&ok);
    if (!ok || parsed < -1.0 || parsed > 1.0)
        return false;
    if (value)
        *value = parsed;
    return true;
}

PointerPatch patchPointerSensitivity(const QByteArray &source, double sensitivity) {
    PointerPatch patch;
    if (sensitivity < -1.0 || sensitivity > 1.0) {
        patch.check = PointerCheck::OutOfRange;
        return patch;
    }
    const QString formatted = formatSensitivity(sensitivity);
    const bool hadTrailingNewline = source.endsWith('\n');
    QString text = QString::fromUtf8(source);
    if (hadTrailingNewline)
        text.chop(1);
    QStringList lines = text.split(QLatin1Char('\n'));
    static const QRegularExpression activeSens(
        QStringLiteral(R"(^(\s*)sensitivity\s*=\s*[-+]?(?:\d+\.?\d*|\.\d+)\s*,?\s*(--.*)?$)"));
    QList<int> matches;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines.at(i).trimmed().startsWith(QLatin1String("--")))
            continue;
        if (activeSens.match(lines.at(i)).hasMatch())
            matches.append(i);
    }
    if (matches.size() > 1) {
        patch.check = PointerCheck::Ambiguous;
        return patch;
    }
    if (matches.size() == 1) {
        const QRegularExpressionMatch match = activeSens.match(lines.at(matches.at(0)));
        QString line = match.captured(1) + QStringLiteral("sensitivity = ") + formatted + QLatin1Char(',');
        if (!match.captured(2).isEmpty())
            line += QLatin1Char(' ') + match.captured(2);
        lines[matches.at(0)] = line;
        patch.check = PointerCheck::Ok;
        patch.lua = lines.join(QLatin1Char('\n')).toUtf8();
        if (hadTrailingNewline || patch.lua.isEmpty())
            patch.lua.append('\n');
        return patch;
    }

    static const QRegularExpression inputOpen(QStringLiteral(R"(^(\s*)input\s*=\s*\{\s*(--.*)?$)"));
    int insertAt = -1;
    QString indent;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines.at(i).trimmed().startsWith(QLatin1String("--")))
            continue;
        const QRegularExpressionMatch match = inputOpen.match(lines.at(i));
        if (!match.hasMatch())
            continue;
        if (insertAt >= 0) {
            patch.check = PointerCheck::Ambiguous;
            return patch;
        }
        insertAt = i + 1;
        indent = match.captured(1) + QStringLiteral("  ");
    }
    if (insertAt >= 0) {
        lines.insert(insertAt, indent + QStringLiteral("sensitivity = ") + formatted + QLatin1Char(','));
        patch.check = PointerCheck::Ok;
        patch.lua = lines.join(QLatin1Char('\n')).toUtf8();
        if (hadTrailingNewline || patch.lua.isEmpty())
            patch.lua.append('\n');
        return patch;
    }

    QString result = QString::fromUtf8(source);
    if (!result.isEmpty() && !result.endsWith(QLatin1Char('\n')))
        result.append(QLatin1Char('\n'));
    result += QStringLiteral("\nhl.config({\n  input = {\n    sensitivity = %1,\n  },\n})\n").arg(formatted);
    patch.check = PointerCheck::Ok;
    patch.lua = result.toUtf8();
    return patch;
}

QList<MonitorLine> parseMonitors(const QByteArray &json) {
    QList<MonitorLine> lines;
    const QJsonArray array = QJsonDocument::fromJson(json).array();
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        MonitorLine line;
        line.name = object.value(QStringLiteral("name")).toString();
        line.width = object.value(QStringLiteral("width")).toInt();
        line.height = object.value(QStringLiteral("height")).toInt();
        line.scale = object.value(QStringLiteral("scale")).toDouble(1);
        line.focused = object.value(QStringLiteral("focused")).toBool();
        if (!line.name.isEmpty())
            lines.append(line);
    }
    return lines;
}

QList<LanguageChoice> parseLanguages(const QString &output) {
    QList<LanguageChoice> choices;
    const QStringList lines = output.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QStringList parts = line.split(QLatin1Char('\t'));
        if (parts.size() < 2)
            continue;
        LanguageChoice choice;
        choice.label = parts.at(0).trimmed();
        choice.code = parts.at(1).trimmed();
        if (!choice.label.isEmpty() && !choice.code.isEmpty())
            choices.append(choice);
    }
    return choices;
}

QString parseLocalectl(const QString &text, const QString &label) {
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (QString line : lines) {
        line = line.trimmed();
        const QString prefix = label + QStringLiteral(":");
        if (!line.startsWith(prefix))
            continue;
        QString value = line.mid(prefix.size()).trimmed();
        if (value.startsWith(QStringLiteral("LANG=")))
            value = value.mid(5);
        return value;
    }
    return {};
}

QStringList parseBusctlStrings(const QString &output) {
    QStringList values;
    static const QRegularExpression line(QStringLiteral("^s \"([^\"]*)\"$"));
    for (const QString &raw : output.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QRegularExpressionMatch match = line.match(raw.trimmed());
        if (match.hasMatch())
            values.append(match.captured(1));
    }
    return values;
}

QString powerDropInPath(const QString &id) {
    if (id == QLatin1String("autoSleep"))
        return QStringLiteral("/etc/systemd/logind.conf.d/90-ai-server.conf");
    if (id == QLatin1String("hibernation"))
        return QStringLiteral("/etc/systemd/sleep.conf.d/90-ai-server.conf");
    return {};
}

QStringList powerDropInLines(const QString &id) {
    if (id == QLatin1String("autoSleep"))
        return {
            QStringLiteral("# AI server: never sleep or power off on its own."),
            QStringLiteral("[Login]"),
            QStringLiteral("IdleAction=ignore"),
            QStringLiteral("HandleSuspendKey=ignore"),
            QStringLiteral("HandleHibernateKey=ignore"),
            QStringLiteral("HandleLidSwitch=ignore"),
            QStringLiteral("HandleLidSwitchDocked=ignore"),
        };
    if (id == QLatin1String("hibernation"))
        return {
            QStringLiteral("# AI server: allow manual suspend only; no hibernation of any kind."),
            QStringLiteral("[Sleep]"),
            QStringLiteral("AllowSuspend=yes"),
            QStringLiteral("AllowHibernation=no"),
            QStringLiteral("AllowSuspendThenHibernate=no"),
            QStringLiteral("AllowHybridSleep=no"),
        };
    return {};
}

QString powerDropInScript(const QString &id, bool install) {
    const QString path = powerDropInPath(id);
    if (path.isEmpty())
        return {};
    // The floating terminal runs this text with bash. Every piece is a constant
    // above, and the file lines are single-quoted, so they must not hold a quote.
    QString script;
    if (install) {
        QStringList quoted;
        for (const QString &line : powerDropInLines(id))
            quoted.append(QLatin1Char('\'') + line + QLatin1Char('\''));
        script = QStringLiteral("sudo mkdir -p %1 && printf '%s\\n' %2 | sudo tee %3 >/dev/null")
                     .arg(QFileInfo(path).path(), quoted.join(QLatin1Char(' ')), path);
    } else {
        script = QStringLiteral("sudo rm -f %1").arg(path);
    }
    // sleep.conf is read at each sleep; logind only rereads on reload. A restart
    // would end the desktop session.
    if (id == QLatin1String("autoSleep"))
        script += QStringLiteral(" && sudo systemctl reload systemd-logind");
    return script;
}

IdlePatch patchIdle(const QByteArray &source, int screensaver, int lock) {
    IdlePatch patch;
    // lock 0 means no idle lock; Omarchy then runs only the screensaver.
    if (screensaver <= 0 || lock < 0) {
        patch.check = IdleCheck::NonPositive;
        return patch;
    }
    if (lock > 0 && lock < screensaver) {
        patch.check = IdleCheck::LockBeforeScreensaver;
        return patch;
    }
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(source, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        patch.check = IdleCheck::BadJson;
        return patch;
    }
    QJsonObject root = document.object();
    QJsonObject idle = root.value(QStringLiteral("idle")).toObject();
    idle.insert(QStringLiteral("screensaver"), screensaver);
    idle.insert(QStringLiteral("lock"), lock);
    root.insert(QStringLiteral("idle"), idle);
    patch.check = IdleCheck::Ok;
    patch.json = QJsonDocument(root).toJson(QJsonDocument::Indented);
    return patch;
}

QStringList knownAgents() {
    return {
        QStringLiteral("pi"), QStringLiteral("omp"), QStringLiteral("opencode"), QStringLiteral("ori"),
        QStringLiteral("claude"), QStringLiteral("codex"), QStringLiteral("grok"), QStringLiteral("openclaw"),
        QStringLiteral("agy"), QStringLiteral("hermes"), QStringLiteral("copilot"), QStringLiteral("crush"),
        QStringLiteral("cursor-agent"), QStringLiteral("muse"), QStringLiteral("kimi"), QStringLiteral("qwen"),
        QStringLiteral("dsh"), QStringLiteral("mcode"), QStringLiteral("kiro-cli"), QStringLiteral("freebuff"),
        QStringLiteral("kilo"), QStringLiteral("devin"), QStringLiteral("amp"), QStringLiteral("commandcode"),
    };
}

bool agentAllowed(const QString &id) {
    return knownAgents().contains(id);
}

ApplyPlan planApply(const QString &id, const QString &value, const QString &current) {
    if (id == QLatin1String("theme")) {
        if (!printableToken(value, 80) || value.contains(QLatin1Char('/')))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("theme"), QStringLiteral("set"), value}, 120000);
    }
    if (id == QLatin1String("background.next"))
        return omarchy({QStringLiteral("theme"), QStringLiteral("bg"), QStringLiteral("next")}, 60000);
    if (id == QLatin1String("font")) {
        if (!printableToken(value, 80))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("font"), QStringLiteral("set"), value}, 120000);
    }
    if (id == QLatin1String("cjk")) {
        if (!oneOf(value, {"default", "jp", "kr", "sc", "tc", "hk"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("font"), QStringLiteral("cjk"), value});
    }
    if (id == QLatin1String("textSize")) {
        bool ok = false;
        const int size = value.toInt(&ok);
        if (!ok || size < 9 || size > 20)
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("display"), QStringLiteral("text"), QStringLiteral("size"), value}, 120000);
    }
    if (id == QLatin1String("barPosition")) {
        if (!oneOf(value, {"top", "bottom", "left", "right"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("bar"), QStringLiteral("position"), value});
    }
    if (id == QLatin1String("barBackground")) {
        if (!oneOf(value, {"opaque", "glassy", "none"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("bar"), QStringLiteral("background"), value});
    }
    if (id == QLatin1String("barVisible")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        // `omarchy toggle bar on` hides the bar. The flag is bar-off.
        const QString flag = value == QLatin1String("on") ? QStringLiteral("off") : QStringLiteral("on");
        return omarchy({QStringLiteral("toggle"), QStringLiteral("bar"), flag});
    }
    if (id == QLatin1String("clockFormat")) {
        if (!clockFormats().contains(value) && !printableToken(value, 80))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("bar"), QStringLiteral("set"), QStringLiteral("omarchy.clock"),
                        QStringLiteral("format"), value});
    }
    if (id == QLatin1String("clockVertical")) {
        // A format the bar already uses is kept selectable, including the
        // stacked ones whose newlines are the layout.
        if (value.isEmpty() || value.size() > 80 || value.contains(QChar(QChar::Null)))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("bar"), QStringLiteral("set"), QStringLiteral("omarchy.clock"),
                        QStringLiteral("verticalFormat"), value});
    }
    if (id == QLatin1String("batteryPercent")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        // Without --json the bar stores the word as a string, and the widget
        // only treats a boolean true as on.
        return omarchy({QStringLiteral("bar"), QStringLiteral("set"), QStringLiteral("omarchy.power"),
                        QStringLiteral("showPercentage"),
                        value == QLatin1String("on") ? QStringLiteral("true") : QStringLiteral("false"),
                        QStringLiteral("--json")});
    }
    if (id == QLatin1String("gaps")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        // The flag window-no-gaps exists when gaps are off.
        const QString flag = value == QLatin1String("on") ? QStringLiteral("off") : QStringLiteral("on");
        return omarchy({QStringLiteral("hyprland"), QStringLiteral("toggle"), QStringLiteral("window-no-gaps"), flag});
    }
    if (id == QLatin1String("corners")) {
        if (!oneOf(value, {"theme", "sharp", "rounded"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("hyprland"), QStringLiteral("corners"), value});
    }
    if (id == QLatin1String("transparency")) {
        if (!oneOf(value, {"opaque", "transparent", "glassy"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("hyprland"), QStringLiteral("window"), QStringLiteral("transparency"), value}, 120000);
    }
    if (id == QLatin1String("singleRatio")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("hyprland"), QStringLiteral("toggle"),
                        QStringLiteral("single-window-aspect-ratio"), value});
    }
    if (id == QLatin1String("animations")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        // `on` means animations run. The stored flag is the inverse, no-animations.
        return omarchy({QStringLiteral("toggle"), QStringLiteral("animations"), value});
    }
    if (id == QLatin1String("layout")) {
        if (!oneOf(value, {"dwindle", "scrolling", "floating"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("hyprland"), QStringLiteral("workspace"), QStringLiteral("layout"),
                        QStringLiteral("default"), value});
    }
    if (id == QLatin1String("dockPosition")) {
        if (!oneOf(value, {"top", "bottom", "left", "right"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("dock"), QStringLiteral("position"), value});
    }
    if (id == QLatin1String("dockAutohide")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("dock"), QStringLiteral("autohide"), value});
    }
    if (id == QLatin1String("dock.pin") || id == QLatin1String("dock.unpin")) {
        static const QRegularExpression desktopId(QStringLiteral("^[A-Za-z0-9._+-]{1,200}$"));
        if (!desktopId.match(value).hasMatch())
            return refuse(QStringLiteral("Choose one of the listed values."));
        const QString action = id == QLatin1String("dock.pin") ? QStringLiteral("pin") : QStringLiteral("unpin");
        return omarchy({QStringLiteral("dock"), action, value});
    }
    if (id == QLatin1String("scale")) {
        static const QRegularExpression scale(QStringLiteral("^(?:[1-9](?:\\.[0-9]+)?|0\\.[5-9][0-9]*)$"));
        bool ok = false;
        const double number = value.toDouble(&ok);
        if (!ok || !scale.match(value).hasMatch() || number < 0.5 || number > 4.0)
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("hyprland"), QStringLiteral("monitor"), QStringLiteral("scaling"), value});
    }
    if (id == QLatin1String("nightlight")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return needsKnown(value, current, {QStringLiteral("toggle"), QStringLiteral("nightlight")});
    }
    if (id == QLatin1String("stayAwake")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        const QString action = value == QLatin1String("on") ? QStringLiteral("stay-awake") : QStringLiteral("allow-idle");
        return omarchy({QStringLiteral("toggle"), QStringLiteral("idle"), action});
    }
    if (id == QLatin1String("screensaver")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        // screensaver-off is the flag, so turning the feature on removes it.
        const QString flag = value == QLatin1String("on") ? QStringLiteral("off") : QStringLiteral("on");
        return omarchy({QStringLiteral("toggle"), QStringLiteral("screensaver-off"), flag});
    }
    if (id == QLatin1String("displayOff")) {
        bool ok = false;
        const int seconds = value.toInt(&ok);
        if (!ok || seconds < 0 || seconds > 86400)
            return refuse(QStringLiteral("Enter 0 (off) or a whole number of seconds up to 86400."));
        ApplyPlan plan;
        plan.mode = ApplyMode::DisplayOff;
        plan.recordUndo = true;
        return plan;
    }
    if (id == QLatin1String("terminal")) {
        if (!oneOf(value, {"alacritty", "foot", "ghostty", "kitty"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("default"), QStringLiteral("terminal"), value});
    }
    if (id == QLatin1String("browser")) {
        if (!oneOf(value, {"chromium", "chrome", "brave", "brave-origin", "edge", "firefox", "zen"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("default"), QStringLiteral("browser"), value});
    }
    if (id == QLatin1String("editor")) {
        if (!oneOf(value, {"code", "cursor", "zed", "sublime_text", "helix", "vim", "emacs", "nvim"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("default"), QStringLiteral("editor"), value});
    }
    if (id == QLatin1String("agent")) {
        if (!agentAllowed(value))
            return refuse(QStringLiteral("Choose one of the listed values."));
        // `omarchy default agent` installs when needed and then execs the agent.
        // A settings change only writes the same defaults file, and does not launch it.
        ApplyPlan plan;
        plan.mode = ApplyMode::AgentFile;
        plan.recordUndo = true;
        return plan;
    }
    if (id == QLatin1String("dictation")) {
        static const QRegularExpression backend(QStringLiteral("^[a-z0-9][a-z0-9-]{0,40}$"));
        if (!backend.match(value).hasMatch())
            return refuse(QStringLiteral("Choose one of the listed values."));
        ApplyPlan plan;
        plan.mode = ApplyMode::Detached;
        plan.program = QStringLiteral("omarchy-launch-floating-terminal-with-presentation");
        plan.args = {QStringLiteral("omarchy"), QStringLiteral("default"), QStringLiteral("dictation"), value};
        return plan;
    }
    if (id == QLatin1String("language")) {
        static const QRegularExpression code(QStringLiteral("^[a-z]{2,3}(-[A-Za-z]{2})?$"));
        if (!code.match(value).hasMatch())
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("language"), value}, 60000);
    }
    if (id == QLatin1String("dns")) {
        if (!oneOf(value, {"Cloudflare", "Google", "DHCP"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        // DNS writes /etc and needs a password. The terminal asks; this app does not.
        ApplyPlan plan;
        plan.mode = ApplyMode::Detached;
        plan.program = QStringLiteral("omarchy-launch-floating-terminal-with-presentation");
        plan.args = {QStringLiteral("omarchy"), QStringLiteral("dns"), value};
        return plan;
    }
    if (id == QLatin1String("dns.custom")) {
        ApplyPlan plan;
        plan.mode = ApplyMode::Detached;
        plan.program = QStringLiteral("omarchy-launch-floating-terminal-with-presentation");
        plan.args = {QStringLiteral("omarchy"), QStringLiteral("dns"), QStringLiteral("Custom")};
        return plan;
    }
    if (id == QLatin1String("power")) {
        if (!oneOf(value, {"power-saver", "balanced", "performance"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("powerprofiles"), QStringLiteral("set"), QStringLiteral("autodetect"), value});
    }
    if (id == QLatin1String("autoSleep") || id == QLatin1String("hibernation")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        if (current == value)
            return noop();
        // These write /etc and can need a password. The terminal asks; this app does not.
        ApplyPlan plan;
        plan.mode = ApplyMode::Detached;
        plan.program = QStringLiteral("omarchy-launch-floating-terminal-with-presentation");
        plan.args = {powerDropInScript(id, value == QLatin1String("off"))};
        return plan;
    }
    if (id == QLatin1String("bluetooth")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("bluetooth"), QStringLiteral("power"), value});
    }
    if (id == QLatin1String("touchpad") || id == QLatin1String("touchscreen")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("toggle"), id, value});
    }
    if (id == QLatin1String("notifications"))
        return needsKnown(value, current, {QStringLiteral("toggle"), QStringLiteral("notification"), QStringLiteral("silencing")});
    if (id == QLatin1String("crashCapture"))
        return needsKnown(value, current, {QStringLiteral("toggle"), QStringLiteral("crash"), QStringLiteral("capture")});
    if (id == QLatin1String("suspendMenu"))
        return needsKnown(value, current, {QStringLiteral("toggle"), QStringLiteral("suspend")});
    if (id == QLatin1String("fullscreen")) {
        if (!oneOf(value, {"on", "off"}))
            return refuse(QStringLiteral("Choose one of the listed values."));
        return omarchy({QStringLiteral("toggle"), QStringLiteral("fullscreen"), QStringLiteral("desktop"), value});
    }
    if (id == QLatin1String("setup.keyboard")) {
        ApplyPlan plan;
        plan.mode = ApplyMode::Detached;
        plan.program = QStringLiteral("omarchy-launch-floating-terminal-with-presentation");
        plan.args = {QStringLiteral("omarchy"), QStringLiteral("setup"), QStringLiteral("keyboard")};
        return plan;
    }
    if (id == QLatin1String("setup.input")) {
        ApplyPlan plan;
        plan.mode = ApplyMode::Detached;
        plan.program = QStringLiteral("omarchy-launch-floating-terminal-with-presentation");
        plan.args = {QStringLiteral("omarchy"), QStringLiteral("setup"), QStringLiteral("input")};
        return plan;
    }
    if (id == QLatin1String("pointerSpeed")) {
        double sensitivity = 0;
        if (!parseSensitivity(value, &sensitivity))
            return refuse(QStringLiteral("Choose a pointer speed between -1 and 1."));
        double currentValue = 0;
        if (parseSensitivity(current, &currentValue) && qFuzzyCompare(1.0 + currentValue, 1.0 + sensitivity))
            return noop();
        ApplyPlan plan;
        plan.mode = ApplyMode::PointerSensitivity;
        plan.recordUndo = true;
        return plan;
    }
    return refuse(QStringLiteral("Unknown setting."));
}
