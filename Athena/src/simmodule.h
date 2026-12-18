#ifndef SIMMODULE_H
#define SIMMODULE_H
#include <QObject>
#include <QMutex>
#include <QUdpSocket>
#include "singleton.hpp"
#include "zss_cmd.pb.h"

namespace ZSS{
class SimModule : public QObject{
    Q_OBJECT
public:
    SimModule(QObject *parent = 0);
    ~SimModule();
    bool connectSim(int);
    bool disconnectSim(int);
    void sendSim(int t, ZSS::New::Robots_Command_Sim& command);
private:
    void readTeamData(int, QUdpSocket&);
    // void readYellowData();
    QByteArray tx;
    QByteArray rx;
    // QUdpSocket sendSocket;
    QString receiveAddress;
    QUdpSocket blueReceiveSocket;
    QUdpSocket yellowReceiveSocket;
    QUdpSocket command_socket;
    QString simAddress;
signals:
    void receiveSimInfo(int,int);
};
typedef Singleton<SimModule> ZSimModule;
}
#endif