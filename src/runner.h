#pragma once

#include <QString>
#include <QStringList>

struct CommandResult {
    int code = 1;
    QString out;
    QString err;
    bool started = false;
};

// One process invocation. Tests substitute a runner that never touches Omarchy.
class Runner {
public:
    virtual ~Runner() = default;
    virtual CommandResult run(const QString &program, const QStringList &args, int timeoutMs) = 0;
    virtual bool detached(const QString &program, const QStringList &args, QString *error) = 0;
};

class ProcessRunner : public Runner {
public:
    CommandResult run(const QString &program, const QStringList &args, int timeoutMs) override;
    bool detached(const QString &program, const QStringList &args, QString *error) override;
};

QString commandKey(const QString &program, const QStringList &args);
