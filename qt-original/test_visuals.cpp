// Headless tests. No v18 executable or hardware is required.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "v18_visuals.h"
#include "../gui/penlab18_text.h"
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLabel>
#include <cassert>
#include <iostream>
#include <memory>

using namespace penlab18::visuals;

static void testStyle(QApplication &app)
{
    QTemporaryDir dir;
    assert(dir.isValid());
    QSettings config(dir.filePath("test.ini"), QSettings::IniFormat);
    const auto defaults = readAppearance(config);
    assert(defaults.english && !defaults.dark);

    QStringList blocks;
    for (const auto &item : penlab18::literals)
        if (item.group == "styleBlocks")
            blocks << QString::fromUtf8(item.text.data(), int(item.text.size()));
    assert(blocks.size() == 4);

    for (bool dark : {false, true}) {
        for (bool english : {false, true}) {
            config.setValue("english", english);
            config.setValue("dark", dark);
            auto style = readAppearance(config);
            assert(style.english == english && style.dark == dark);
            applyApplicationStyle(app, style);
            auto expected = blocks[0];
            if (english)
                expected.replace("text-align:right", "text-align:left");
            expected += dark ? (blocks[2] + blocks[1] + blocks[3]) : blocks[1];
            assert(app.styleSheet() == expected);
            assert(app.layoutDirection() == (english ? Qt::LeftToRight : Qt::RightToLeft));
            QWidget desk;
            styleDesk(desk, dark);
            assert(desk.objectName() == "desk");
            assert(desk.styleSheet() == (dark ? "#desk{background:#101b24}" : "#desk{background:#f1f5f6}"));
        }
    }
}

static void checkLabel(const QString &in, bool dark, const QString &expected)
{
    std::unique_ptr<QLabel> label(makeLabel("<b>v18</b>", 19, in, 600, dark));
    assert(!label->parent());
    assert(label->textFormat() == Qt::PlainText);
    assert(label->text() == "<b>v18</b>");
    assert(label->styleSheet() == "background:transparent;color:" + expected + ";font-size:19px;font-weight:600;");
}

static void testCoverage(bool dark)
{
    QBitArray hits(48);
    hits.setBit(0);
    hits.setBit(7);
    hits.setBit(8);
    hits.setBit(20);
    hits.setBit(47);
    QImage image(82, 62, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    drawCoverage(painter, QRectF(1, 1, 80, 60), hits, dark);
    painter.end();
    const QColor green("#2cae97");
    const QColor inactive(dark ? "#354f60" : "#dbe7ea");
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const int u = x - 1, v = y - 1;
            const bool border = u % 10 < 1 || v % 10 < 1 || u % 10 == 9 || v % 10 == 9;
            const auto pixel = image.pixelColor(x, y);
            if (border)
                assert(pixel.alpha() == 0);
            else
                assert(pixel == (hits.testBit((v / 10) * 8 + u / 10) ? green : inactive));
        }
    }
    const auto thumb = coverageThumbnail(hits, dark).toImage();
    assert(thumb.size() == QSize(196, 86));
    assert(thumb.pixelColor(0, 0) == QColor(dark ? "#152630" : "#ffffff"));
    assert(thumb.pixelColor(12, 7) == green);
    assert(thumb.pixelColor(37, 7) == inactive);
    assert(thumb.pixelColor(183, 78) == green);
}

static void testReport()
{
    const auto hits = readReportGrid("1x101");
    assert(hits.size() == 48 && hits.count(true) == 3 && hits[0] && hits[2] && hits[4]);
    assert(readReportGrid(QString(51, '1')).count(true) == 48);
    assert(readReportGrid("").count(true) == 0);
    assert(reportCurve(400, {}).elementCount() == 0);
    assert(reportCurve(400, {1000}).currentPosition() == QPointF(32, 533));
    const auto path = reportCurve(400, {0, 1000, 300});
    assert(path.elementCount() == 3);
    assert(path.elementAt(0).x == 32 && path.elementAt(0).y == 683);
    assert(path.elementAt(1).x == 200 && path.elementAt(1).y == 533);
    assert(path.currentPosition() == QPointF(368, 638));
    QImage page(400, 1000, QImage::Format_ARGB32);
    page.fill(Qt::transparent);
    QPainter painter(&page);
    drawReportCharts(painter, 400, {0, 0}, "1", false);
    painter.end();
    assert(page.pixelColor(24, 524) == QColor("#ebf7f4"));
    assert(page.pixelColor(375, 692) == QColor("#ebf7f4"));
    assert(page.pixelColor(376, 693).alpha() == 0);
    assert(page.pixelColor(200, 683) == QColor("#08796f"));
    assert(page.pixelColor(43, 748) == QColor("#2cae97"));
    assert(page.pixelColor(82, 748) == QColor("#dbe7ea"));
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    testStyle(app);
    checkLabel("#08796f", false, "#08796f");
    checkLabel("#08796f", true, "#67dcc7");
    checkLabel("#067165", true, "#67dcc7");
    checkLabel("#08796F", true, "#eff6fa");
    checkLabel("#4a4a4a", true, "#eff6fa");
    checkLabel("#4b4b4b", true, "#bbcfd9");
    testCoverage(false);
    testCoverage(true);
    testReport();
    std::cout << "Qt " << qVersion() << ": 4 styles, label branches, coverage, thumbnail, report charts OK\n";
}
