#include "runner.h"

#include <QProcess>

QString commandKey(const QString &program, const QStringList &args) {
    return program + QLatin1Char('\n') + args.join(QLatin1Char('\n'));
}

CommandResult ProcessRunner::run(const QString &program, const QStringList &args, int timeoutMs) {
    CommandResult result;
    QProcess process;
    process.setProcessChannelMode(QProcess::SeparateChannels);
    process.start(program, args);
    if (!process.waitForStarted(5000)) {
        result.err = QStringLiteral("could not start %1").arg(program);
        return result;
    }
    result.started = true;
    if (!process.waitForFinished(timeoutMs)) {
        process.kill();
        process.waitForFinished(2000);
        result.code = 124;
        result.out = QString::fromUtf8(process.readAllStandardOutput());
        result.err = QStringLiteral("timed out");
        return result;
    }
    result.code = process.exitCode();
    result.out = QString::fromUtf8(process.readAllStandardOutput());
    result.err = QString::fromUtf8(process.readAllStandardError()).trimmed();
    while (result.out.endsWith(QLatin1Char('\n')) || result.out.endsWith(QLatin1Char('\r')))
        result.out.chop(1);
    return result;
}

bool ProcessRunner::detached(const QString &program, const QStringList &args, QString *error) {
    if (QProcess::startDetached(program, args))
        return true;
    if (error)
        *error = QStringLiteral("could not start %1").arg(program);
    return false;
}
