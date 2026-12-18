#ifndef CGAMEPADMONITOR_H
#define CGAMEPADMONITOR_H

#include <optional>
#include <thread>

#include <QtCore/QObject>
#include <QtCore/QTimer>
#include <QtGamepad/QGamepadManager>
#include <QUdpSocket>
#include <QMutex>

#include "singleton.hpp"

#include "gamepad_cmd.pb.h"

QT_BEGIN_NAMESPACE
class QGamepad;
QT_END_NAMESPACE

class GamepadMonitor : public QObject
{
    Q_OBJECT
public:
    explicit GamepadMonitor(QObject *parent = 0);
    ~GamepadMonitor();
    void connectGamepad();
    void disconnectGamepad();
    void setSide(bool isYellow) {
        this->isYellow = isYellow;
    }

private:
    void AddButtonCmd(const Button &button, const bool &pressed, const int &num);
    void AddAxisCmd(const Axis &axis, const double &value, const int &num);
    void SendCmd();

    bool isYellow;
    std::vector<QGamepad *> m_gamepads;
    std::thread* sendThread;
    QByteArray tx;
    QUdpSocket sendSocket;
    std::vector<GamepadCmd> cmd;
    QMutex cmdMutex;
};

typedef Singleton< GamepadMonitor > ZGamepadMonitor;

#endif // CGAMEPADMONITOR_H
