#include "ring_actions.h"
#include "shortcut.h"
#include <QMap>
#include <linux/input-event-codes.h>
namespace Ring {
QStringList defaults(){return {"Files","Overview","Show desktop","Copy","Paste","Screenshot","Play / Pause","Undo"};}
QStringList choices(){return {"Files","Overview","Show desktop","Copy","Paste","Screenshot","Play / Pause","Undo","Redo","Disabled","Keyboard shortcut"};}
QString label(const QString &a){static const QMap<QString,QString> names{{"Files","Tệp tin"},{"Overview","Tổng quan"},{"Show desktop","Hiện màn hình nền"},{"Copy","Sao chép"},{"Paste","Dán"},{"Screenshot","Chụp màn hình"},{"Play / Pause","Phát / tạm dừng"},{"Undo","Hoàn tác"},{"Redo","Làm lại"},{"Disabled","Không làm gì"},{"Keyboard shortcut","Phím tắt tùy chọn"}};return a.startsWith("Shortcut:")?a.mid(9):names.value(a,a);}
bool valid(const QStringList &actions,QString &error){
    if(actions.size()!=8){error="Actions Ring cần đúng 8 ô";return false;}
    for(const auto &a:actions){if(a.startsWith("Shortcut:")){QVector<int> k;if(!Shortcut::parse(a.mid(9),k,error))return false;}
        else if(!choices().contains(a) || a=="Keyboard shortcut"){error="Hành động Actions Ring không hợp lệ";return false;}}
    return true;
}
QVector<int> keys(const QString &action){
    if(action=="Play / Pause")return {KEY_PLAYPAUSE};
    static const QMap<QString,QString> shortcuts{{"Overview","Meta"},{"Show desktop","Meta+D"},{"Copy","Ctrl+C"},{"Paste","Ctrl+V"},{"Screenshot","Print"},{"Undo","Ctrl+Z"},{"Redo","Ctrl+Shift+Z"}};
    const auto text=action.startsWith("Shortcut:")?action.mid(9):shortcuts.value(action);
    QVector<int> result;QString error;if(!text.isEmpty())Shortcut::parse(text,result,error);return result;
}
}
