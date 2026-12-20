#pragma once

#include <QStringList>

class Backend;

// Returns the process exit code. `omapref` with no arguments, and `omapref open`,
// never reach this; they open the window.
int runCli(Backend &backend, const QStringList &args);
