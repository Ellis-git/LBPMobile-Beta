#pragma once

#include <QString>
#include <QRegularExpression>

namespace LbppcCrash {

struct Diagnosis {
    QString code;     // GC-01 ... GC-99
    QString key;
    QString reason;   // English reason (with {detail} placeholder unfilled)
    QString step;     // English step
    QString evidence; // the log line that showed it
    QString exitText; // '0x00000003', 'SIGSEGV'
    QString detail;   // captured group 1
    bool found = false;
};

// Reads the given log text and returns a diagnosis (found=false if no unexpected exit).
Diagnosis diagnose(const QString &logText);

// Reads a log file (start+end, like read_log in Python) and diagnoses.
QString readLog(const QString &path);

} // namespace LbppcCrash