#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// Pure reading and planning for Omarchy 4.5/4.6 settings. Nothing here starts a
// process or touches the user's files; Backend does that after a plan says yes.

bool settingsVersionSupported(const QString &version);

struct TextScale {
    bool ok = false;
    QString px;
    QString gtk;
    QString pt;
};

TextScale parseTextScale(const QString &output);
QString parsePowerProfile(const QString &output);
QString parseHyprString(const QByteArray &json);
double parseHyprFloat(const QByteArray &json, bool *ok = nullptr);
QString formatSensitivity(double value);
bool parseSensitivity(const QString &text, double *value);

struct MonitorLine {
    QString name;
    int width = 0;
    int height = 0;
    double scale = 1;
    bool focused = false;
};

QList<MonitorLine> parseMonitors(const QByteArray &json);

struct LanguageChoice {
    QString label;
    QString code;
};

QList<LanguageChoice> parseLanguages(const QString &output);
QString parseLocalectl(const QString &text, const QString &label);

// busctl prints one `s "value"` line per string property or reply.
QStringList parseBusctlStrings(const QString &output);

// The always-on drop-ins. `autoSleep` owns the logind file and `hibernation`
// the sleep.conf file; a setting is off while its file exists.
QString powerDropInPath(const QString &id);
QStringList powerDropInLines(const QString &id);
QString powerDropInScript(const QString &id, bool install);

enum class IdleCheck { Ok, NonPositive, LockBeforeScreensaver, NotInteger, BadJson, NoFile };

struct IdlePatch {
    IdleCheck check = IdleCheck::NoFile;
    QByteArray json;
};

// Changes only idle.screensaver and idle.lock. Every other key is kept.
// A lock of 0 turns the idle lock off and keeps the screensaver.
IdlePatch patchIdle(const QByteArray &source, int screensaver, int lock);

enum class PointerCheck { Ok, OutOfRange, Ambiguous };

struct PointerPatch {
    PointerCheck check = PointerCheck::OutOfRange;
    QByteArray lua;
};

// Changes only an active sensitivity line in ~/.config/hypr/input.lua.
// Never touches kb_layout or commented examples.
PointerPatch patchPointerSensitivity(const QByteArray &source, double sensitivity);

enum class ApplyMode { Noop, Command, Detached, Idle, AgentFile, PointerSensitivity, DisplayOff };

struct ApplyPlan {
    ApplyMode mode = ApplyMode::Noop;
    QString program;
    QStringList args;
    QString error;
    bool recordUndo = false;
    int timeoutMs = 20000;
};

// `current` is the last value a read command reported. Toggle-only commands
// refuse to run when that value was never read, so a failed read cannot flip
// the desktop the wrong way.
ApplyPlan planApply(const QString &id, const QString &value, const QString &current);

QStringList knownAgents();
bool agentAllowed(const QString &id);
