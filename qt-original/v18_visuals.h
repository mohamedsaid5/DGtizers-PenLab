// Editable reconstruction of selected PenLab 18 Qt helpers. See README.md.
#pragma once

#include <QtCore/QBitArray>
#include <QtCore/QJsonArray>
#include <QtCore/QRectF>
#include <QtCore/QString>
#include <QtGui/QPainterPath>
#include <QtGui/QPixmap>

class QApplication;
class QLabel;
class QPainter;
class QSettings;
class QWidget;

namespace penlab18::visuals {

struct Appearance {
    bool english = true;
    bool dark = false;
};

Appearance readAppearance(const QSettings &settings);
QString applicationQss(Appearance appearance);
void applyApplicationStyle(QApplication &application, Appearance appearance);
void styleDesk(QWidget &desk, bool dark);

// The caller owns the resulting unparented label until added to a layout.
QLabel *makeLabel(const QString &text, int pixels, QString color, int weight, bool dark);

constexpr int gridColumns = 8;
constexpr int gridRows = 6;
constexpr int gridSize = gridColumns * gridRows;

// Requires an active painter and at least gridSize entries, as in v18.
void drawCoverage(QPainter &painter, const QRectF &bounds, const QBitArray &hits, bool dark);
QPixmap coverageThumbnail(const QBitArray &hits, bool dark);
QBitArray readReportGrid(const QString &grid);
QPainterPath reportCurve(int pageWidth, const QJsonArray &values);
void drawReportCharts(QPainter &painter, int pageWidth, const QJsonArray &curve,
                      const QString &grid, bool dark);

} // namespace penlab18::visuals
