#pragma once

#include "runner.h"
#include "settings.h"

#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

struct PrefPaths {
    QString configDir;
    QString stateDir;
    QString shellDefaults;
    QString hyprInput;
    QString logindDropIn;
    QString sleepDropIn;
    QString launchProgram = QStringLiteral("omarchy-launch-floating-terminal-with-presentation");
};

PrefPaths defaultPrefPaths();

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(int stamp READ stamp NOTIFY stampChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool supported READ supported NOTIFY supportChanged)
    Q_PROPERTY(QString version READ version NOTIFY supportChanged)
    Q_PROPERTY(QString error READ error NOTIFY messagesChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY messagesChanged)
    Q_PROPERTY(QString page READ page WRITE setPage NOTIFY pageChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(bool idleDirty READ idleDirty NOTIFY idleDirtyChanged)
    Q_PROPERTY(bool typing READ typing NOTIFY typingChanged)

public:
    explicit Backend(Runner *runner = nullptr, const PrefPaths &paths = {}, QObject *parent = nullptr);

    int stamp() const { return m_stamp; }
    bool busy() const { return m_busy; }
    bool supported() const { return m_supported; }
    QString version() const { return m_version; }
    QString error() const { return m_error; }
    QString notice() const { return m_notice; }
    QString page() const { return m_page; }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    bool idleDirty() const;
    bool typing() const { return m_typing; }

    void setPage(const QString &page);
    Q_INVOKABLE QString value(const QString &id) const;
    Q_INVOKABLE QVariantList options(const QString &id) const;
    Q_INVOKABLE bool present(const QString &id) const;
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setChoice(const QString &id, const QString &value);
    Q_INVOKABLE void setIdle(const QString &screensaver, const QString &lock);
    Q_INVOKABLE void setIdleDraft(const QString &screensaver, const QString &lock);
    Q_INVOKABLE void setTyping(bool typing);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void retranslate();

    // Used by the offscreen screenshot and by tests. Not exposed to QML.
    void loadSnapshot(const QVariantMap &values, const QVariantMap &present = {});
    bool loadSnapshotFile(const QString &path, QString *error = nullptr);

signals:
    void stampChanged();
    void busyChanged();
    void supportChanged();
    void messagesChanged();
    void pageChanged();
    void historyChanged();
    void idleDirtyChanged();
    void typingChanged();

private:
    struct HistoryItem {
        QString id;
        QString value;
        QString extra;
        QString redoId;
        QString redoValue;
        QString redoExtra;
    };

    QString say(const QString &english) const;
    void setError(const QString &error);
    void setNotice(const QString &notice);
    void touch();
    void bumpBusy(bool busy);
    CommandResult exec(const QString &program, const QStringList &args, int timeoutMs);
    void readAll();
    void reread(const QString &id);
    void put(const QString &id, const QString &value);
    void putLines(const QString &id, const QString &text);
    QVariantList fixedOptions(const QString &id) const;
    void rebuildDerived();
    QString idleSource(QString *error) const;
    bool applyIdle(int screensaver, int lock, QString *error, QString *warning);
    QString displayOffConfigPath() const;
    bool applyDisplayOff(int seconds, QString *error, QString *warning);
    bool applyAgent(const QString &agent, QString *error);
    bool applyPointerSpeed(const QString &value, QString *error, QString *warning);
    bool applyPlan(const QString &id, const QString &value, bool record);
    bool restore(const HistoryItem &item);

    Runner *m_runner = nullptr;
    ProcessRunner m_ownedRunner;
    PrefPaths m_paths;
    bool m_busy = false;
    bool m_supported = true;
    bool m_versionKnown = false;
    QString m_version;
    QString m_error;
    QString m_notice;
    QString m_page = QStringLiteral("appearance");
    int m_stamp = 0;
    bool m_typing = false;
    bool m_draftTouched = false;
    QString m_draftScreensaver;
    QString m_draftLock;
    QString m_textPx;
    QString m_textGtk;
    QString m_textPt;
    QList<MonitorLine> m_monitors;
    QStringList m_logindActions;
    QStringList m_sleepAbilities;
    QHash<QString, QString> m_values;
    QHash<QString, QVariantList> m_dynamic;
    QHash<QString, bool> m_present;
    QList<HistoryItem> m_undo;
    QList<HistoryItem> m_redo;
};
