#pragma once
#include <QStringList>
// Read-only enumeration. A receiver does not establish which mouse is paired.
QStringList scanLogitech(const QString &root = "/sys/class/hidraw");
