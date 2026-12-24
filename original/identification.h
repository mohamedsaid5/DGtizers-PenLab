// Qt 5. Reconstructed by hand from three PenLab 18 GUI routines.
// Function and member names were assigned for this recovery.
#pragma once
#include <QtCore/QRegularExpression>
#include <QtCore/QString>
#include <QtCore/QStringList>

namespace penlab18 {
// 0x140005210. The PLUS token distinguishes e.g. G960S+ from G960S.
inline QString modelToken(QString value) {
    return value.toUpper().replace(QStringLiteral("+"),QStringLiteral("PLUS"))
          .remove(QRegularExpression(QStringLiteral("[^A-Z0-9]")));
}

struct SerialCandidate {
    QString value;
    QString origin;

    // 0x1400072c0, including the HID priority decision at 0x140007396.
    void offer(QString input, const QString &source) {
        input = input.trimmed();
        if (input.size() < 3 || input.size() > 128 || input.contains('&') ||
            input.contains('/') || input.contains('\\') ||
            input.contains(QRegularExpression(QStringLiteral("[\\x00-\\x1f]"))))
            return;
        static const QStringList rejected{
            "UNKNOWN", "NULL", "NONE", "DEFAULT", "SERIAL", "SERIALNUMBER", "123456789", "0123456789"
        };
        if (rejected.contains(input.toUpper()) ||
            input.contains(QRegularExpression(QStringLiteral("^(0+|[fF]+)$"))))
            return;
        if (value.isEmpty() || source == QStringLiteral("HID")) {
            value = input;
            origin = source;
        }
    }

    // 0x140007940. The meaning of the second argument is not present in the symbols.
    // The caller must decide whether this Windows device instance is eligible.
    void offerUsbInstance(const QString &path, bool eligible) {
        if (eligible && path.startsWith(QStringLiteral("USB\\VID_")))
            offer(path.section('\\', -1), QStringLiteral("USB"));
    }
};
}
