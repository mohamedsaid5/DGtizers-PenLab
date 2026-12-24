// C++17 / Qt 5. Hand-reconstructed from the v18 GUI, using its original literals.
// Names, interfaces and helper boundaries here are editorial.
#include "v18_visuals.h"
#include "../gui/penlab18_text.h"

#include <QtCore/QSettings>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLabel>

namespace penlab18::visuals {
namespace {
// Offsets refer to the GUI file, not to either outer container.
template<std::size_t offset>
constexpr View literal()
{
    for (const auto &item : literals)
        if (item.offset == offset)
            return item.text;
    return {};
}

template<std::size_t offset>
QString original()
{
    constexpr View text = literal<offset>();
    static_assert(!text.empty(), "Missing v18 literal");
    return QString::fromUtf8(text.data(), static_cast<int>(text.size()));
}
} // namespace

// 0x140003720. The original used globals 0x1400730b9 and 0x1400730b8.
Appearance readAppearance(const QSettings &settings)
{
    return {settings.value(original<369552>(), true).toBool(),
            settings.value(original<369560>(), false).toBool()};
}

// 0x140058130, 0x140057ff8, 0x140058194. Keep the cascade in the original order.
QString applicationQss(Appearance appearance)
{
    QString qss = original<394824>();
    if (appearance.english)
        qss.replace(original<396519>(), original<396503>(), Qt::CaseSensitive);
    if (appearance.dark)
        qss.append(original<397040>());
    qss.append(original<396536>());
    if (appearance.dark)
        qss.append(original<397640>());
    return qss;
}

// 0x14005802c–0x140058047.
void applyApplicationStyle(QApplication &application, Appearance appearance)
{
    const QString qss = applicationQss(appearance);
    application.setLayoutDirection(appearance.english ? Qt::LeftToRight : Qt::RightToLeft);
    application.setStyleSheet(qss);
}

// 0x140058055–0x14005809f.
void styleDesk(QWidget &desk, bool dark)
{
    desk.setObjectName(original<398158>());
    desk.setStyleSheet(dark ? original<394600>() : original<394626>());
}

// 0x1400055c0, including the branch at 0x1400057a8 and comparison at 0x140001f20.
QLabel *makeLabel(const QString &text, int pixels, QString color, int weight, bool dark)
{
    if (dark) {
        if (color == original<371632>() || color == original<371640>())
            color = original<371608>();
        else
            color = QColor(color).lightness() > 74 ? original<371616>() : original<371624>();
    }
    auto *label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    label->setStyleSheet(original<371648>().arg(color).arg(pixels).arg(weight));
    return label;
}

// 0x140001a00. A true bit marks a covered cell. No scaling or clipping is added here.
void drawCoverage(QPainter &painter, const QRectF &bounds, const QBitArray &hits, bool dark)
{
    Q_ASSERT(painter.isActive());
    Q_ASSERT(hits.size() >= gridSize);
    const qreal width = bounds.width() * 0.125;
    const qreal height = bounds.height() / 6.0;
    const QColor active(original<360656>());
    const QColor inactive(dark && painter.device()->devType() != QInternal::Printer
                          ? original<360640>() : original<360648>());
    for (int i = 0; i < gridSize; ++i) {
        const QRectF cell((i % gridColumns) * width + bounds.x() + 1.0,
                          (i / gridColumns) * height + bounds.y() + 1.0,
                          width - 2.0, height - 2.0);
        painter.fillRect(cell, hits.testBit(i) ? active : inactive);
    }
}

// End of 0x1400163f0. Caller can pass this pixmap to the existing QLabel::setPixmap.
QPixmap coverageThumbnail(const QBitArray &hits, bool dark)
{
    QPixmap pixmap(196, 86);
    pixmap.fill(dark ? QColor(original<385341>()) : QColor(Qt::white));
    QPainter painter(&pixmap);
    drawCoverage(painter, QRectF(pixmap.rect()), hits, dark);
    painter.end();
    return pixmap;
}

// Chart block from 0x14000e470. The stored grid contains ASCII '1' for covered cells.
QBitArray readReportGrid(const QString &grid)
{
    QBitArray hits(gridSize, false);
    for (int i = 0; i < qMin(gridSize, grid.size()); ++i)
        hits.setBit(i, grid.at(i) == QLatin1Char('1'));
    return hits;
}

// Report page coordinates only. This is NOT a tablet input calibration formula.
QPainterPath reportCurve(int pageWidth, const QJsonArray &values)
{
    QPainterPath path;
    const int denominator = qMax(1, values.size() - 1);
    for (int i = 0; i < values.size(); ++i) {
        const QPointF point((double(pageWidth) - 64.0) * i / denominator + 32.0,
                            683.0 - values.at(i).toInt() * 0.15);
        if (i == 0)
            path.moveTo(point);
        else
            path.lineTo(point);
    }
    return path;
}

void drawReportCharts(QPainter &painter, int pageWidth, const QJsonArray &curve,
                      const QString &grid, bool dark)
{
    painter.fillRect(QRect(24, 524, pageWidth - 48, 169), QColor(original<402948>()));
    // 0x140057547 initializes 0x140073040 from the literal at 0x14005cdb0.
    painter.setPen(QPen(QColor(original<371632>()), 3.0, Qt::SolidLine, Qt::SquareCap, Qt::BevelJoin));
    painter.drawPath(reportCurve(pageWidth, curve));
    drawCoverage(painter, QRectF(24.0, 728.0, 310.0, 240.0), readReportGrid(grid), dark);
}

} // namespace penlab18::visuals
