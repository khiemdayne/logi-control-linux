#include "devices.h"
#include <QDir>
#include <QFile>
#include <QMap>
QStringList scanLogitech(const QString &root) {
    QStringList result;
    for (const auto &entry : QDir(root).entryList({"hidraw*"}, QDir::Dirs | QDir::System | QDir::NoDotAndDotDot)) {
        QFile file(root + "/" + entry + "/device/uevent");
        if (!file.open(QIODevice::ReadOnly)) continue;
        QMap<QString, QString> fields;
        for (const auto &line : file.readAll().split('\n')) {
            const int split = line.indexOf('=');
            if (split > 0) fields.insert(QString::fromUtf8(line.left(split)), QString::fromUtf8(line.mid(split+1)));
        }
        const auto id = fields.value("HID_ID").split(':');
        if (id.size() != 3 || id[1].toUInt(nullptr,16) != 0x046d) continue;
        const QString text = fields.value("HID_NAME") + " · " + id[2];
        if (!result.contains(text)) result.append(text);
    }
    return result;
}
