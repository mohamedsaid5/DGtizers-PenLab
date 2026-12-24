// Recovered layout portion of 0x14002a8b0. No replacement window or input code.
#pragma once
#include "v18_visuals.h"

class QComboBox;
class QLineEdit;
class QListWidget;
class QPushButton;
class QScrollArea;
class QVBoxLayout;

namespace penlab18::visuals {

// Supply distinct Qt widgets prepared by the host, with no existing layouts
// or scroll content. Qt reparents them to the page. Offsets name legacy fields.
struct TestPageWidgets {
    QLabel &clock, &connection;                           // local, 0x660
    QComboBox &devices;                                  // 0x638
    QPushButton &rescan, &info, &model;
    QListWidget &tests;                                   // 0x7d8
    QLabel &deviceName, &identification;                  // 0x650, 0x658
    QWidget &canvas;                                      // 0x640
    QLabel &progress;                                     // 0x680
    QPushButton &devicePhoto, &clear, &grid, &metrics, &result, &fullScreen;
    QLabel &taskName, &instruction, &caption, &value, &change; // 7d0, 7e8, 668, 670, 688
    QWidget &graph;                                       // 0x648
    QLabel &row678, &row690, &verdict, &details, &coverage;
    QScrollArea &detailsArea;                             // 0x778
    QLineEdit &serial;                                    // 0x698
    QPushButton &start, &save, &theme, &language;
};

// Call once on a new page, before attaching the host's event handlers.
QVBoxLayout *layoutTestPage(QWidget &page, TestPageWidgets w, Appearance style,
                            const QSettings &settings, const QRect &availableGeometry);
} // namespace penlab18::visuals
