#pragma once
#include <QString>
namespace UserNotice {
enum class Operation { Buttons, Dpi, Service, Diagnostic, Save, Ring };
struct Failure {bool stateUnknown=false;QString title,reason,action,details;};
Failure explain(const QString &raw,Operation operation);
}
