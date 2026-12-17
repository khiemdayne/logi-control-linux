#pragma once
#include <QString>
namespace Buttons {
class InputSink {
    int mouse=-1, keyboard=-1;
    int create(bool isMouse);
public:
    InputSink();
    ~InputSink();
    InputSink(const InputSink &)=delete;
    InputSink &operator=(const InputSink &)=delete;
    void send(int key,bool down);
    QString eventPath(bool isMouse) const;
};
}
