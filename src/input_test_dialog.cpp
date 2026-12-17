#include "input_test_dialog.h"
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QKeySequence>
#include <QPushButton>
InputTestDialog::InputTestDialog(QWidget *parent):QDialog(parent){
    setWindowTitle("Thử phím tắt từ Lift");setObjectName("inputTestDialog");resize(570,360);setAttribute(Qt::WA_DeleteOnClose);
    auto *layout=new QVBoxLayout(this);
    auto *help=new QLabel("Ở cửa sổ chính, gán một nút thành Ctrl+A và bật gán nút ở chế độ thường. Bấm vào ô bên dưới rồi nhấn nút đó trên Lift: văn bản sẽ được chọn và nhật ký hiện phím nhận được.");help->setWordWrap(true);layout->addWidget(help);
    field=new QLineEdit("Lift Control — kiểm tra phím tắt");field->setObjectName("inputTestField");field->installEventFilter(this);layout->addWidget(field);
    events=new QPlainTextEdit;events->setReadOnly(true);events->setMaximumBlockCount(100);layout->addWidget(events);
    auto *clear=new QPushButton("Xóa nhật ký");layout->addWidget(clear);connect(clear,&QPushButton::clicked,events,&QPlainTextEdit::clear);
    field->setFocus();
}
bool InputTestDialog::eventFilter(QObject *watched,QEvent *event){
    if(watched==field && (event->type()==QEvent::KeyPress || event->type()==QEvent::KeyRelease)){
        auto *key=static_cast<QKeyEvent *>(event);
        const auto text=QKeySequence(int(key->modifiers())|key->key()).toString(QKeySequence::PortableText);
        events->appendPlainText(QString("%1 · %2%3").arg(event->type()==QEvent::KeyPress?"PRESS":"RELEASE",text,key->isAutoRepeat()?" (repeat)":""));
    }
    return QDialog::eventFilter(watched,event);
}
