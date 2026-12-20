#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "runner.h"
#include "settings.h"
#include "theme.h"
#include "translator.h"

class MapRunner : public Runner {
public:
    QList<QPair<QString, QStringList>> calls;

    void script(const QString &program, const QStringList &args, int code, const QString &out) {
        CommandResult result;
        result.started = true;
        result.code = code;
        result.out = out;
        m_scripted.insert(commandKey(program, args), result);
    }

    CommandResult run(const QString &program, const QStringList &args, int) override {
        calls.append({program, args});
        const auto found = m_scripted.constFind(commandKey(program, args));
        if (found != m_scripted.cend())
            return found.value();
        if (program == QLatin1String("omarchy") && args == QStringList{QStringLiteral("version")}) {
            CommandResult version;
            version.started = true;
            version.code = 0;
            version.out = QStringLiteral("4.5.0-3");
            return version;
        }
        CommandResult ok;
        ok.started = true;
        ok.code = 0;
        return ok;
    }

    bool detached(const QString &program, const QStringList &args, QString *) override {
        calls.append({program, args});
        return true;
    }

private:
    QHash<QString, CommandResult> m_scripted;
};

class PrefTests : public QObject {
    Q_OBJECT

private slots:
    void versionGate() {
        QVERIFY(settingsVersionSupported(QStringLiteral("4.5.0-3")));
        QVERIFY(settingsVersionSupported(QStringLiteral("4.5")));
        QVERIFY(settingsVersionSupported(QStringLiteral("4.5.1-2")));
        QVERIFY(settingsVersionSupported(QStringLiteral("4.6.0")));
        QVERIFY(settingsVersionSupported(QStringLiteral("4.6.0rc3-1")));
        QVERIFY(!settingsVersionSupported(QStringLiteral("4.7.0")));
        QVERIFY(!settingsVersionSupported(QStringLiteral("4.50")));
        QVERIFY(!settingsVersionSupported(QStringLiteral("14.5.0")));
        QVERIFY(!settingsVersionSupported(QString()));
    }

    void parsesReadouts() {
        const TextScale scale = parseTextScale(QStringLiteral("text size: 10 px\ngtk text-scaling-factor: 0.81820000000000004\nterminal font: 8 pt\n"));
        QVERIFY(scale.ok);
        QCOMPARE(scale.px, QStringLiteral("10"));
        QCOMPARE(scale.pt, QStringLiteral("8"));
        QCOMPARE(parsePowerProfile(QStringLiteral("power-saver\t0\nbalanced\t0\nperformance\t1\n")), QStringLiteral("performance"));
        QCOMPARE(parseHyprString("{\"str\":\"us,dk\"}"), QStringLiteral("us,dk"));
        const auto monitors = parseMonitors("{\"name\":\"nope\"}");
        QCOMPARE(monitors.size(), 0);
        const auto parsed = parseMonitors("[{\"name\":\"DP-1\",\"width\":2560,\"height\":1440,\"scale\":1.5,\"focused\":true}]");
        QCOMPARE(parsed.size(), 1);
        QCOMPARE(parsed.at(0).name, QStringLiteral("DP-1"));
        QCOMPARE(parsed.at(0).width, 2560);
        QVERIFY(parsed.at(0).focused);
        const auto languages = parseLanguages(QStringLiteral("日本語\tja\tJapanese\nDansk\tda\tDanish\n"));
        QCOMPARE(languages.size(), 2);
        QCOMPARE(languages.at(0).code, QStringLiteral("ja"));
        const QString locale = QStringLiteral("System Locale: LANG=en_US.UTF-8\n       VC Keymap: jp106\n      X11 Layout: jp\n");
        QCOMPARE(parseLocalectl(locale, QStringLiteral("System Locale")), QStringLiteral("en_US.UTF-8"));
        QCOMPARE(parseLocalectl(locale, QStringLiteral("VC Keymap")), QStringLiteral("jp106"));
        QCOMPARE(parseLocalectl(locale, QStringLiteral("X11 Layout")), QStringLiteral("jp"));
        bool floatOk = false;
        QCOMPARE(parseHyprFloat(QByteArrayLiteral("{\"option\":\"input:sensitivity\",\"float\":-0.75,\"set\":true}"), &floatOk), -0.75);
        QVERIFY(floatOk);
        QCOMPARE(formatSensitivity(-0.75), QStringLiteral("-0.75"));
        QCOMPARE(formatSensitivity(0.0), QStringLiteral("0"));
        QCOMPARE(formatSensitivity(1.0), QStringLiteral("1"));
    }

    void plansInversionsAndRefusals() {
        QCOMPARE(planApply(QStringLiteral("barVisible"), QStringLiteral("on"), QStringLiteral("off")).args,
                 QStringList({QStringLiteral("toggle"), QStringLiteral("bar"), QStringLiteral("off")}));
        QCOMPARE(planApply(QStringLiteral("gaps"), QStringLiteral("on"), {}).args,
                 QStringList({QStringLiteral("hyprland"), QStringLiteral("toggle"), QStringLiteral("window-no-gaps"), QStringLiteral("off")}));
        QCOMPARE(planApply(QStringLiteral("animations"), QStringLiteral("off"), {}).args,
                 QStringList({QStringLiteral("toggle"), QStringLiteral("animations"), QStringLiteral("off")}));
        QCOMPARE(planApply(QStringLiteral("screensaver"), QStringLiteral("on"), {}).args,
                 QStringList({QStringLiteral("toggle"), QStringLiteral("screensaver-off"), QStringLiteral("off")}));
        const ApplyPlan battery = planApply(QStringLiteral("batteryPercent"), QStringLiteral("on"), {});
        QVERIFY(battery.args.contains(QStringLiteral("--json")));
        QVERIFY(battery.args.contains(QStringLiteral("true")));
        QCOMPARE(planApply(QStringLiteral("textSize"), QStringLiteral("8"), {}).mode, ApplyMode::Noop);
        QVERIFY(!planApply(QStringLiteral("textSize"), QStringLiteral("8"), {}).error.isEmpty());
        QVERIFY(!planApply(QStringLiteral("textSize"), QStringLiteral("21"), {}).error.isEmpty());
        QCOMPARE(planApply(QStringLiteral("textSize"), QStringLiteral("12"), {}).args.last(), QStringLiteral("12"));
        QCOMPARE(planApply(QStringLiteral("dns"), QStringLiteral("Cloudflare"), {}).mode, ApplyMode::Detached);
        QCOMPARE(planApply(QStringLiteral("agent"), QStringLiteral("grok"), {}).mode, ApplyMode::AgentFile);
        QVERIFY(!planApply(QStringLiteral("agent"), QStringLiteral("not-an-agent"), {}).error.isEmpty());
        QCOMPARE(planApply(QStringLiteral("nightlight"), QStringLiteral("on"), QStringLiteral("on")).mode, ApplyMode::Noop);
        QVERIFY(!planApply(QStringLiteral("nightlight"), QStringLiteral("off"), {}).error.isEmpty());
        QCOMPARE(planApply(QStringLiteral("nightlight"), QStringLiteral("off"), QStringLiteral("on")).args,
                 QStringList({QStringLiteral("toggle"), QStringLiteral("nightlight")}));
        QVERIFY(!planApply(QStringLiteral("scale"), QStringLiteral("0.1"), {}).error.isEmpty());
        QCOMPARE(planApply(QStringLiteral("scale"), QStringLiteral("1.25"), {}).args.last(), QStringLiteral("1.25"));
        QVERIFY(!planApply(QStringLiteral("theme"), QStringLiteral("../x"), {}).error.isEmpty());
        QCOMPARE(planApply(QStringLiteral("pointerSpeed"), QStringLiteral("-0.5"), QStringLiteral("0")).mode,
                 ApplyMode::PointerSensitivity);
        QCOMPARE(planApply(QStringLiteral("pointerSpeed"), QStringLiteral("-0.5"), QStringLiteral("-0.5")).mode, ApplyMode::Noop);
        QVERIFY(!planApply(QStringLiteral("pointerSpeed"), QStringLiteral("2"), {}).error.isEmpty());
    }

    void plansPowerDropIns() {
        const ApplyPlan block = planApply(QStringLiteral("autoSleep"), QStringLiteral("off"), QStringLiteral("on"));
        QCOMPARE(block.mode, ApplyMode::Detached);
        QVERIFY(!block.recordUndo);
        QCOMPARE(block.args.size(), 1);
        const QString script = block.args.first();
        QVERIFY(script.startsWith(QStringLiteral("sudo mkdir -p /etc/systemd/logind.conf.d && printf '%s\\n' ")));
        QVERIFY(script.contains(QStringLiteral("'HandleLidSwitchDocked=ignore'")));
        QVERIFY(script.contains(QStringLiteral("| sudo tee /etc/systemd/logind.conf.d/90-ai-server.conf >/dev/null")));
        QVERIFY(script.endsWith(QStringLiteral(" && sudo systemctl reload systemd-logind")));
        QVERIFY(!script.contains(QStringLiteral("restart")));

        const QString allow = planApply(QStringLiteral("autoSleep"), QStringLiteral("on"), QStringLiteral("off")).args.first();
        QCOMPARE(allow, QStringLiteral("sudo rm -f /etc/systemd/logind.conf.d/90-ai-server.conf && sudo systemctl reload systemd-logind"));

        const QString hibernate = planApply(QStringLiteral("hibernation"), QStringLiteral("off"), QStringLiteral("on")).args.first();
        QVERIFY(hibernate.contains(QStringLiteral("| sudo tee /etc/systemd/sleep.conf.d/90-ai-server.conf >/dev/null")));
        QVERIFY(hibernate.contains(QStringLiteral("'AllowSuspend=yes'")));
        QVERIFY(!hibernate.contains(QStringLiteral("systemctl")));
        QCOMPARE(planApply(QStringLiteral("hibernation"), QStringLiteral("on"), QStringLiteral("off")).args.first(),
                 QStringLiteral("sudo rm -f /etc/systemd/sleep.conf.d/90-ai-server.conf"));

        QCOMPARE(planApply(QStringLiteral("autoSleep"), QStringLiteral("off"), QStringLiteral("off")).mode, ApplyMode::Noop);
        QVERIFY(!planApply(QStringLiteral("hibernation"), QStringLiteral("maybe"), QStringLiteral("on")).error.isEmpty());
        for (const QString &id : {QStringLiteral("autoSleep"), QStringLiteral("hibernation")})
            for (const QString &line : powerDropInLines(id))
                QVERIFY(!line.contains(QLatin1Char('\'')));

        QCOMPARE(parseBusctlStrings(QStringLiteral("s \"ignore\"\ns \"suspend\"\ns \"ignore\"\n")),
                 QStringList({QStringLiteral("ignore"), QStringLiteral("suspend"), QStringLiteral("ignore")}));
        QVERIFY(parseBusctlStrings(QStringLiteral("b true")).isEmpty());
    }

    void powerReadsDropInsAndOpensTerminal() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        PrefPaths paths = isolated(dir.path());
        write(paths.logindDropIn, QByteArrayLiteral("[Login]\nIdleAction=ignore\n"));
        MapRunner runner;
        const QStringList login1 = {QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
                                    QStringLiteral("org.freedesktop.login1.Manager")};
        runner.script(QStringLiteral("busctl"),
                      QStringList{QStringLiteral("get-property")} + login1
                          + QStringList{QStringLiteral("IdleAction"), QStringLiteral("HandleSuspendKey"), QStringLiteral("HandleLidSwitch")},
                      0, QStringLiteral("s \"ignore\"\ns \"ignore\"\ns \"ignore\""));
        runner.script(QStringLiteral("busctl"), QStringList{QStringLiteral("call")} + login1 + QStringList{QStringLiteral("CanSuspend")},
                      0, QStringLiteral("s \"yes\""));
        runner.script(QStringLiteral("busctl"), QStringList{QStringLiteral("call")} + login1 + QStringList{QStringLiteral("CanHibernate")},
                      0, QStringLiteral("s \"no\""));
        runner.script(QStringLiteral("busctl"), QStringList{QStringLiteral("call")} + login1 + QStringList{QStringLiteral("CanPowerOff")},
                      0, QStringLiteral("s \"yes\""));
        Backend backend(&runner, paths);
        backend.refresh();
        QCOMPARE(backend.value(QStringLiteral("autoSleep")), QStringLiteral("off"));
        QCOMPARE(backend.value(QStringLiteral("hibernation")), QStringLiteral("on"));
        QCOMPARE(backend.value(QStringLiteral("sleepTriggers")), QStringLiteral("Idle: ignore. Suspend key: ignore. Lid: ignore."));
        QCOMPARE(backend.value(QStringLiteral("sleepAbilities")), QStringLiteral("Suspend: yes. Hibernate: no. Power off: yes."));

        runner.calls.clear();
        backend.setChoice(QStringLiteral("hibernation"), QStringLiteral("off"));
        QVERIFY(backend.error().isEmpty());
        QCOMPARE(runner.calls.first().first, paths.launchProgram);
        QVERIFY(runner.calls.first().second.first().contains(QStringLiteral("sleep.conf.d/90-ai-server.conf")));
        QVERIFY(!backend.canUndo());
        QVERIFY(!QFileInfo::exists(paths.sleepDropIn));
    }

    void pointerSpeedPatchesOnlySensitivity() {
        const QByteArray source = R"(-- sensitivity = 0.35,
hl.config({
  input = {
    -- Setting kb_layout here would block Setup > Keyboard.
    repeat_rate = 40,
    sensitivity = -0.75,
    touchpad = {
      natural_scroll = true,
    },
  },
})
)";
        const PointerPatch bad = patchPointerSensitivity(source, 2.0);
        QCOMPARE(bad.check, PointerCheck::OutOfRange);
        const PointerPatch patched = patchPointerSensitivity(source, 0.25);
        QCOMPARE(patched.check, PointerCheck::Ok);
        const QString text = QString::fromUtf8(patched.lua);
        QVERIFY(text.contains(QStringLiteral("sensitivity = 0.25,")));
        QVERIFY(text.contains(QStringLiteral("-- sensitivity = 0.35,")));
        QVERIFY(text.contains(QStringLiteral("-- Setting kb_layout here would block Setup > Keyboard.")));
        QVERIFY(text.contains(QStringLiteral("repeat_rate = 40,")));
        QVERIFY(!text.contains(QStringLiteral("sensitivity = -0.75")));

        const QByteArray missing = R"(hl.config({
  input = {
    repeat_rate = 40,
  },
})
)";
        const PointerPatch inserted = patchPointerSensitivity(missing, -0.5);
        QCOMPARE(inserted.check, PointerCheck::Ok);
        QVERIFY(QString::fromUtf8(inserted.lua).contains(QStringLiteral("sensitivity = -0.5,")));

        const PointerPatch created = patchPointerSensitivity(QByteArray(), 0);
        QCOMPARE(created.check, PointerCheck::Ok);
        QVERIFY(QString::fromUtf8(created.lua).contains(QStringLiteral("sensitivity = 0,")));
    }

    void pointerSpeedWritesInputFile() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        PrefPaths paths = isolated(dir.path());
        paths.hyprInput = dir.path() + QStringLiteral("/input.lua");
        write(paths.hyprInput, QByteArrayLiteral("hl.config({\n  input = {\n    sensitivity = -0.75,\n  },\n})\n"));
        MapRunner runner;
        Backend backend(&runner, paths);
        backend.setChoice(QStringLiteral("pointerSpeed"), QStringLiteral("0.5"));
        const QString written = QString::fromUtf8(read(paths.hyprInput));
        QVERIFY(written.contains(QStringLiteral("sensitivity = 0.5,")));
        QVERIFY(!written.contains(QStringLiteral("sensitivity = -0.75")));
        bool keyword = false;
        for (const auto &call : runner.calls) {
            if (call.first == QLatin1String("hyprctl") && call.second.size() >= 3
                && call.second.at(0) == QLatin1String("keyword")
                && call.second.at(1) == QLatin1String("input:sensitivity")
                && call.second.at(2) == QLatin1String("0.5"))
                keyword = true;
        }
        QVERIFY(keyword);
    }

    void displayOffWritesPluginAndEnablesIt() {
        QCOMPARE(planApply(QStringLiteral("displayOff"), QStringLiteral("600"), {}).mode, ApplyMode::DisplayOff);
        QCOMPARE(planApply(QStringLiteral("displayOff"), QStringLiteral("0"), {}).mode, ApplyMode::DisplayOff);
        QVERIFY(!planApply(QStringLiteral("displayOff"), QStringLiteral("-1"), {}).error.isEmpty());
        QVERIFY(!planApply(QStringLiteral("displayOff"), QStringLiteral("86401"), {}).error.isEmpty());
        QVERIFY(!planApply(QStringLiteral("displayOff"), QStringLiteral("soon"), {}).error.isEmpty());

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        PrefPaths paths = isolated(dir.path());
        MapRunner runner;
        Backend backend(&runner, paths);
        backend.refresh();
        QCOMPARE(backend.value(QStringLiteral("displayOff")), QStringLiteral("0"));
        backend.setChoice(QStringLiteral("displayOff"), QStringLiteral("600"));
        QVERIFY(backend.error().isEmpty());
        const QString plugin = paths.configDir + QStringLiteral("/plugins/omapref.display-off");
        QCOMPARE(QJsonDocument::fromJson(read(paths.configDir + QStringLiteral("/omapref/display-off.json"))).object().value(QStringLiteral("seconds")).toInt(), 600);
        QVERIFY(read(plugin + QStringLiteral("/manifest.json")).contains("\"omapref.display-off\""));
        QVERIFY(read(plugin + QStringLiteral("/Service.qml")).contains("IdleMonitor"));
        bool enabled = false;
        for (const auto &call : runner.calls)
            if (call.first == QLatin1String("omarchy")
                && call.second == QStringList({QStringLiteral("plugin"), QStringLiteral("enable"), QStringLiteral("omapref.display-off")}))
                enabled = true;
        QVERIFY(enabled);
        QCOMPARE(backend.value(QStringLiteral("displayOff")), QStringLiteral("600"));
        QVERIFY(backend.canUndo());

        backend.undo();
        QCOMPARE(backend.value(QStringLiteral("displayOff")), QStringLiteral("0"));
    }

    void idleKeepsEveryOtherKey() {
        const QByteArray source = R"({
            "version": 1,
            "bar": { "transparent": false, "position": "top" },
            "plugins": [ { "id": "io.example" } ],
            "extra": { "keep": true },
            "idle": { "screensaver": 150, "lock": 300 }
        })";
        const IdlePatch bad = patchIdle(source, 0, 10);
        QCOMPARE(bad.check, IdleCheck::NonPositive);
        QCOMPARE(patchIdle(source, 200, -1).check, IdleCheck::NonPositive);
        const IdlePatch order = patchIdle(source, 400, 200);
        QCOMPARE(order.check, IdleCheck::LockBeforeScreensaver);
        const IdlePatch noLock = patchIdle(source, 300, 0);
        QCOMPARE(noLock.check, IdleCheck::Ok);
        const QJsonObject noLockIdle = QJsonDocument::fromJson(noLock.json).object().value(QStringLiteral("idle")).toObject();
        QCOMPARE(noLockIdle.value(QStringLiteral("screensaver")).toInt(), 300);
        QCOMPARE(noLockIdle.value(QStringLiteral("lock")).toInt(), 0);
        const IdlePatch patched = patchIdle(source, 200, 400);
        QCOMPARE(patched.check, IdleCheck::Ok);
        const QJsonObject root = QJsonDocument::fromJson(patched.json).object();
        QCOMPARE(root.value(QStringLiteral("idle")).toObject().value(QStringLiteral("screensaver")).toInt(), 200);
        QCOMPARE(root.value(QStringLiteral("idle")).toObject().value(QStringLiteral("lock")).toInt(), 400);
        QCOMPARE(root.value(QStringLiteral("bar")).toObject().value(QStringLiteral("transparent")).toBool(), false);
        QCOMPARE(root.value(QStringLiteral("bar")).toObject().value(QStringLiteral("position")).toString(), QStringLiteral("top"));
        QCOMPARE(root.value(QStringLiteral("plugins")).toArray().at(0).toObject().value(QStringLiteral("id")).toString(), QStringLiteral("io.example"));
        QCOMPARE(root.value(QStringLiteral("extra")).toObject().value(QStringLiteral("keep")).toBool(), true);
        QCOMPARE(root.value(QStringLiteral("version")).toInt(), 1);
    }

    void idleWritesUserFileAndLeavesDefaults() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString defaults = dir.path() + QStringLiteral("/defaults.json");
        const QByteArray original = QByteArrayLiteral("{\"version\":1,\"plugins\":[{\"id\":\"keep\"}],\"idle\":{\"screensaver\":150,\"lock\":300}}\n");
        write(defaults, original);
        PrefPaths paths;
        paths.configDir = dir.path() + QStringLiteral("/config");
        paths.stateDir = dir.path() + QStringLiteral("/state");
        paths.shellDefaults = defaults;
        MapRunner runner;
        Backend backend(&runner, paths);
        backend.setIdle(QStringLiteral("0"), QStringLiteral("10"));
        QCOMPARE(read(defaults), original);
        QVERIFY(!QFileInfo::exists(paths.configDir + QStringLiteral("/shell.json")));

        backend.setIdle(QStringLiteral("200"), QStringLiteral("400"));
        QCOMPARE(read(defaults), original);
        const QJsonObject written = QJsonDocument::fromJson(read(paths.configDir + QStringLiteral("/shell.json"))).object();
        QCOMPARE(written.value(QStringLiteral("plugins")).toArray().at(0).toObject().value(QStringLiteral("id")).toString(), QStringLiteral("keep"));
        QCOMPARE(written.value(QStringLiteral("idle")).toObject().value(QStringLiteral("screensaver")).toInt(), 200);
        QCOMPARE(backend.value(QStringLiteral("idleScreensaver")), QStringLiteral("200"));
        QCOMPARE(backend.value(QStringLiteral("idleLock")), QStringLiteral("400"));
    }

    void agentIsSavedNotLaunched() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        PrefPaths paths;
        paths.configDir = dir.path() + QStringLiteral("/config");
        paths.stateDir = dir.path() + QStringLiteral("/state");
        paths.shellDefaults = dir.path() + QStringLiteral("/missing.json");
        MapRunner runner;
        runner.script(QStringLiteral("omarchy"), {QStringLiteral("default"), QStringLiteral("agent")}, 0, QStringLiteral("grok"));
        Backend backend(&runner, paths);
        backend.setChoice(QStringLiteral("agent"), QStringLiteral("nope"));
        QVERIFY(!backend.error().isEmpty());
        QVERIFY(!QFileInfo::exists(paths.configDir + QStringLiteral("/defaults/agent")));

        backend.setChoice(QStringLiteral("agent"), QStringLiteral("grok"));
        QCOMPARE(read(paths.configDir + QStringLiteral("/defaults/agent")), QByteArrayLiteral("grok\n"));
        for (const auto &call : runner.calls)
            QVERIFY(call.second.isEmpty() || call.second.first() != QStringLiteral("default") || call.first != QStringLiteral("omarchy-agent"));
        bool launched = false;
        for (const auto &call : runner.calls)
            if (call.first.contains(QStringLiteral("agent")) && call.first != QStringLiteral("omarchy"))
                launched = true;
        QVERIFY(!launched);
    }

    void nightlightDoesNotToggleWhenAlreadySet() {
        MapRunner runner;
        Backend backend(&runner, isolated({}));
        backend.loadSnapshot({{QStringLiteral("nightlight"), QStringLiteral("on")}});
        backend.setChoice(QStringLiteral("nightlight"), QStringLiteral("on"));
        QCOMPARE(runner.calls.size(), 0);
    }

    void refusesSettingsOutsideSupportedVersions() {
        QTemporaryDir dir;
        MapRunner runner;
        runner.script(QStringLiteral("omarchy"), {QStringLiteral("version")}, 0, QStringLiteral("4.7.0"));
        Backend backend(&runner, isolated(dir.path()));
        backend.refresh();
        QVERIFY(!backend.supported());
        const int before = runner.calls.size();
        backend.setChoice(QStringLiteral("theme"), QStringLiteral("Solitude"));
        QCOMPARE(runner.calls.size(), before);
        QVERIFY(!backend.error().isEmpty());
    }

    void animationsUseTheFriendlyCommand() {
        MapRunner runner;
        runner.script(QStringLiteral("omarchy"),
                      {QStringLiteral("hyprland"), QStringLiteral("toggle"), QStringLiteral("enabled"), QStringLiteral("no-animations")},
                      0, {});
        Backend backend(&runner, isolated({}));
        backend.setChoice(QStringLiteral("animations"), QStringLiteral("off"));
        QCOMPARE(runner.calls.at(0).second,
                 QStringList({QStringLiteral("toggle"), QStringLiteral("animations"), QStringLiteral("off")}));
        QCOMPARE(backend.value(QStringLiteral("animations")), QStringLiteral("off"));
    }

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QStringLiteral("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QStringLiteral("black"));
    }

    void themeReadsAccent() {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath(QStringLiteral("theme"));
        write(dir.path() + QStringLiteral("/theme/colors.toml"), QByteArrayLiteral("accent = \"#112233\"\n"));
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QStringLiteral("#112233"));
        QCOMPARE(theme.accentForeground(), QStringLiteral("white"));
    }

    void themeFollowsHyprlandRounding() {
        QTemporaryDir dir;
        const QString response = dir.filePath(QStringLiteral("response.json"));
        const QString command = dir.filePath(QStringLiteral("hyprctl"));
        write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n");
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        write(response, QByteArrayLiteral("{\"int\":0}"));
        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        write(response, QByteArrayLiteral("{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + QStringLiteral("/language"), dir.path());
        QCOMPARE(translator.language(), QStringLiteral("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        write(dir.path() + QStringLiteral("/language"), QByteArrayLiteral("pt-BR\n"));
        write(dir.path() + QStringLiteral("/pt.json"), QByteArrayLiteral(R"({"Save": "Guardar", "Open": "Abrir"})"));
        write(dir.path() + QStringLiteral("/pt-BR.json"), QByteArrayLiteral(R"({"Save": "Salvar"})"));
        Translator translator(dir.path() + QStringLiteral("/language"), dir.path());
        QCOMPARE(translator.language(), QStringLiteral("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QStringLiteral("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QStringLiteral("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms() {
        QTemporaryDir dir;
        write(dir.path() + QStringLiteral("/language"), QByteArrayLiteral("ru\n"));
        write(dir.path() + QStringLiteral("/en.json"), QByteArrayLiteral(R"({"%n clips": {"one": "%n clip", "other": "%n clips"}})"));
        write(dir.path() + QStringLiteral("/ru.json"),
              QByteArrayLiteral(R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})"));
        Translator translator(dir.path() + QStringLiteral("/language"), dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QStringLiteral("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QStringLiteral("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QStringLiteral("%n клипов"));
        QCOMPARE(Translator::pluralCategory(QStringLiteral("ar"), 11), QStringLiteral("many"));
        QCOMPARE(Translator::pluralCategory(QStringLiteral("ja"), 1), QStringLiteral("other"));
    }

private:
    static PrefPaths isolated(const QString &root) {
        PrefPaths paths;
        paths.configDir = root + QStringLiteral("/config");
        paths.stateDir = root + QStringLiteral("/state");
        paths.shellDefaults = root + QStringLiteral("/defaults.json");
        paths.hyprInput = root + QStringLiteral("/input.lua");
        paths.logindDropIn = root + QStringLiteral("/logind.conf.d/90-ai-server.conf");
        paths.sleepDropIn = root + QStringLiteral("/sleep.conf.d/90-ai-server.conf");
        paths.launchProgram = root + QStringLiteral("/launch");
        return paths;
    }

    static void write(const QString &path, const QByteArray &contents) {
        QFileInfo info(path);
        QDir().mkpath(info.absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(contents), qint64(contents.size()));
    }

    static QByteArray read(const QString &path) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            return {};
        return file.readAll();
    }
};

QTEST_MAIN(PrefTests)
#include "omapref_tests.moc"
