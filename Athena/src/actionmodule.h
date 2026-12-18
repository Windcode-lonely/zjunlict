#ifndef ZACTIONMODULE_H
#define ZACTIONMODULE_H
#include <QObject>
#include <QMutex>
#include <QUdpSocket>
#include "singleton.hpp"
#include "zss_cmd.pb.h"
#include "staticparams.h"
#include "communicator.h"
#include <queue>
#include <condition_variable>

namespace ZSS {
class ActionModule : public QObject {
    Q_OBJECT
public:
    ActionModule(QObject *parent = 0);
    ~ActionModule();
    void sendLegacy(int t, ZSS::New::Robots_Command&);
    bool connectRadio(int, int);
    bool disconnectRadio(int);
    void setSimulation(bool);
    int team[PARAM::TEAMS];
    void changeAddress(int team,int index);
    void sendMiniPacket(int team, int id, ZSS::New::Robot_Command cmd);
    QStringList getAllAddress();
    QString getRealAddress(int team);
    int getAddressNum();
    void saveData(int team, int id, qint64 time, short*);
    void saveCommand(int id, qint64 time, double vx, double vy, double vr);
    int reportVec[PARAM::TEAMS];
    qint64 last_receive_time[PARAM::TEAMS][PARAM::ROBOTNUM];
    qint64 last_send_time[PARAM::TEAMS][PARAM::ROBOTNUM];
    bool no_response[PARAM::TEAMS][PARAM::ROBOTNUM];
    struct KickParam {
        double cb = -1;
        double cc = -1;
        double fb = -1;
        double fc = -1;
    };
    KickParam kick_param[PARAM::ROBOTNUM];
private slots:
    void readData();
private:
    void sendStartPacket(int, int);
    void wifiSenderThread(int);
    void sendAllData(int, const ZSS::New::Robots_Command&);
    void sendVehicleData(int, const ZSS::New::Robot_Command&);
private:
    QByteArray tx;
    QByteArray rx;
    QUdpSocket sendSocket;
    QUdpSocket receiveSocket;
    QMutex sendMutex;
public: // use for new version udp wifi comm;
    void resetWifiCommInterface(int);
public slots:
    void n_mcRecvData();
    void n_recvData();
private:
    bool _n_binded;
    int _n_last_interface = -1;
    QString _n_address[PARAM::TEAMS][PARAM::ROBOTNUM];
    QString _n_mcAddr;
    int _n_mcPort;
    int _n_recvPort;
    int _n_sendPort;
    int _n_sendMiniPort;
    QUdpSocket _n_recvMcSocket;
    QUdpSocket _n_recvSocket;
    QUdpSocket _n_sendSocket;
    QUdpSocket _n_sendMiniSocket;   
    
    // wifi下发命令队列
    std::queue<ZSS::New::Robots_Command> sendQueue[PARAM::TEAMS];
    std::mutex queueMutex[PARAM::TEAMS];
    std::condition_variable queueCV[PARAM::TEAMS];
signals:
    void receiveRobotInfo(int, int);
};
typedef Singleton<ActionModule> ZActionModule;
}
#endif // ZACTIONMODULE_H

