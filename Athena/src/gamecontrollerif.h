#ifndef GAMECONTROLLERIF_H
#define GAMECONTROLLERIF_H

#include <QTcpSocket>
#include <QUdpSocket>
#include <QMutex>
#include "singleton.hpp"
#include "ssl_gc_rcon_team.pb.h"

class CGameControllerInterface : public QObject {
  public:
    CGameControllerInterface();
    ~CGameControllerInterface();
    void connectToGC();
    void disconnectFromGC();
    bool getStatus() {
        return connected;
    }

  private:
    void run();
    bool connectTcp(QHostAddress address, quint16 port);
    bool disconnectTCP();
    bool receiveControllerReply();
    bool registerTeam();
    bool pingSuccess();
    // below are functions for test
    bool requestKeeper(int keeper_num);
    bool advantageChoice(bool _stop);

    QTcpSocket* client;
    QUdpSocket udpSocket;
    ControllerToTeam lastMessage;
    bool connected;
    // record the last time we receive message from GameController for reconnecting decision
    std::chrono::time_point<std::chrono::system_clock> lastReceiveTime;
    QMutex cmdMutex;
};

typedef Singleton <CGameControllerInterface> GameControllerInterface;

#endif // GAMECONTROLLERIF_H
