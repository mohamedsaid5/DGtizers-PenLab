// Offscreen layout test using empty standard Qt widgets as identity markers.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "v18_test_page.h"
#include "../gui/penlab18_text.h"
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtWidgets/QApplication>
#include <QtWidgets/QBoxLayout>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <cassert>
#include <iostream>

using namespace penlab18::visuals;
static void checkPage(bool ar, bool dark, int height, int lastTask, int expectedRow)
{
    QApplication::setLayoutDirection(ar ? Qt::RightToLeft : Qt::LeftToRight);
    QWidget page;
    QTemporaryDir dir;
    QSettings settings(dir.filePath("test.ini"), QSettings::IniFormat);
    settings.setValue("lastTask", lastTask);
    const auto label = []() -> QLabel & { return *new QLabel; };
    const auto button = []() -> QPushButton & { return *new QPushButton; };
    TestPageWidgets w {
        label(), label(), *new QComboBox, button(), button(), button(),
        *new QListWidget, label(), label(), *new QWidget, label(),
        button(), button(), button(), button(), button(), button(),
        label(), label(), label(), label(), label(), *new QWidget,
        label(), label(), label(), label(), label(), *new QScrollArea,
        *new QLineEdit, button(), button(), button(), button()
    };
    const QRect screen(50, 50, 1400, height);
    auto *root = layoutTestPage(page, w, {!ar, dark}, settings, screen);
    assert(root->count() == 4 && root->spacing() == 9 && root->stretch(2) == 1);
    assert(root->contentsMargins().left() == (height <= 689 ? 12 : 18));
    assert(root->itemAt(0)->layout()->itemAt(2)->widget() == &w.clock);
    auto *selector = root->itemAt(1)->widget()->layout();
    assert(selector->count() == 5 && selector->contentsMargins() == QMargins(12, 10, 14, 10));
    assert(selector->itemAt(1)->widget() == &w.devices && selector->itemAt(4)->widget() == &w.model);
    assert(w.devices.minimumSize() == QSize(165, 42) && w.devices.layoutDirection() == Qt::LeftToRight);
    auto *body = root->itemAt(2)->layout();
    assert(body->count() == 3 && body->spacing() == 14 && body->itemAt(0)->widget() == &w.tests);
    assert(w.tests.count() == 16 && w.tests.currentRow() == expectedRow && w.tests.width() == 164);
    for (int i = 0; i < w.tests.count(); ++i) {
        auto *item = w.tests.item(i);
        const auto &task = penlab18::tasks.at(i);
        assert(item->text().toUtf8().toStdString() == task.label.get(ar));
        assert(item->toolTip().toUtf8().toStdString() ==
               std::string(task.label.get(ar)) + u8" \u2022 " + std::string(task.hint.get(ar)));
        assert(item->sizeHint() == QSize(120, 34));
    }
    auto *drawing = body->itemAt(1)->widget()->layout();
    assert(drawing->itemAt(1)->widget() == &w.canvas && drawing->spacing() == 12);
    auto *bar = qobject_cast<QHBoxLayout *>(drawing->itemAt(3)->layout());
    assert(bar && bar->count() == 5 && bar->spacing() == 4);
    assert(bar->itemAt(0)->widget() == &w.clear && bar->itemAt(4)->widget() == &w.fullScreen);
    assert(bar->stretch(0) == 9 && bar->stretch(4) == 6 && w.devicePhoto.isHidden());
    auto *side = qobject_cast<QScrollArea *>(body->itemAt(2)->widget());
    assert(side && side->width() == 265 && side->widget()->minimumHeight() == 381);
    auto *rows = side->widget()->layout();
    assert(rows->count() == 11 && rows->itemAt(5)->widget() == &w.graph);
    assert(rows->itemAt(10)->widget() == &w.serial && rows->spacing() == 5);
    assert(w.detailsArea.isHidden() && w.detailsArea.widget()->layout()->itemAt(1)->widget() == &w.coverage);
    assert(root->itemAt(3)->layout()->itemAt(4)->widget() == &w.language);
    assert(!w.start.isEnabled() && !w.save.isEnabled());
    assert(!w.fullScreen.toolTip().isEmpty() && !w.start.text().isEmpty());
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    checkPage(false, false, 689, -1, 0);
    checkPage(false, true, 690, 7, 7);
    checkPage(true, false, 768, 15, 15);
    checkPage(true, true, 640, 55, 15);
    std::cout << "Qt " << qVersion() << ": v18 layout, 16 rows, both directions and task bounds OK\n";
}
