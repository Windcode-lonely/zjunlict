#include "GamepadMonitor.h"
#include "gamepad_cmd.pb.h"

#include "messidecision.h"
#include "messidecisionnew.h"
#include "parammanager.h"

namespace {
    const int PORT_YELLOW = 7070;
    const int PORT_BLUE   = 7071;
    bool isYellow = false;
}

CGamepadMonitor::CGamepadMonitor()
    : Leader(-1)
    , Receiver(-1)
    , pressTime(0)
{
    ZSS::ZParamManager::instance()->loadParam(isYellow, "ZAlert/IsYellow", false);
    if (receiveSocket.bind(QHostAddress::AnyIPv4, isYellow ? PORT_YELLOW : PORT_BLUE, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        receiveThread = new std::thread([ = ] {receiveCmd();});
        receiveThread->detach();
    } else {
        qDebug() << "Error in CGamepadMonitor: UDP Bind!!!";
    }
}

CGamepadMonitor::~CGamepadMonitor()
{
    receiveSocket.disconnectFromHost();
}

void CGamepadMonitor::receiveCmd()
{
    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        if (Leader == -1) {
            Leader = MessiDecisionNew::Instance()->getLeaderNum();
        }
        if (receiveSocket.hasPendingDatagrams()) {
            rx.resize(receiveSocket.pendingDatagramSize());
            receiveSocket.readDatagram(rx.data(), rx.size());
            GamepadsCmd cmds;
            cmds.ParseFromArray(rx.data(), rx.size());
            // qDebug() << "Receive cmd: " << cmds.DebugString().c_str();
            kickInput.resize(cmds.gamepadcmd_size());
            moveInput.resize(cmds.gamepadcmd_size());
            for (int i = 0; i < cmds.gamepadcmd_size(); i++) {
                const GamepadCmd cmd = cmds.gamepadcmd(i);
                if (cmd.buttons_size()) { // has button input
                    for (int j = 0; j < cmd.buttons_size(); j++) { // if same button is pressed, record the time in second
                        if (kickInput[i].first == Nothing) { // no button waitting to be released, record the button pressed
                            // qDebug() << "Button pressed: " << cmd.buttons(j).button();
                            if (cmd.buttons(j).button() == ButtonA) {
                                kickInput[i].first = Pass;
                                pressTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0;
                            } else if (cmd.buttons(j).button() == ButtonB) {
                                kickInput[i].first = Chip;
                                pressTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0;
                            } else if (cmd.buttons(j).button() == ButtonX) {
                                kickInput[i].first = Shoot;
                                pressTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0;
                            } else if (cmd.buttons(j).button() == ButtonY) {
                                kickInput[i].first = Through;
                                pressTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0;
                            }
                        } else { // has button waitting to be released
                            // qDebug() << "Button released: " << cmd.buttons(j).button();
                            if (kickInput[i].first == Pass && cmd.buttons(j).button() == ButtonA) {
                                kickInput[i].second = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0 - pressTime;
                            } else if (kickInput[i].first == Chip && cmd.buttons(j).button() == ButtonB) {
                                kickInput[i].second = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0 - pressTime;
                            } else if (kickInput[i].first == Shoot && cmd.buttons(j).button() == ButtonX) {
                                kickInput[i].second = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0 - pressTime;
                            } else if (kickInput[i].first == Through && cmd.buttons(j).button() == ButtonY) {
                                kickInput[i].second = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0 - pressTime;
                            }
                            // TODO: add other buttons and combinations
                        } // end if kickInput[i].first != Nothing
                        if (cmd.buttons(j).button() == ButtonLB && cmd.buttons(j).pressed() == false) {
                            Leader = MessiDecisionNew::Instance()->getLeaderNum();
                        }
                        // TODO: add other buttons and combinations
                    } // end for
                } // end if button input
                if (cmd.axes_size()) { // has axis input
                    for (int j = 0; j < cmd.axes_size(); j++) {
                        if (cmd.axes(j).axis() == AxisLeftX) {
                            moveInput[i].first = SimpleMove;
                            moveInput[i].second.first = isYellow ? -cmd.axes(j).value() : cmd.axes(j).value();
                        } else if (cmd.axes(j).axis() == AxisLeftY) {
                            moveInput[i].first = SimpleMove;
                            moveInput[i].second.second = isYellow ? -cmd.axes(j).value() : cmd.axes(j).value();
                        } else if (cmd.axes(j).axis() == AxisRightX) {
                            moveInput[i].first = TechnicalMove;
                            moveInput[i].second.first = isYellow ? -cmd.axes(j).value() : cmd.axes(j).value();
                        } else if (cmd.axes(j).axis() == AxisRightY) {
                            moveInput[i].first = TechnicalMove;
                            moveInput[i].second.second = isYellow ? -cmd.axes(j).value() : cmd.axes(j).value();
                        }
                    } // end for
                } // end if axis input
            } // end for i     
        }
    }
}
