#include "shortcut.h"
#include <QKeySequence>
#include <QMap>
#include <linux/input-event-codes.h>
namespace Shortcut {
static QMap<int,int> table(){
    QMap<int,int> t;
    const QVector<int> letters{KEY_A,KEY_B,KEY_C,KEY_D,KEY_E,KEY_F,KEY_G,KEY_H,KEY_I,KEY_J,KEY_K,KEY_L,KEY_M,KEY_N,KEY_O,KEY_P,KEY_Q,KEY_R,KEY_S,KEY_T,KEY_U,KEY_V,KEY_W,KEY_X,KEY_Y,KEY_Z};
    for(int i=0;i<26;++i)t.insert(Qt::Key_A+i,letters[i]);
    const QVector<int> digits{KEY_0,KEY_1,KEY_2,KEY_3,KEY_4,KEY_5,KEY_6,KEY_7,KEY_8,KEY_9};
    for(int i=0;i<10;++i)t.insert(Qt::Key_0+i,digits[i]);
    const QVector<int> function{KEY_F1,KEY_F2,KEY_F3,KEY_F4,KEY_F5,KEY_F6,KEY_F7,KEY_F8,KEY_F9,KEY_F10,KEY_F11,KEY_F12};
    for(int i=0;i<12;++i)t.insert(Qt::Key_F1+i,function[i]);
    for(const auto &pair:QVector<QPair<int,int>>{{Qt::Key_Print,KEY_SYSRQ},{Qt::Key_Left,KEY_LEFT},{Qt::Key_Right,KEY_RIGHT},{Qt::Key_Up,KEY_UP},{Qt::Key_Down,KEY_DOWN},{Qt::Key_Home,KEY_HOME},{Qt::Key_End,KEY_END},{Qt::Key_PageUp,KEY_PAGEUP},{Qt::Key_PageDown,KEY_PAGEDOWN},{Qt::Key_Insert,KEY_INSERT},{Qt::Key_Delete,KEY_DELETE},{Qt::Key_Backspace,KEY_BACKSPACE},{Qt::Key_Tab,KEY_TAB},{Qt::Key_Space,KEY_SPACE},{Qt::Key_Return,KEY_ENTER},{Qt::Key_Enter,KEY_ENTER},{Qt::Key_Escape,KEY_ESC}})t.insert(pair.first,pair.second);
    return t;
}
bool isModifier(int key){return key==KEY_LEFTCTRL || key==KEY_LEFTALT || key==KEY_LEFTSHIFT || key==KEY_LEFTMETA;}
QVector<int> supportedKeys(){
    QVector<int> result{KEY_LEFTCTRL,KEY_LEFTALT,KEY_LEFTSHIFT,KEY_LEFTMETA};
    const auto t=table();for(int key:t)if(!result.contains(key))result.append(key);return result;
}
QString name(int key){
    if(key==KEY_LEFTCTRL)return "Ctrl";if(key==KEY_LEFTALT)return "Alt";if(key==KEY_LEFTSHIFT)return "Shift";if(key==KEY_LEFTMETA)return "Meta";
    if(key==BTN_SIDE)return "Back";if(key==BTN_EXTRA)return "Forward";if(key==BTN_MIDDLE)return "Middle click";
    if(key==KEY_VOLUMEUP)return "Volume up";if(key==KEY_VOLUMEDOWN)return "Volume down";if(key==KEY_PLAYPAUSE)return "Play / Pause";
    const auto t=table();for(auto it=t.cbegin();it!=t.cend();++it)if(it.value()==key)return QKeySequence(it.key()).toString(QKeySequence::PortableText);
    return QString::number(key);
}
bool parse(const QString &text,QVector<int> &keys,QString &error){
    if(text.size()>128){error="Phím tắt quá dài";return false;}
    QString normalized=text.trimmed();
    const auto parts=normalized.split('+');
    QStringList canonical;
    for(const auto &part:parts){
        const auto token=part.trimmed();
        if(token.compare("Win",Qt::CaseInsensitive)==0 || token.compare("Windows",Qt::CaseInsensitive)==0 || token.compare("Super",Qt::CaseInsensitive)==0 || token.compare("Meta",Qt::CaseInsensitive)==0)canonical.append("Meta");
        else canonical.append(token);
    }
    normalized=canonical.join('+');
    if(normalized=="Meta"){keys={KEY_LEFTMETA};error.clear();return true;}
    const auto sequence=QKeySequence::fromString(normalized,QKeySequence::PortableText);
    if(sequence.count()!=1){error="Chỉ hỗ trợ một tổ hợp phím, ví dụ Ctrl+Shift+C";return false;}
#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
    const int combined=sequence[0].toCombined();
#else
    const int combined=sequence[0];
#endif
    const int key=combined & ~int(Qt::KeyboardModifierMask);
    const int mods=combined & int(Qt::KeyboardModifierMask);
    const int allowed=int(Qt::ControlModifier)|int(Qt::AltModifier)|int(Qt::ShiftModifier)|int(Qt::MetaModifier);
    const auto t=table();
    if(!t.contains(key) || (mods&~allowed)) {error="Hỗ trợ A–Z, 0–9, F1–F12 và các phím điều hướng; chưa hỗ trợ ký tự đặc biệt hoặc bàn phím số";return false;}
    QVector<int> result;
    if(mods&Qt::ControlModifier)result.append(KEY_LEFTCTRL);
    if(mods&Qt::AltModifier)result.append(KEY_LEFTALT);
    if(mods&Qt::ShiftModifier)result.append(KEY_LEFTSHIFT);
    if(mods&Qt::MetaModifier)result.append(KEY_LEFTMETA);
    result.append(t.value(key));keys=result;return true;
}
}
