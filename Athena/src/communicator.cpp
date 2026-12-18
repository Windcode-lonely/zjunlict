#include "communicator.h"
#include "staticparams.h"
#include <QNetworkInterface>
#include "zss_cmd.pb.h"
#include "actionmodule.h"
#include "simmodule.h"
#include "parammanager.h"
#include "globaldata.h"
#include "globalsettings.h"
#include <mutex>
#include <thread>
#include "zautoshootfit.h"
#include <QDateTime>
#include "debugengine.h"
namespace {
int fps[2] = {0, 0};
std::mutex m_fps;
std::thread* receiveThread[PARAM::TEAMS];
bool isSim;
}
int Communicator::getFPS(int t) {
    int res = 0;
    m_fps.lock();
    res = fps[t];
    fps[t] = 0;
    m_fps.unlock();
    return res;
}

Communicator::Communicator(QObject *parent) : QObject(parent) {
    QObject::connect(ZSS::ZSimModule::instance(), SIGNAL(receiveSimInfo(int, int)), this, SLOT(sendCommand(int, int)));
    QObject::connect(ZSS::ZActionModule::instance(), SIGNAL(receiveRobotInfo(int, int)), this, SLOT(sendCommand(int, int)));
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    for(int i = 0; i < PARAM::TEAMS; i++) {
        if(connectMedusa(i)) {
            receiveThread[i] = new std::thread([ = ] {receiveCommand(i);});
            receiveThread[i]->detach();
        }
    }
}
Communicator::~Communicator() {
    sendSockets.disconnectFromHost();
    for(int i = 0; i < PARAM::TEAMS; i++) {
        receiveSocket[i].abort();

        // avoid memory leak
        if(receiveThread[i]) {
            receiveThread[i]->join();
            delete receiveThread[i];
            receiveThread[i] = nullptr;
        }
    }
}
bool Communicator::connectMedusa(int t) {
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
    if (receiveSocket[t].bind(QHostAddress::AnyIPv4, ZSS::Athena::CONTROL_SEND[t], QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        return true;
    }
    qDebug() << "Bind ERROR";
    disconnectMedusa(t);
    return false;
}
bool Communicator::disconnectMedusa(int t) {
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
    receiveSocket[t].disconnectFromHost();
    return true;
}

void Communicator::reloadSimulation(){
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
}

void Communicator::receiveCommand(int t) {
    QByteArray datagram;
    ZSS::New::Robots_Command commands;
    while(true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
        if (receiveSocket[t].state() == QUdpSocket::BoundState && receiveSocket[t].hasPendingDatagrams()) {
            m_fps.lock();
            fps[t]++;
            m_fps.unlock();
            datagram.resize(receiveSocket[t].pendingDatagramSize());
            receiveSocket[t].readDatagram(datagram.data(), datagram.size());
            commands.ParseFromArray(datagram, datagram.size());
            commandBuffer[t].valid = true;
            for(int i = 0; i < commands.command_size(); i++) {
                auto& command = commands.command(i);
                if (command.cmd_type() == ZSS::New::Robot_Command_CmdType_CMD_VEL) {
                    RobotSpeed rs(command.cmd_vel().velocity_x()/1000.0, command.cmd_vel().velocity_y()/1000.0, command.cmd_vel().velocity_r()/1000.0, command.cmd_vel().use_imu());
                    commandBuffer[t].robotSpeed[command.robot_id()] = rs;
                    // CVector v(command.cmd_vel().velocity_x(), command.cmd_vel().velocity_y());
                    // double r = command.cmd_vel().velocity_r();
                    // v = v.rotate(-r/PARAM::Vision::FRAME_RATE/2);
                    // double vx = command.cmd_vel().compvel_x();
                    // double vy = command.cmd_vel().compvel_y();
                    // if(vx == 0 && vy == 0){
                    //     vx = command.cmd_vel().velocity_x();
                    //     vy = command.cmd_vel().velocity_y();
                    // }
                    // qDebug() << "communicator : comp robot " << command.robot_id() << " vx " << vx << " vy " << vy;
                    // qDebug() << "communicator : real robot " << command.robot_id() << " vx " << command.cmd_vel().velocity_x() << " vy " << command.cmd_vel().velocity_y();
                    // const_cast<ZSS::New::CmdVel&>(command.cmd_vel()).set_velocity_x(vx);
                    // const_cast<ZSS::New::CmdVel&>(command.cmd_vel()).set_velocity_y(vy);
                    // qDebug() << "communicator : realvel now " << command.robot_id() << " vx " << command.cmd_vel().velocity_x() << " vy " << command.cmd_vel().velocity_y();
                }else{
                    // TODO fix for other type cmd
                    qDebug() << "communicator : Not RobotSpeed type cmd";
                }
            }
            // int size = commands.ByteSize();
            // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,-800),QString("cmds size:%1").arg(size).toLatin1(),COLOR_GREEN);
            if(isSimulation) {
                ZSS::New::Robots_Command_Sim simCmds;
                for(int i = 0; i < commands.command_size(); i++) {
                    auto& command = commands.command(i);
                    ZSS::New::Robot_Command_Sim* cmd = simCmds.add_command();
                    ZSS::New::CmdVel_Sim* vel = cmd->mutable_cmd_vel();
                    vel->set_velocity_x(command.cmd_vel().velocity_x()/1000.0);
                    vel->set_velocity_y(command.cmd_vel().velocity_y()/1000.0);
                    vel->set_velocity_r(command.cmd_vel().velocity_r()/1000.0);
                    vel->set_use_imu(command.cmd_vel().use_imu());
                    vel->set_imu_theta(command.cmd_vel().imu_theta()/1000.0);
                    int id = command.robot_id();
                    auto cmd_type = command.cmd_type();
                    auto kick_mode = command.kick_mode();
                    auto desire_power = command.desire_power();
                    auto dribble_spin = command.dribble_spin();
                    cmd->set_robot_id(id);
                    cmd->set_cmd_type(cmd_type);
                    cmd->set_kick_mode(kick_mode);
                    cmd->set_desire_power(desire_power);
                    cmd->set_dribble_spin(dribble_spin);
                }
                ZSS::ZSimModule::instance()->sendSim(t, simCmds);
            }
            else {
                receiveMutex.lock();
                // QDateTime UTC(QDateTime::currentDateTimeUtc());
                // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-3500,1300),QString("legacyTime:%1").arg(UTC.toMSecsSinceEpoch()).toLatin1(),COLOR_GREEN);
                ZSS::ZActionModule::instance()->sendLegacy(t, commands);
                receiveMutex.unlock();
            }
        }
    }
}

void Communicator::sendCommand(int team, int id) {
    GlobalData::instance()->robotInfoMutex.lock();
    bool infrared = GlobalData::instance()->robotInformation[team][id].infrared;
    bool flat = GlobalData::instance()->robotInformation[team][id].flat;
    bool chip = GlobalData::instance()->robotInformation[team][id].chip;
    bool haveIMU = GlobalData::instance()->robotInformation[team][id].haveIMU;
    bool battery = GlobalData::instance()->robotInformation[team][id].battery;
    GlobalData::instance()->robotInfoMutex.unlock();
    if(isSim) haveIMU = true;
    if (flat || chip) {
        AutoShootFit::instance()->getKickerMes(team, id, chip);
    }
    ZSS::New::Robot_Status robot_status;
    robot_status.set_robot_id(id);
    robot_status.set_infrared(infrared);
    robot_status.set_flat_kick(flat);
    robot_status.set_chip_kick(chip);
    robot_status.set_have_imu(haveIMU);
    // if(!robot_status.have_imu())GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4000,4000),QString("%1 not have imu!!!").arg(id).toLatin1(), COLOR_YELLOW,40,40);
    // else GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4000,4200),QString("have imu %1").arg(id).toLatin1(), COLOR_YELLOW,40,40);
    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4000, 3000), robot_status.DebugString().c_str(), COLOR_YELLOW,40,40);
    robot_status.set_battery(battery);
//    qDebug() << "SENDCMD FLAT:" << flat <<" team:" << team << " id:" << id;
    int size = robot_status.ByteSize();
    QByteArray datagram(size, 0);
    robot_status.SerializeToArray(datagram.data(), size);
    sendSockets.writeDatagram(datagram.data(), size, QHostAddress(ZSS::LOCAL_ADDRESS), ZSS::Athena::CONTROL_BACK_RECEIVE[team]);
}