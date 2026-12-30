#pragma once
// PenLab desktop adaptation of the Linear DESIGN.md. Keep state colors semantic.
#include <QFontDatabase>
static void installStudioFonts(){
    static bool loaded=false;
    if(loaded)return;
    const QDir dir(assets+"/fonts");
    if(!dir.exists())return;
    for(const auto &f:dir.entryList({"*.ttf","*.otf"},QDir::Files))
        QFontDatabase::addApplicationFont(dir.filePath(f));
    QFont font("Inter");font.setPixelSize(13);
    font.setHintingPreference(QFont::PreferNoHinting);
    QApplication::setFont(font);
    loaded=true;
}
static S studioTheme(){
    S qss=QStringLiteral(R"QSS(
QWidget{font-family:"Inter","Noto Sans Arabic","Segoe UI";font-size:14px;color:@ink;}
QDialog,QMessageBox{background:@bg;}
QFrame#side{background:#151d26;border:none}
QFrame#card{background:@card;border:1px solid @edge;border-radius:12px}
QFrame#selector{background:transparent;border:none}
QFrame#divider{background:#32333c;max-height:1px;min-height:1px;border:0}
QPushButton{font-weight:400;outline:none;background:@card;border:1px solid @stroke;border-radius:7px;padding:0 11px;color:@ink}
QPushButton:hover{background:@hover;border-color:@dim}
QPushButton:pressed,QPushButton:checked{background:@wash;color:@accent;border-color:@accent}
QPushButton:disabled{color:@dim;background:@soft;border-color:@edge}
QPushButton:focus,QLineEdit:focus,QPlainTextEdit:focus,QTextEdit:focus,QSpinBox:focus{border-color:@accent}
QPushButton#primary{min-height:38px;background:#216c73;border:1px solid #216c73;color:white;font-weight:600;padding:0 20px}
QPushButton#primary:hover{background:#185e63}
QPushButton#primary:pressed{background:#134d51}
QPushButton#primary:disabled{background:@edge;border-color:@edge;color:@muted}
QPushButton#nav,QPushButton#chosen{border:none;background:transparent;min-height:36px;border-radius:8px;text-align:@align;color:#d4d4de;padding:0 10px;font-size:13px}
QPushButton#nav:hover,QPushButton#nav:focus{background:#292a33;color:white}
QPushButton#chosen{background:#1f4145;color:#e0fbf6;font-weight:600}
QPushButton#chosen:focus{background:#404364}
QPushButton#scope{padding:0 3px;font-size:12px;font-weight:600;border:1px solid transparent;border-radius:6px;background:transparent;color:@muted}
QPushButton#scope:hover{background:@hover;color:@ink}
QPushButton#scope:checked,QPushButton#accept:checked{background:@wash;color:@accent}
QPushButton#dispute:checked{border-color:@warn;color:@warn}
QPushButton#dispute,QPushButton#accept{font-size:12px;padding:0 4px}
QLineEdit,QComboBox,QSpinBox,QTextBrowser,QPlainTextEdit,QTextEdit{background:@card;selection-background-color:#216c73;selection-color:white;border:1px solid @stroke;border-radius:7px;padding:0 10px;min-height:32px}
QLineEdit:hover{border-color:@dim}
QLineEdit:disabled{background:@soft;color:@muted}
QTextBrowser,QTextEdit,QPlainTextEdit{padding:10px}
QComboBox{combobox-popup:0;}
QComboBox::drop-down{border:none;width:1px}
QComboBox::down-arrow{image:none;width:0;height:0;}
QComboBox QAbstractItemView{outline:0;selection-background-color:@wash;selection-color:@accent;border:1px solid @stroke;border-radius:9px;padding:5px;background:@card;}
QFrame#pickerPopup{border:0;background:transparent}
QMenu{background:@card;color:@ink;border-radius:8px;padding:5px;border:1px solid @edge}
QMenu::item{padding:8px 14px;border-radius:5px} QMenu::item:selected{background:@wash;color:@accent}
QScrollArea,QScrollArea>QWidget>QWidget{border:none;background:transparent}
QScrollBar{background:transparent;border:none}
QScrollBar:vertical{width:10px;margin:3px 2px}
QScrollBar:horizontal{height:10px;margin:2px 3px}
QScrollBar::handle:vertical{background:@thumb;border-radius:3px;min-height:32px}
QScrollBar::handle:horizontal{background:@thumb;border-radius:3px;min-width:32px}
QScrollBar::handle:hover{background:@muted}
QScrollBar::add-line,QScrollBar::sub-line{height:0;width:0;border:none;background:transparent}
QScrollBar::add-page,QScrollBar::sub-page{background:transparent}
QHeaderView::section{background:@soft;color:@muted;padding:8px;border:none;font-weight:600}
QTableView{background:@card;gridline-color:@edge;selection-background-color:@wash;selection-color:@ink}
QListWidget{border:0;background:@card;border-radius:9px;padding:5px;outline:none}
QListWidget::item{border-radius:7px;padding:6px}
QListWidget::item:hover{background:@hover}
QListWidget::item:selected{background:@wash;color:@accent}
QListWidget#tasks::item{padding:0 4px}
QToolTip{padding:6px;border:1px solid @stroke;border-radius:5px;background:@card;color:@ink}
)QSS");
    return qss.replace("@ink",ink()).replace("@bg",bg()).replace("@edge",edge())
        .replace("@card",card()).replace("@accent",teal()).replace("@wash",wash()).replace("@muted",muted())
        .replace("@warn",alert()).replace("@align",ar?"right":"left")
        .replace("@stroke",dark?"#3e3e46":"#d9dae1").replace("@soft",dark?"#202127":"#f7f7fa")
        .replace("@hover",dark?"#2a2b33":"#f0f1f6").replace("@dim",dark?"#80818e":"#9597a6")
        .replace("@thumb",dark?"#4d4e59":"#c3c5ce");
}
