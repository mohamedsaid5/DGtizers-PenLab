#pragma once
#include <QString>
class QWidget;
namespace driver {
// GUI thread. Pass the live USB device's VID:PID, never the catalog suggestion.
void check(QWidget *parent, QString vidpid);
} // namespace driver
