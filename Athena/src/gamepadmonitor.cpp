#include "gamepadmonitor.h"

#include <QtGamepad/QGamepad>
#include <QDebug>
#include <QLoggingCategory>

#include "gamepad_cmd.pb.h"

namespace {
const int PORT_YELLOW = 7070;
const int PORT_BLUE   = 7071;
const QString sendAddress = "127.0.1.1";
}

GamepadMonitor::GamepadMonitor(QObject *parent)
    : QObject(parent)
    , isYellow(false)
    , m_gamepads(0)
{
    sendThread = new std::thread([ = ] {SendCmd();});
    sendThread->detach();
}

GamepadMonitor::~GamepadMonitor()
{
    for(int i = 0; i < m_gamepads.size(); i++)
    {
        delete m_gamepads[i];
    }
}

void GamepadMonitor::connectGamepad()
{
    auto gamepads = QGamepadManager::instance()->connectedGamepads();
    if (gamepads.isEmpty()) {
        qDebug() << "Did not find any connected gamepads";
        return;
    }

    cmd.resize(gamepads.size());

    for(int i = 0; i < gamepads.size(); i++)
    {
        cmd[i].set_gamepadid(i);
        qDebug() << "init gamepad num:" << i;
        QGamepad *m_gamepad = new QGamepad(gamepads[i], this);
        connect(m_gamepad, &QGamepad::axisLeftXChanged, this, [this, i](double value){
            // qDebug() << "Left X" << value;
            AddAxisCmd(AxisLeftX, value, i);
        });
        connect(m_gamepad, &QGamepad::axisLeftYChanged, this, [this, i](double value){
            // qDebug() << "Left Y" << value;
            AddAxisCmd(AxisLeftY, value, i);
        });
        connect(m_gamepad, &QGamepad::axisRightXChanged, this, [this, i](double value){
            // qDebug() << "Right X" << value;
            AddAxisCmd(AxisRightX, value, i);
        });
        connect(m_gamepad, &QGamepad::axisRightYChanged, this, [this, i](double value){
            // qDebug() << "Right Y" << value;
            AddAxisCmd(AxisRightY, value, i);
        });
        connect(m_gamepad, &QGamepad::buttonAChanged, this, [this, i](bool pressed){
            // qDebug() << "Button A" << pressed;
            AddButtonCmd(ButtonA, pressed, i);
        });
        connect(m_gamepad, &QGamepad::buttonBChanged, this, [this, i](bool pressed){
            // qDebug() << "Button B" << pressed;
            AddButtonCmd(ButtonB, pressed, i);
        });
        connect(m_gamepad, &QGamepad::buttonXChanged, this, [this, i](bool pressed){
            // qDebug() << "Button X" << pressed;
            AddButtonCmd(ButtonX, pressed, i);
        });
        connect(m_gamepad, &QGamepad::buttonYChanged, this, [this, i](bool pressed){
            // qDebug() << "Button Y" << pressed;
            AddButtonCmd(ButtonY, pressed, i);
        });
        connect(m_gamepad, &QGamepad::buttonL1Changed, this, [this, i](bool pressed){
            // qDebug() << "Button L1" << pressed;
            AddButtonCmd(ButtonLB, pressed, i);
        });
        connect(m_gamepad, &QGamepad::buttonR1Changed, this, [this, i](bool pressed){
            // qDebug() << "Button R1" << pressed;
            AddButtonCmd(ButtonRB, pressed, i);
        });
        connect(m_gamepad, &QGamepad::buttonL2Changed, this, [this, i](double value){
            // qDebug() << "Button L2: " << value;
            AddButtonCmd(ButtonLT, value > 0.8, i);
        });
        connect(m_gamepad, &QGamepad::buttonR2Changed, this, [this, i](double value){
            // qDebug() << "Button R2: " << value;
            AddButtonCmd(ButtonRT, value > 0.8, i);
        });
        connect(m_gamepad, &QGamepad::buttonSelectChanged, this, [this, i](bool pressed){
            // qDebug() << "Button Select" << pressed;
            AddButtonCmd(ButtonSelect, pressed, i);
        });
        connect(m_gamepad, &QGamepad::buttonStartChanged, this, [this, i](bool pressed){
            // qDebug() << "Button Start" << pressed;
            AddButtonCmd(ButtonStart, pressed, i);
        });
        connect(m_gamepad, &QGamepad::buttonGuideChanged, this, [this, i](bool pressed){
            // qDebug() << "Button Guide" << pressed;
            AddButtonCmd(ButtonGuide, pressed, i);
        });
        m_gamepads.push_back(m_gamepad);
    } // end of for
}

void GamepadMonitor::disconnectGamepad()
{
    for(int i = 0; i < m_gamepads.size(); i++)
    {
        qDebug() << "disconnecting gamepad num:" << i;
        disconnect(m_gamepads[i]);
        delete m_gamepads[i];
    }
    m_gamepads.clear();
}

void GamepadMonitor::AddButtonCmd(const Button &button, const bool &pressed, const int &num)
{
    cmdMutex.lock();
    ButtonCmd* but = cmd[num].add_buttons();
    but->set_button(button);
    but->set_pressed(pressed);
    cmdMutex.unlock();
}

void GamepadMonitor::AddAxisCmd(const Axis &axis, const double &value, const int &num)
{
    cmdMutex.lock();
    AxisCmd* ax = cmd[num].add_axes();
    ax->set_axis(axis);
    ax->set_value(value);
    cmdMutex.unlock();
}

void GamepadMonitor::SendCmd()
{
    auto &socket = sendSocket;
    while(true){
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        cmdMutex.lock();
        GamepadsCmd cmds;
        for (int i = 0; i < cmd.size(); i++) {
            GamepadCmd* gcmd = cmds.add_gamepadcmd();
            gcmd->CopyFrom(cmd[i]);
            cmd[i].clear_axes();
            cmd[i].clear_buttons();
        }
        tx.resize(cmds.ByteSizeLong());
        cmds.SerializeToArray(tx.data(), tx.size());
        socket.writeDatagram(tx.data(), tx.size(), QHostAddress(sendAddress), isYellow ? PORT_YELLOW : PORT_BLUE);
        cmdMutex.unlock();
    }
}
