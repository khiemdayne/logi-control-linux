#pragma once
#include <QDialog>
class QLineEdit;
class QPlainTextEdit;
class InputTestDialog : public QDialog {
    QLineEdit *field;
    QPlainTextEdit *events;
protected:
    bool eventFilter(QObject *watched,QEvent *event) override;
public:
    explicit InputTestDialog(QWidget *parent=nullptr);
};
