#include "v18_test_page.h"
#include "../gui/penlab18_text.h"
#include <QtCore/QSettings>
#include <QtWidgets/QBoxLayout>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>

namespace penlab18::visuals {
namespace {
QString utf8(View s) { return QString::fromUtf8(s.data(), int(s.size())); }

// 0x140005940, 0x140005a00
QFrame *card()
{
    auto *frame = new QFrame;
    frame->setObjectName(QStringLiteral("card"));
    return frame;
}

QVBoxLayout *column(QWidget *parent, int padding)
{
    auto *layout = new QVBoxLayout(parent);
    layout->setContentsMargins(padding, padding, padding, padding);
    layout->setSpacing(12);
    return layout;
}
} // namespace

QVBoxLayout *layoutTestPage(QWidget &page, TestPageWidgets w, Appearance style,
                            const QSettings &settings, const QRect &availableGeometry)
{
    Q_ASSERT(!page.layout() && w.tests.count() == 0 && !w.detailsArea.widget());
    const bool ar = !style.english;
    auto text = [ar](View context, View en) { return utf8(lookup(context, en, ar)); };

    // 0x14002bfb2: the comparison uses bottom - top, not QRect::height().
    auto *root = column(&page, availableGeometry.bottom() - availableGeometry.top() <= 688 ? 12 : 18);
    root->setSpacing(9);
    auto *heading = new QHBoxLayout;
    heading->addWidget(makeLabel(text("Navigation", "Tablet test"), 22, "#182b33", 700, style.dark));
    heading->addStretch();
    heading->addWidget(&w.clock);
    heading->addSpacing(6);
    heading->addWidget(&w.connection);
    root->addLayout(heading);

    // 0x14002c1fa–0x14002c67d
    auto *selector = card();
    auto *devices = new QHBoxLayout(selector);
    devices->setContentsMargins(12, 10, 14, 10);
    // Arabic here differs from the generic "Device" translation (0x140060d8b).
    devices->addWidget(makeLabel(ar ? QStringLiteral("\u0627\u0644\u062c\u0647\u0627\u0632 \u0627\u0644\u0645\u062a\u0635\u0644")
                                   : QStringLiteral("Device"), 13, "#21313A", 400, style.dark));
    w.devices.setLayoutDirection(Qt::LeftToRight);
    w.devices.setMinimumWidth(165);
    w.devices.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    w.devices.setMinimumHeight(42);
    devices->addWidget(&w.devices, 1);
    w.rescan.setToolTip(text("Navigation", "Rescan"));
    w.info.setText(text("Navigation", "Info"));
    w.model.setText(text("Navigation", "Model"));
    devices->addWidget(&w.rescan);
    devices->addWidget(&w.info);
    devices->addWidget(&w.model);
    root->addWidget(selector);

    auto *body = new QHBoxLayout;
    body->setSpacing(14);
    auto *center = card();
    auto *side = card();
    auto *scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setFixedWidth(265);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(side);
    scroll->setStyleSheet("QScrollArea{background:transparent;}");
    side->setMinimumHeight(381);

    // 0x14002ce28–0x14002d190. Qt::ToolTipRole=3, Qt::SizeHintRole=13.
    w.tests.setObjectName("tasks");
    w.tests.setFixedWidth(164);
    w.tests.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    w.tests.setTextElideMode(Qt::ElideRight);
    w.tests.setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    for (const auto &test : tasks) {
        const QString title = utf8(test.label.get(ar));
        auto *item = new QListWidgetItem(title, &w.tests);
        item->setToolTip(title + QStringLiteral(" \u2022 ") + utf8(test.hint.get(ar)));
        item->setSizeHint(QSize(120, 34));
    }
    w.tests.setCurrentRow(qBound(0, settings.value("lastTask", 0).toInt(), w.tests.count() - 1));
    body->addWidget(&w.tests);
    body->addWidget(center, 1);
    body->addWidget(scroll);
    root->addLayout(body, 1);

    // 0x14002d3a9–0x14002de9f
    auto *drawing = column(center, 12);
    w.deviceName.setAlignment((ar ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignAbsolute | Qt::AlignVCenter);
    w.value.setLayoutDirection(Qt::LeftToRight);
    w.value.setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    w.change.setLayoutDirection(Qt::LeftToRight);
    w.deviceName.setWordWrap(true);
    w.deviceName.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *identity = new QHBoxLayout;
    identity->addWidget(&w.deviceName, 1);
    identity->addWidget(&w.identification);
    drawing->addLayout(identity);
    drawing->addWidget(&w.canvas, 1);
    w.progress.setWordWrap(true);
    w.progress.setFixedHeight(40);
    drawing->addWidget(&w.progress);

    auto *controls = new QHBoxLayout;
    w.devicePhoto.setParent(center);
    w.devicePhoto.hide(); // 0x14002d510: not inserted in this row.
    w.clear.setText(text("Navigation", "Clear"));
    w.grid.setText(text("Tests", "Full grid"));
    w.metrics.setText(text("Results", "Metrics"));
    w.result.setText(text("Tests", "Result"));
    w.fullScreen.setIconSize(QSize(22, 22));
    w.fullScreen.setToolTip(text("Tests", u8"Full screen \u2022 F11"));
    controls->setSpacing(4);
    for (auto *button : {&w.devicePhoto, &w.clear, &w.grid, &w.metrics, &w.result, &w.fullScreen}) {
        button->setStyleSheet("padding:0px 3px;font-size:13px;");
        button->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        if (button != &w.devicePhoto)
            controls->addWidget(button, button == &w.fullScreen ? 6 : 9);
    }
    drawing->addLayout(controls);

    // 0x14002dea1–0x14002e22f
    auto *readings = column(side, 14);
    readings->setSpacing(5);
    readings->addWidget(&w.taskName);
    w.instruction.setWordWrap(true);
    readings->addWidget(&w.instruction);
    readings->addWidget(&w.caption);
    readings->addWidget(&w.value);
    readings->addWidget(&w.change);
    w.graph.setMinimumHeight(60);
    w.graph.setMaximumHeight(136);
    readings->addWidget(&w.graph, 1);
    readings->addWidget(&w.row678);
    w.row690.setMinimumHeight(61);
    w.row690.setWordWrap(true);
    readings->addWidget(&w.row690);
    readings->addWidget(&w.verdict);
    auto *detailContent = new QWidget;
    auto *detailLayout = column(detailContent, 3);
    w.details.setWordWrap(true);
    detailLayout->addWidget(&w.details);
    detailLayout->addWidget(&w.coverage);
    detailLayout->addStretch();
    w.detailsArea.setWidgetResizable(true);
    w.detailsArea.setFrameShape(QFrame::NoFrame);
    w.detailsArea.setWidget(detailContent);
    readings->addWidget(&w.detailsArea, 2);
    w.detailsArea.hide();
    w.serial.setPlaceholderText(text("Tests", "Serial unavailable"));
    w.serial.setMinimumHeight(34);
    readings->addWidget(&w.serial);

    auto *footer = new QHBoxLayout;
    w.start.setObjectName("primary");
    w.start.setText(text("Device", "Start test"));
    w.save.setText(text("Navigation", "Save report"));
    w.theme.setText(text("Tests", style.dark ? "Light" : "Dark"));
    w.language.setText(ar ? QStringLiteral("English") : QStringLiteral("\u0627\u0644\u0639\u0631\u0628\u064a\u0629"));
    footer->addWidget(&w.start);
    footer->addWidget(&w.save);
    footer->addStretch();
    footer->addWidget(&w.theme);
    footer->addWidget(&w.language);
    root->addLayout(footer);
    w.start.setEnabled(false);
    w.save.setEnabled(false);
    return root;
}
} // namespace penlab18::visuals
