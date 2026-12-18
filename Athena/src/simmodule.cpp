#include "simmodule.h"
#include "parammanager.h"
#include "globaldata.h"
#include "zss_cmd.pb.h"
#include "grSim_Packet.pb.h"
#include "messageinfo.h"
#include "staticparams.h"
#include <debugengine.h>
#include <chrono>
#include <thread>
#include <cmath>
#include <geometry.h>
#include <qdebug.h>

namespace ZSS {
namespace {
bool trans_dribble(double dribble) {
    return dribble>1;
}
double trans_length(double v) {
    return v / 1000.0;
}
double trans_vr(double v) {
    return v;/// 40.0; from angel to 1/40 rad
}
std::thread* blueReceiveThread = nullptr;
std::thread* yellowReceiveThread = nullptr;

grSim_Packet grsim_packet_yellow;
grSim_Packet grsim_packet_blue;
}
SimModule::SimModule(QObject *parent) : QObject(parent) {
    ZSS::ZParamManager::instance()->loadParam(simAddress, "Alert/simAddress", "127.0.0.1");
    for(int i = 0; i < PARAM::TEAMS; i++) {
        if(connectSim(i)){
            auto& socket = i==PARAM::YELLOW ? yellowReceiveSocket : blueReceiveSocket;
            auto& _thread = i==PARAM::YELLOW ? yellowReceiveThread : blueReceiveThread;
            _thread = new std::thread([&,i]{readTeamData(i,socket);});
            _thread->detach();
        }
    }
}

SimModule::~SimModule() {
    yellowReceiveSocket.abort();
    blueReceiveSocket.abort();
}

bool SimModule::connectSim(int color) {
    if(color==PARAM::YELLOW) {
        if(yellowReceiveSocket.bind(QHostAddress::AnyIPv4, ZSS::Sim::YELLOW_STATUS_PORT, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
            qDebug() << "Yellow connect successfully!!!";
            return true;
        }
        return false;
    }
    if(blueReceiveSocket.bind(QHostAddress::AnyIPv4, ZSS::Sim::BLUE_STATUS_PORT, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        qDebug() << "Blue connect successfully!!!";
        return true;
    }
    return false;
}

bool SimModule::disconnectSim(int color) {
    if(color==PARAM::YELLOW) {
        yellowReceiveSocket.disconnectFromHost();
    } else {
        blueReceiveSocket.disconnectFromHost();
    }
    return true;
}

void SimModule::readTeamData(int _TEAM, QUdpSocket& _socket) {
    qDebug() << "Reading Data! " << (_TEAM==0?"BLUE":"YELLOW");
    QByteArray datagram;
    ZSS::New::Robots_Status robotsPacket;
    while(true){
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
        while(_socket.state() == QUdpSocket::BoundState && _socket.hasPendingDatagrams()) {
            datagram.resize(_socket.pendingDatagramSize());
            _socket.readDatagram(datagram.data(), datagram.size());
            robotsPacket.ParseFromArray(datagram, datagram.size());

            GlobalData::instance()->robotInfoMutex.lock();
            for (int i = 0; i < robotsPacket.robots_status_size(); ++i) {
                int id = robotsPacket.robots_status(i).robot_id();
                bool infrared = robotsPacket.robots_status(i).infrared();
                bool isFlatKick = robotsPacket.robots_status(i).flat_kick();
                bool isChipKick = robotsPacket.robots_status(i).chip_kick();
                GlobalData::instance()->robotInformation[_TEAM][id].infrared = infrared;
                GlobalData::instance()->robotInformation[_TEAM][id].flat = isFlatKick;
                GlobalData::instance()->robotInformation[_TEAM][id].chip = isChipKick;
                GlobalData::instance()->robotInformation[_TEAM][id].imuDir = GlobalData::instance()->maintain[0].robot[_TEAM][id].angle;
                GlobalData::instance()->robotInformation[_TEAM][id].imuRotateDir = GlobalData::instance()->maintain[0].robot[_TEAM][id].rotateVel;
                emit receiveSimInfo(_TEAM, id);
            }
            GlobalData::instance()->robotInfoMutex.unlock();
        }
    }
}

// void SimModule::readYellowData() {
//     qDebug() << "Reading Yellow Data!";
//     QByteArray datagram;
//     while(true){
//         std::this_thread::sleep_for(std::chrono::milliseconds(3));
//         while(yellowReceiveSocket.state() == QUdpSocket::BoundState && yellowReceiveSocket.hasPendingDatagrams()) {
//             ZSS::Protocol::Robots_Status robotsPacket;       
//             datagram.resize(yellowReceiveSocket.pendingDatagramSize());
//             yellowReceiveSocket.readDatagram(datagram.data(), datagram.size());
//             robotsPacket.ParseFromArray(datagram, datagram.size());
//             GlobalData::instance()->robotInfoMutex.lock();
//             for (int i = 0; i < robotsPacket.robots_status_size(); ++i) {
//                 int id = robotsPacket.robots_status(i).robot_id();
//                 bool infrared = robotsPacket.robots_status(i).infrared();
//                 bool isFlatKick = robotsPacket.robots_status(i).flat_kick();
//                 bool isChipKick = robotsPacket.robots_status(i).chip_kick();
//                 GlobalData::instance()->robotInformation[PARAM::YELLOW][id].infrared = infrared;
//                 GlobalData::instance()->robotInformation[PARAM::YELLOW][id].flat = isFlatKick;
//                 GlobalData::instance()->robotInformation[PARAM::YELLOW][id].chip = isChipKick;
//                 GlobalData::instance()->robotInformation[PARAM::YELLOW][id].imuDir = GlobalData::instance()->maintain[0].robot[1][id].angle;
//                 GlobalData::instance()->robotInformation[PARAM::YELLOW][id].imuRotateDir = GlobalData::instance()->maintain[0].robot[1][id].rotateVel;
//     //            qDebug() << "Yellow id: " << id << "  infrared: " << infrared << "  flat: " << isFlatKick << "  chip: " << isChipKick;
//                 emit receiveSimInfo(PARAM::YELLOW, id);
//             }
//             GlobalData::instance()->robotInfoMutex.unlock();
//         }
//     }
// }

void SimModule::sendSim(int t, ZSS::New::Robots_Command_Sim& command) {
    if(t != 0 && t != 1) {
        qDebug() << "Team ERROR in Simmodule !";
        return;
    }
    grSim_Packet& grsim_packet = (t == PARAM::BLUE ? grsim_packet_blue : grsim_packet_yellow);
    grSim_Commands * grsim_commands = grsim_packet.mutable_commands();
    grsim_commands->set_isteamyellow(t == PARAM::BLUE ? false : true);
    grsim_commands->set_timestamp(0);
    grsim_commands->set_allocated_robot_commands(&command);

    int size = grsim_packet.ByteSize();
    QByteArray data(size, 0);
    grsim_packet.SerializeToArray(data.data(), data.size());
    command_socket.writeDatagram(data, size, QHostAddress(simAddress), ZSS::Athena::SIM_SEND);
    grsim_commands->release_robot_commands();
}

}
