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
    const QColor accent=dark?QColor("#b8f477"):QColor("#256b35");
    QPalette palette;
    palette.setColor(QPalette::Window,background);palette.setColor(QPalette::WindowText,text);
    palette.setColor(QPalette::Base,surface);palette.setColor(QPalette::AlternateBase,background);palette.setColor(QPalette::Text,text);
    palette.setColor(QPalette::Button,surface);palette.setColor(QPalette::ButtonText,text);
    palette.setColor(QPalette::Highlight,accent);palette.setColor(QPalette::HighlightedText,dark?QColor("#172214"):QColor("#ffffff"));
    palette.setColor(QPalette::ToolTipBase,surface);palette.setColor(QPalette::ToolTipText,text);
    palette.setColor(QPalette::PlaceholderText,muted);
    palette.setColor(QPalette::Disabled,QPalette::Text,muted);palette.setColor(QPalette::Disabled,QPalette::ButtonText,muted);
    qApp->setPalette(palette);
    auto css=QString("QWidget {background:%1;color:%2;font-size:14px;} QLabel#title {font-size:30px;font-weight:600;} QLabel#muted,QLabel#focusStatus {color:%3;} QLabel#brand {color:%4;font-weight:700;letter-spacing:2px;} QComboBox,QPushButton,QLineEdit,QSpinBox,QPlainTextEdit {background:%5;border:1px solid %6;border-radius:8px;padding:10px;} QPushButton:hover {background:%7;} QPushButton#saveProfile,QPushButton#applyChanges {background:%4;color:%8;font-weight:600;} QPushButton:disabled,QPushButton#saveProfile:disabled,QPushButton#applyChanges:disabled {color:%3;background:%1;} QCheckBox::indicator {width:16px;height:16px;border:1px solid %6;border-radius:3px;background:%5;} QCheckBox::indicator:checked {background:%4;} QSlider::groove:horizontal {height:6px;background:%6;border-radius:3px;} QSlider::handle:horizontal {background:%4;width:18px;margin:-6px 0;border-radius:9px;} QMenu::item:selected,QComboBox QAbstractItemView::item:selected {background:%4;color:%8;}")
        .arg(background.name(),text.name(),muted.name(),accent.name(),surface.name(),border.name(),dark?"#364156":"#e5edf2",dark?"#172214":"#ffffff");
    qApp->setStyleSheet(css);
}
}
