#include "theme.h"
#include <QApplication>
#include <QPalette>
namespace Theme {
void apply(bool dark){
    const QColor background=dark?QColor("#151922"):QColor("#f4f6f8");
    const QColor text=dark?QColor("#e8edf5"):QColor("#1f2937");
    const QColor surface=dark?QColor("#282f3d"):QColor("#ffffff");
    const QColor border=dark?QColor("#414b5e"):QColor("#cbd5e1");
    const QColor muted=dark?QColor("#9da9bb"):QColor("#536275");
    const QColor accent=dark?QColor("#c9bdff"):QColor("#6552cc");
    QPalette palette;
    palette.setColor(QPalette::Window,background);palette.setColor(QPalette::WindowText,text);
    palette.setColor(QPalette::Base,surface);palette.setColor(QPalette::AlternateBase,background);palette.setColor(QPalette::Text,text);
    palette.setColor(QPalette::Button,surface);palette.setColor(QPalette::ButtonText,text);
    palette.setColor(QPalette::Highlight,accent);palette.setColor(QPalette::HighlightedText,dark?QColor("#172214"):QColor("#ffffff"));
    palette.setColor(QPalette::ToolTipBase,surface);palette.setColor(QPalette::ToolTipText,text);
    palette.setColor(QPalette::PlaceholderText,muted);
    palette.setColor(QPalette::Disabled,QPalette::Text,muted);palette.setColor(QPalette::Disabled,QPalette::ButtonText,muted);
    qApp->setPalette(palette);
    auto css=QString(R"(
QWidget {color:%2;font-size:14px;font-family:"Ubuntu","Noto Sans",sans-serif;}
QMainWindow,QWidget#appRoot,QScrollArea {background:%1;}
QLabel {background:transparent;}
QLabel#title {font-size:30px;font-weight:700;}
QLabel#sectionTitle {font-size:20px;font-weight:600;}
QLabel#muted,QLabel#focusStatus,QLabel#statusMessage {color:%3;font-size:13px;}
QLabel#statusMessage {font-size:14px;}
QLabel#brand {font-size:14px;font-weight:700;letter-spacing:2px;}
QLabel#dpiValue {font-size:56px;font-weight:600;padding:24px;}
QFrame#card {background:%5;border:1px solid %6;border-radius:20px;}
QComboBox,QLineEdit,QSpinBox,QPlainTextEdit {background:%5;border:1px solid %6;border-radius:9px;padding:9px 12px;selection-background-color:%4;}
QComboBox {padding-right:25px;min-width:125px;}
QComboBox::drop-down {border:0;width:23px;}
QComboBox QAbstractItemView {background:%5;border:1px solid %6;padding:5px;outline:0;}
QComboBox:focus,QLineEdit:focus,QSpinBox:focus {border:1px solid %4;}
QPushButton {background:%5;border:1px solid %6;border-radius:10px;padding:11px 15px;font-weight:500;}
QPushButton:hover {background:%7;}
QPushButton:focus {border:1px solid %4;}
QPushButton#saveProfile,QPushButton#editorSave {background:%4;color:%8;border:1px solid %4;font-weight:600;}
QPushButton#quietButton {background:transparent;padding:8px;border:0;color:%3;}
QPushButton[navigation="true"] {background:transparent;border:0;text-align:left;padding:10px 16px;font-size:15px;}
QPushButton[navigation="true"]:hover {background:%7;}
QPushButton[navigation="true"]:checked {background:%7;color:%4;font-weight:700;}
QPushButton:disabled,QPushButton#saveProfile:disabled,QPushButton#editorSave:disabled {background:%1;color:%3;border-color:%6;}
QComboBox:disabled,QLineEdit:disabled {color:%3;background:%1;}
QToolButton[mousePin="true"] {background:%4;color:%8;border:2px solid %5;border-radius:9px;font-size:13px;font-weight:700;}
QToolButton[mousePin="true"]:hover,QToolButton[mousePin="true"]:focus {background:%8;color:%4;border:2px solid %4;}
QToolButton[callout="true"] {background:%5;color:%2;border:1px solid %6;border-radius:7px;padding:7px 10px;font-weight:600;}
QToolButton[callout="true"]:hover,QToolButton[callout="true"]:focus {border:1px solid %4;color:%4;}
QToolButton[mousePin="true"]:disabled {background:%6;color:%3;}
QCheckBox {spacing:10px;padding:5px 0;background:transparent;}
QCheckBox::indicator {width:18px;height:18px;border:1px solid %6;border-radius:5px;background:%5;}
QCheckBox::indicator:checked {background:%4;border:1px solid %4;}
QSlider::groove:horizontal {height:6px;background:%6;border-radius:3px;}
QSlider::sub-page:horizontal {background:%4;border-radius:3px;}
QSlider::handle:horizontal {background:%4;border:0;width:18px;margin:-6px 0;border-radius:9px;}
QMenu {background:%5;border:1px solid %6;padding:5px;}
QMenu::item:selected {background:%7;color:%4;}
QScrollBar:vertical {width:8px;background:transparent;margin:3px;}
QScrollBar::handle:vertical {background:%6;border-radius:3px;min-height:35px;}
QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical {height:0;}
)").arg(background.name(),text.name(),muted.name(),accent.name(),surface.name(),border.name(),dark?"#363046":"#ece9fb",dark?"#211a39":"#ffffff");
    qApp->setStyleSheet(css);
}
}
