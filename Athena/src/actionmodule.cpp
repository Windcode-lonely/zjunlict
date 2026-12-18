#include "actionmodule.h"
#include "parammanager.h"
#include "globaldata.h"
#include "dealrobot.h"
#include "messageinfo.h"
#include <QDateTime>
#include <QtDebug>
#include <chrono>
#include <thread>
#include <cmath>
#include <fstream>
#include "staticparams.h"
#include "networkinterfaces.h"
#include "robotsensor.h"
#include "zautoshootfit.h"
#include "debugengine.h"
#include <QSettings>
#include <fmt/format.h>
#include <algorithm>
// 本体速度融合桥（Qt-free，header-only；默认关闭，见 velocity_bridge.h 顶部 cfg）
#include "velocity/velocity_bridge.h"
namespace ZSS {
void encodeVelLegacy(ZSS::New::Robot_Command&, QByteArray& tx, int num, int team);
void encodeWifiCmd(ZSS::New::Robot_Command&, int);
namespace {
const int TRANSMIT_PACKET_SIZE = 25;const int TRANS_FEEDBACK_SIZE = 26;
const int TRANSMIT_START_PACKET_SIZE = 6;
const int PORT_SEND = 1030;
const int PORT_RECEIVE = 1030;
const double FULL_BATTERY = 224.0;
const double LOW_BATTERY = 196.0;
const double FULL_CAPACITANCE = 254.0;
const double LOW_CAPACITANCE = 29.0;
auto zpm = ZSS::ZParamManager::instance();
bool usedir;
double kickStandardization(int, quint8, bool, bool, quint16, double); // return 0-127;
void speedStandardization(quint8 id, bool, double & speed_x, double & speed_y) ;
void speedRegulation(double&, double&, quint8);
const QStringList radioSendAddress2choose=  {"10.192.12.241", "10.12.225.240", "10.12.225.241","10.12.225.109","10.12.225.78"};
const QStringList radioReceiveAddress2choose =  {"10.192.12.241", "10.12.225.240", "10.12.225.241","10.12.225.110","10.12.225.79"};
QString radioSendAddress[PARAM::TEAMS] = {radioSendAddress2choose[0],radioSendAddress2choose[1]};
QString radioReceiveAddress[PARAM::TEAMS] = {radioReceiveAddress2choose[0],radioReceiveAddress2choose[1]};
int blue_sender_interface,blue_receiver_interface,yellow_sender_interface,yellow_receiver_interface;
std::thread* receiveThread = nullptr;
bool IS_SIMULATION;
double VIEW_FREQUENCE;
double imu_dir;
double imu_rotate_vel;
bool NEED_SAVE_DATA;
bool NEED_SAVE_COMMAND;
double Normalize(double angle);
bool shouldUpdateImuBias(int team, int id);
void updateImuZeroFiltered(int team, int id, double rawImuZero);
template<typename T>
T limitRange(const T& value,const T& minValue,const T& maxValue) {
    return value > maxValue ? maxValue : (value < minValue) ? minValue : value;
}
bool USE_LEVEL_OF_KICK;
bool SHOW_FIT_RESULT;
bool DEBUG_SEND_TIME;
bool DEBUG_RECEIVE_TIME;
bool WIFI_SEND_EVENLY;
bool isSim;
bool debug_discharge_time;
std::thread* wifiSendThread[PARAM::TEAMS];

const double IMU_BIAS_FILTER_TAU = 0.0;
const double IMU_BIAS_UPDATE_MAX_SPEED = 9999.0;
const double IMU_BIAS_UPDATE_MAX_ROTATE_VEL = 9999.0;

bool shouldUpdateImuBias(int team, int id) {
    const auto& robot = GlobalData::instance()->maintain[0].robot[team][id];
    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0, 100), QString("robot %1-%2 speed: %3").arg(team).arg(id).arg(robot.velocity.mod()).toLatin1());
    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0, 200), QString("robot %1-%2 rotate vel: %3").arg(team).arg(id).arg(robot.rotateVel).toLatin1());
    return robot.velocity.mod() < IMU_BIAS_UPDATE_MAX_SPEED && std::fabs(robot.rotateVel) < IMU_BIAS_UPDATE_MAX_ROTATE_VEL;
}

void updateImuZeroFiltered(int team, int id, double rawImuZero) {
    if (!shouldUpdateImuBias(team, id)) {
        return;
    }
    const auto& robot = GlobalData::instance()->processRobot[0].robot[team][id];
    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0, 400), QString("robot %1-%2 speed: %3").arg(team).arg(id).arg(robot.velocity.mod()).toLatin1());
    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0, 600), QString("robot %1-%2 rotate vel: %3").arg(team).arg(id).arg(robot.rotateVel).toLatin1());
    double& imuZero = RobotSensor::instance()->imuZero[team][id];
    const double dt = 1.0 / ZSS::Athena::FRAME_RATE;
    const double alpha = dt / (IMU_BIAS_FILTER_TAU + dt);
    const double error = Normalize(rawImuZero - imuZero);
    imuZero = Normalize(imuZero + alpha * error);
    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-6000, -1800), QString("id:%1, lastBias:%2, new:%3").arg(id).arg(rawImuZero).arg(imuZero).toLatin1(), COLOR_GREEN);
}
}

ActionModule::ActionModule(QObject *parent) : QObject(parent), team{-1, -1} {
//    qDebug() << "ActionModule------";
    blue_sender_interface = blue_receiver_interface = yellow_sender_interface = yellow_receiver_interface = 0;
    tx.resize(TRANSMIT_PACKET_SIZE);
    tx[0] = 0x40;
    if(receiveSocket.bind(QHostAddress::AnyIPv4, PORT_RECEIVE, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        qDebug() << "****** actionmodule UDP_24L01 start receive ! ******";
        receiveThread = new std::thread([ = ] {readData();});
        receiveThread->detach();
    } else {
        qDebug() << "Bind Error in action module !";
    }
    for (int j = 0; j < PARAM::TEAMS; j++){
        reportVec[j] = -1;
        for (int i = 0; i < PARAM::ROBOTNUM; i++) {
            no_response[j][i] = false;
        }
    }
    zpm->loadParam(VIEW_FREQUENCE, "Debug/VIEW_FREQUENCE", 1.0);
    zpm->loadParam(usedir, "IMU/useIMU", true);
    ZSS::ZParamManager::instance()->loadParam(NEED_SAVE_DATA, "Alert/SaveRecMsg", false);
    ZSS::ZParamManager::instance()->loadParam(NEED_SAVE_COMMAND, "Alert/SaveCommand", false);
    ZSS::ZParamManager::instance()->loadParam(USE_LEVEL_OF_KICK, "Alert/USE_LEVEL_OF_KICK", true);
    ZSS::ZParamManager::instance()->loadParam(SHOW_FIT_RESULT, "ZAutoFit/SHOW_FIT_RESULT", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_SEND_TIME, "Debug/ComdSendTime", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_RECEIVE_TIME, "Debug/ComdReceiveTime", false);
    ZSS::ZParamManager::instance()->loadParam(WIFI_SEND_EVENLY, "Alert/SendWifiEvenly", false);
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    ZSS::ZParamManager::instance()->loadParam(debug_discharge_time, "Debug/DischargeTime", false);
    
    // new wifi version
    ZNetworkInterfaces::instance()->updateInterfaces();
    resetWifiCommInterface(0);

    if(DEBUG_SEND_TIME) {
        QDateTime UTC(QDateTime::currentDateTimeUtc());
        for(int i = 0; i < PARAM::TEAMS; i++){
            for(int j = 0; j < PARAM::ROBOTNUM; j++){
                last_send_time[i][j] = UTC.toMSecsSinceEpoch();
            }
        }
    }

    if(WIFI_SEND_EVENLY){
        for(int i = 0; i < PARAM::TEAMS; i++) {
            if(true) {
                wifiSendThread[i] = new std::thread([ = ] {wifiSenderThread(i);});
                wifiSendThread[i]->detach();
            }
        }
    }
    

    if(DEBUG_SEND_TIME) {
        QDateTime UTC(QDateTime::currentDateTimeUtc());
        for(int i = 0; i < PARAM::TEAMS; i++){
            for(int j = 0; j < PARAM::ROBOTNUM; j++){
                last_send_time[i][j] = UTC.toMSecsSinceEpoch();
            }
        }
    }

    if(WIFI_SEND_EVENLY){
        for(int i = 0; i < PARAM::TEAMS; i++) {
            if(true) {
                wifiSendThread[i] = new std::thread([ = ] {wifiSenderThread(i);});
                wifiSendThread[i]->detach();
            }
        }
    }
    
}

ActionModule::~ActionModule() {
    sendSocket.disconnectFromHost();
    receiveSocket.disconnectFromHost();

    // new wifi version
    _n_recvMcSocket.disconnectFromHost();
    _n_recvSocket.disconnectFromHost();
    _n_sendSocket.disconnectFromHost();
    _n_sendMiniSocket.disconnectFromHost();

    for(int i = 0; i < PARAM::TEAMS; i++) {
        // avoid memory leak
        if(wifiSendThread[i]) {
            wifiSendThread[i]->join();
            delete wifiSendThread[i];
            wifiSendThread[i] = nullptr;
        }
    }

    for(int i = 0; i < PARAM::TEAMS; i++) {
        // avoid memory leak
        if(wifiSendThread[i]) {
            wifiSendThread[i]->join();
            delete wifiSendThread[i];
            wifiSendThread[i] = nullptr;
        }
    }
}

void ActionModule::resetWifiCommInterface(int _interface_index){
    if(_n_last_interface == _interface_index){
        return;
    }
    _n_last_interface = _interface_index;
    ZSS::ZParamManager::instance()->loadParam(_n_mcPort,"WifiComm/MulticastPort",13134);
    ZSS::ZParamManager::instance()->loadParam(_n_mcAddr,"WifiComm/MulticastAddress","225.225.225.225");
    ZSS::ZParamManager::instance()->loadParam(_n_recvPort,"WifiComm/ReceivePort",14134);
    ZSS::ZParamManager::instance()->loadParam(_n_sendPort,"WifiComm/SendPort",14234);
    ZSS::ZParamManager::instance()->loadParam(_n_sendMiniPort,"WifiComm/SendMiniPort",14334);
    if(_n_binded){
        disconnect(&_n_recvMcSocket);
        disconnect(&_n_recvSocket);
        _n_recvMcSocket.abort();
        _n_recvSocket.abort();
        for(int i=0;i<PARAM::TEAMS;i++){
            for(int j=0;j<PARAM::ROBOTNUM;j++){
                _n_address[i][j] = "";
            }
        }
    }
    auto res = _n_recvMcSocket.bind(QHostAddress::AnyIPv4,_n_mcPort,QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    res = res && _n_recvMcSocket.joinMulticastGroup(QHostAddress(_n_mcAddr),ZNetworkInterfaces::instance()->getFromIndex(_interface_index));
    connect(&_n_recvMcSocket, SIGNAL(readyRead()), this, SLOT(n_mcRecvData()), Qt::DirectConnection);
    if(res){
        qDebug() << "****** UDP_WIFI  Multicast start receive ! - " << ZNetworkInterfaces::instance()->getFromIndex(_interface_index).humanReadableName() << "******";
    }else{
        qDebug() << "****** UDP_WIFI  Multicast failed !!! - " << ZNetworkInterfaces::instance()->getFromIndex(_interface_index).humanReadableName() << "******";
    }
    res = res && _n_recvSocket.bind(QHostAddress::AnyIPv4,_n_recvPort,QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    connect(&_n_recvSocket, SIGNAL(readyRead()), this, SLOT(n_recvData()), Qt::DirectConnection);
    if(res){
        qDebug() <<"****** UDP_WIFI NormalRecv start receive ! ******";
    }else{
        qDebug() <<"****** UDP_WIFI NormalRecv failed !!! ******";
    }
    _n_binded = true;
}
void ActionModule::n_mcRecvData(){
    static QByteArray datagram;
    ZSS::New::Multicast_Status mc_status;
    while(_n_recvMcSocket.hasPendingDatagrams()){
        QHostAddress source;
        datagram.resize(_n_recvMcSocket.pendingDatagramSize());
        _n_recvMcSocket.readDatagram(datagram.data(), datagram.size(), &source);
        auto res = mc_status.ParseFromArray(datagram.data(),datagram.size());
        if(!res){
            continue;
        }
        int team = -1;
        int id = mc_status.robot_id();
        if(mc_status.team() == ZSS::New::Team::BLUE){
            team = PARAM::BLUE;
        }
        else if(mc_status.team() == ZSS::New::Team::YELLOW){
            team = PARAM::YELLOW;
        }else{
            continue;
        }
        std::ostringstream oss;
        oss << "192.168.31." << mc_status.ip();
        std::string MCip = oss.str();
        if(team >= 0){
            const auto ip = source.toString();//QString::fromStdString(mc_status.ip());
            if (ip != QString::fromStdString(MCip)){
                // qDebug() << "return ip in protobuf not equal to real ip : " << ip << QString::fromStdString(MCip) << team << id;
            }
            if(id <0 || id >= PARAM::ROBOTNUM){
                qDebug() << "wifi multicast msg [id]("<< id <<") not correct" << team << ip;
                continue;
            }
            _n_address[team][id] = ip;
        }
        bool haveImu = mc_status.have_imu();
        // GlobalData::instance()->robotInformation[team][id].haveIMU = haveImu;
        // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-1000,800),QString("Multicast imu:%1").arg(haveImu).toLatin1(),COLOR_GREEN);
        auto inf = mc_status.infrared();
        // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-1000,600),QString("infrared:%1").arg(inf).toLatin1(),COLOR_GREEN);
//        qDebug() << "got mc " << team << id;
        GlobalData::instance()->robotInfoMutex.lock();
        GlobalData::instance()->robotInformation[team][id].wifiMulticast = true;
        if(haveImu) GlobalData::instance()->robotInformation[team][id].haveIMU = true;
        else{
            GlobalData::instance()->robotInformation[team][id].haveIMU = false;
            GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-1000,800),QString("multicast not have imu:%1").arg(id).toLatin1(),COLOR_GREEN);
        }
        if(inf >= 5){// 5ms
            GlobalData::instance()->robotInformation[team][id].infrared = true;
        } else if(inf <= 0){
            GlobalData::instance()->robotInformation[team][id].infrared = false;
        }
        double battery = mc_status.battery() / 10.0;
        double capacitance = mc_status.capacitance() / 10.0;
        if(GlobalData::instance()->robotInformation[team][id].battery>0 && GlobalData::instance()->robotInformation[team][id].battery<1){
            if(GlobalData::instance()->robotInformation[team][id].battery > std::clamp((battery-14)/(16.8-14),0.0,1.0))
                GlobalData::instance()->robotInformation[team][id].battery = std::clamp((battery-14)/(16.8-14),0.0,1.0);
        }
        else GlobalData::instance()->robotInformation[team][id].battery = std::clamp((battery-14)/(16.8-14),0.0,1.0);
        GlobalData::instance()->robotInformation[team][id].capacitance = std::clamp(capacitance/255.0,0.0,1.0);
        GlobalData::instance()->robotInformation[team][id].ip = mc_status.ip()!=0 ? MCip : "no ip";
        GlobalData::instance()->robotInformation[team][id].lastReceiveTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        // TODO
        GlobalData::instance()->robotInformation[team][id].imucleaned = true;

        GlobalData::instance()->robotInfoMutex.unlock();
//        qDebug() << QString::fromStdString(mc_status.DebugString());
    }
}
void ActionModule::n_recvData(){
    static QByteArray datagram;
    ZSS::New::Robot_Status pb_status;
    while(_n_recvSocket.hasPendingDatagrams()){
        // std::cout << "n_recvDatahasPendingDatagrams" << std::endl;
        // std::cout << "n_recvDatahasPendingDatagrams" << std::endl;
        QHostAddress source;
        datagram.resize(_n_recvSocket.pendingDatagramSize());
        _n_recvSocket.readDatagram(datagram.data(), datagram.size(), &source);
        auto res = pb_status.ParseFromArray(datagram.data(),datagram.size());
        if(!res){
            continue;
        }
        int team = -1;
        if(pb_status.team() == ZSS::New::Team::BLUE){
            team = PARAM::BLUE;
        }
        else if(pb_status.team() == ZSS::New::Team::YELLOW){
            team = PARAM::YELLOW;
        }else{
            continue;
        }
        int id = pb_status.robot_id();
        if(id <0 || id >= PARAM::ROBOTNUM){
            qDebug() << "wifi normal msg [id]("<< id <<") not correct" << team;
            continue;
        }
        if(source.toString() != _n_address[team][id]){
            // qDebug() << "!!!!!!!!!! got robot_status but ip not correct with multicast result";
            continue;
        }
        QDateTime UTC(QDateTime::currentDateTimeUtc());
        short wheel_vel[4];
        for (int j = 0; j < pb_status.wheel_encoder_size(); j++) {
            wheel_vel[j] = pb_status.wheel_encoder(j);
        }
        // std::ofstream outFile("wheel_vel", std::ios::out | std::ios::app); 
        // QDateTime UTCa(QDateTime::currentDateTimeUtc());
        // long long int nowTime = UTCa.toMSecsSinceEpoch();
        // outFile << nowTime << std::endl;
        // outFile << wheel_vel[0] << " " << wheel_vel[1] << " " << wheel_vel[2] << " " << wheel_vel[3] << std::endl;
        // outFile.close();
//        qDebug() << QString::fromStdString(pb_status.DebugString());
        
        
        GlobalData::instance()->robotInfoMutex.lock();

        // filter for infrared sensor , should remove if rpi version fix the bugs
        if(pb_status.infrared() >= 5){// 5ms
            GlobalData::instance()->robotInformation[team][id].infrared = true;
        }else if(pb_status.infrared() <= 0){
            GlobalData::instance()->robotInformation[team][id].infrared = false;
        }
        // float imu_data[12];
        // for (int i = 0; i < pb_status.imu_data_size(); i++){
        //     imu_data[i] = pb_status.imu_data(i);
        // }
        // if (imu_data[11] != 0){
        //     GlobalData::instance()->robotInformation[team][id].imuavailable = true;
        //     GlobalData::instance()->robotInformation[team][id].imuDir = imu_data[10] / 360 * 2*M_PI;
        //     GlobalData::instance()->robotInformation[team][id].imuRotateDir = imu_data[6] / 360 * 2*M_PI;
        //     RobotSensor::instance()->imuZero[team][id] = Normalize(GlobalData::instance()->robotInformation[team][id].imuDir - GlobalData::instance()->processRobot[0].robot[team][id].angle);
        //     // qDebug() << "imu data : " << team << id << RobotSensor::instance()->imuZero[team][id];
        // }

        // ---- 本体速度融合：把 12 个 float 原样交给桥接层 ---------------------------------
        // 轴序已从固件侧源码确认（robot-cm4/component/robot.cpp:420-459）：
        //   [0..2]=acc(m/s²) [3]=温度 [4..6]=gyro(deg/s) [7]=电压 [8..10]=姿态(deg) [11]=版本
        // 注意：此处只喂数据，不改变原来 imuDir/imuZero 那套逻辑，两者互不影响。
        if (vpbridge::VelocityBridge::instance().enabled()
                && pb_status.imu_data_size() >= 12) {
            float imu12[12];
            for (int j = 0; j < 12; j++) imu12[j] = pb_status.imu_data(j);
            vpbridge::VelocityBridge::instance().pushImu(
                team, id, imu12, 12,
                static_cast<double>(UTC.toMSecsSinceEpoch()) / 1000.0);
        }

        bool haveImu = pb_status.have_imu();
        if(haveImu) GlobalData::instance()->robotInformation[team][id].haveIMU = true;
        else{
            GlobalData::instance()->robotInformation[team][id].haveIMU = false;
            // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-1000,600),QString("not have imu:%1").arg(id).toLatin1(),COLOR_GREEN);
        }
        // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-1000,1000),QString("imu:%1").arg(haveImu).toLatin1(),COLOR_GREEN);

        if (haveImu){
            double imu_theta = pb_status.imu_theta_z() / 100.0;
            double imu_w = pb_status.imu_omega_z() / 100.0;
            GlobalData::instance()->robotInformation[team][id].imuavailable = true;
            GlobalData::instance()->robotInformation[team][id].rawImuDir = imu_theta / 360 * 2*M_PI;
            GlobalData::instance()->robotInformation[team][id].imuRotateDir = imu_w / 360 * 2*M_PI;
            const double rawImuZero = Normalize(
                GlobalData::instance()->robotInformation[team][id].rawImuDir
                - GlobalData::instance()->processRobot[0].robot[team][id].angle
            );
            updateImuZeroFiltered(team, id, rawImuZero);
            GlobalData::instance()->robotInformation[team][id].imuDir = Normalize(
                GlobalData::instance()->robotInformation[team][id].rawImuDir
                - RobotSensor::instance()->imuZero[team][id]
            );
            // qDebug() << "imu data : " << team << id << RobotSensor::instance()->imuZero[team][id];
        }
        
//        qDebug() << id << pb_status.infrared();
        GlobalData::instance()->robotInformation[team][id].flat = pb_status.flat_kick()<=60&&pb_status.flat_kick()>=0; // 13ms*5
        GlobalData::instance()->robotInformation[team][id].chip = pb_status.chip_kick()<=60&&pb_status.chip_kick()>=0;

        
        if(DEBUG_RECEIVE_TIME) {
            double id_length = 400 * id;
            // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3800),QString("id:%1").arg(id).toLatin1(),COLOR_GREEN);
            // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3950),QString("Rt:%1").arg(UTC.toMSecsSinceEpoch()-last_receive_time[team][id]).toLatin1(),COLOR_GREEN);
        }

        last_receive_time[team][id] = UTC.toMSecsSinceEpoch();
        if(NEED_SAVE_DATA && RobotSensor::instance()->MedusaOn){
            saveData(team, id, last_receive_time[team][id], wheel_vel);
        }
        GlobalData::instance()->robotInfoMutex.unlock();
            // qDebug() << "in actionmodule,n_recvdata: team=" << team << ", id=" << id << ", flat=" << GlobalData::instance()->robotInformation[team][id].flat << ", chip=" << GlobalData::instance()->robotInformation[team][id].chip;
        emit receiveRobotInfo(team, id);
    }
}
bool ActionModule::connectRadio(int id, int frq) {
    bool color;
    if(id >= 0 && id < PARAM::TEAMS) {
        zpm->loadParam(color, "ZAlert/IsYellow", false);
        team[id] = color ? PARAM::YELLOW : PARAM::BLUE;
        qDebug() << "connectRadio : " << id << (color ? "YELLOW" : "BLUE") << frq;
        sendStartPacket(id, frq);
        return true;
    } else
        qDebug() << "ERROR id in connectRadio function!";
    return false;
}

bool ActionModule::disconnectRadio(int id) {
    if(id >= 0 && id < PARAM::TEAMS) {
        team[id] = -1;
        sendSocket.disconnectFromHost();
        return true;
    } else
        qDebug() << "ERROR id in disconnectRadio function!";
    return false;
}
void ActionModule::setSimulation(bool simulation){
    IS_SIMULATION = simulation;
}
void ActionModule::sendStartPacket(int t, int frequency) {
    if(frequency < 0 || frequency > 15) {
        qDebug() << "Frequency ERROR !!!";
        return;
    }
    // this 't' is id
    QByteArray startPacketSend(TRANSMIT_START_PACKET_SIZE, 0);
    QByteArray startPacketReceive(TRANSMIT_START_PACKET_SIZE, 0);
    int freq_encode = 0;
    if(frequency < 8){
        freq_encode = frequency*4;
    }else{
        freq_encode = frequency*4+58;
    }
    startPacketSend[0] = (char)0xf0;
    startPacketSend[1] = (char)(freq_encode & 0xff);
    startPacketSend[2] = (char)(freq_encode & 0xff);
    startPacketSend[3] = (char)0x01;
    startPacketSend[4] = (char)0x02;
    int temp_value = 0;
    for(int i=0;i<TRANSMIT_START_PACKET_SIZE-1;i++){
         temp_value += startPacketSend[i];
    }
    startPacketSend[TRANSMIT_START_PACKET_SIZE-1] = (char)(temp_value & 0xff);

    startPacketReceive[0] = (char)0xf0;
    startPacketReceive[1] = (char)(freq_encode & 0xff);
    startPacketReceive[2] = (char)(freq_encode & 0xff);
    startPacketReceive[3] = (char)0x02;
    startPacketReceive[4] = (char)0x02;
    temp_value = 0;
    for(int i=0;i<TRANSMIT_START_PACKET_SIZE-1;i++){
         temp_value += startPacketReceive[i];
    }
    startPacketReceive[TRANSMIT_START_PACKET_SIZE-1] = (char)(temp_value & 0xff);

//    sendSocket.setMulticastInterface(ZNetworkInterfaces::instance()->getFromIndex(0));
//    receiveSocket.setMulticastInterface(ZNetworkInterfaces::instance()->getFromIndex(0));
    qDebug() << "start package" << startPacketSend;
    sendSocket.writeDatagram(startPacketSend, TRANSMIT_START_PACKET_SIZE, QHostAddress(radioSendAddress[t]), PORT_SEND);
    sendSocket.writeDatagram(startPacketReceive, TRANSMIT_START_PACKET_SIZE, QHostAddress(radioReceiveAddress[t]), PORT_SEND);
    std::this_thread::sleep_for(std::chrono::milliseconds(4));
    qDebug() << "Frequency:" << frequency << " Send IP:" << radioSendAddress[t] << " Receive IP:" << radioReceiveAddress[t];
}

void ActionModule::sendMiniPacket(int team , int id, ZSS::New::Robot_Command cmd){
    ZSS::New::Robot_Command_Mini mini_cmd;
    auto kickMode = cmd.kick_mode();
    auto km = ZSS::New::Robot_Command_Mini::KickMode::Robot_Command_Mini_KickMode_NONE;
    auto kdt = cmd.kick_discharge_time();
    switch (kickMode)
    {
    case (ZSS::New::Robot_Command::KickMode::Robot_Command_KickMode_KICK):
        km = ZSS::New::Robot_Command_Mini::KickMode::Robot_Command_Mini_KickMode_KICK;
        break;
    case (ZSS::New::Robot_Command::KickMode::Robot_Command_KickMode_CHIP):
        km = ZSS::New::Robot_Command_Mini::KickMode::Robot_Command_Mini_KickMode_CHIP;
        break;    
    default:
        km = ZSS::New::Robot_Command_Mini::KickMode::Robot_Command_Mini_KickMode_NONE;
        break;
    }
    mini_cmd.set_kick_mode(km);
    mini_cmd.set_kick_discharge_time(kdt);
    std::string data = mini_cmd.SerializeAsString();
    if(data.size() <= 0){
        return;
    }
    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,-200),QString("cmds size:%1").arg(data.size()).toLatin1(),COLOR_GREEN);
    for(int i = 0; i < 10; i++){
        _n_sendMiniSocket.writeDatagram(data.c_str(), data.size(), QHostAddress(_n_address[team][id]), _n_sendMiniPort);
    }
}

void ActionModule::sendLegacy(int t, ZSS::New::Robots_Command& commands) {
    // this 't' is color
    auto& socket = sendSocket;
    int id = -1;
    if(t == team[0])
        id = 0;
    else if(t == team[1])
        id = 1;
    else
        return;
    reportVec[id] = -1;
    int size = commands.command_size();
    int count = 0;
    tx.fill(0x00);
    tx[0] = 0x40;
//    qDebug() << size;
    if(!WIFI_SEND_EVENLY){
        for(int i = 0; i < size; i++) {
            auto comm_type = commands.command(i).comm_type();
            switch(comm_type) {
                case ZSS::New::Robot_Command_CommType_UDP_24L01:{
                    if(count == 4) {
                        socket.writeDatagram(tx.data(), TRANSMIT_PACKET_SIZE, QHostAddress(radioSendAddress[id]), PORT_SEND);
                        std::this_thread::sleep_for(std::chrono::microseconds(3500));
                        tx.fill(0x00);
                        tx[0] = 0x40;
                        count = 0;
                    }
                    auto command = commands.command(i);
                    encodeVelLegacy(command, this->tx, count++, id);
                    break;
                }
                case ZSS::New::Robot_Command_CommType_UDP_WIFI:{
                    auto robot_id = commands.command(i).robot_id();
                    // auto velx = commands.command(i).cmd_vel().velocity_x();
                    // auto vely = commands.command(i).cmd_vel().velocity_y();
                    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+400*robot_id,3300),QString("id:%1").arg(robot_id).toLatin1(),COLOR_GREEN);
                    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+400*robot_id,3450),QString("vx:%1").arg(velx).toLatin1(),COLOR_GREEN);
                    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+400*robot_id,3600),QString("vy:%1").arg(vely).toLatin1(),COLOR_GREEN);
                    if(robot_id<0 || robot_id>=PARAM::ROBOTNUM){
                        qDebug() << "ERROR: robot_id not correct in wifi comm mode!" << robot_id;
                        continue;
                    }
                    if(_n_address[id][robot_id] != ""){
                        ZSS::New::Robot_Command cmd;
                        cmd.CopyFrom(commands.command(i));
                        encodeWifiCmd(cmd,id/*(team)*/);
                        cmd.clear_robot_id();
                        cmd.clear_comm_type();
                        if(!isSim){
                            cmd.clear_cmd_type();
                            cmd.clear_desire_power();
                        }
                        std::string data = cmd.SerializeAsString();
                        if(data.size() <= 0){
                            qDebug() << "ERROR: wifi comm mode data size <= 0!" << (id==0?"blue":"yellow") << robot_id;
                            continue;
                        }
    //                    qDebug() << QString::fromStdString(commands.command(i).DebugString());
    //                    qDebug() << "!!!!!" << id << robot_id << _n_address[id][robot_id];
                        // auto velx = cmd.cmd_vel().velocity_x();
                        // auto vely = cmd.cmd_vel().velocity_y();
                        // std::ofstream outFile("robot_vel", std::ios::out | std::ios::app); 
                        // QDateTime UTCb(QDateTime::currentDateTimeUtc());
                        // long long int nowTime = UTCb.toMSecsSinceEpoch();
                        // outFile << nowTime << std::endl;
                        // outFile << velx << " " << vely << std::endl;
                        // outFile.close();

                        if(cmd.kick_discharge_time() > 0){
                            sendMiniPacket(id, robot_id, cmd);
                        }

                        // QString debugStr = QString::fromStdString(cmd.DebugString());
                        // QStringList lines = debugStr.split('\n');

                        // int baseY = 2000;
                        // int lineHeight = -200;

                        // for (int j = 0; j < lines.size(); ++j) {
                        //     CGeoPoint pos(-3000, baseY + j * lineHeight);
                        //     GDebugEngine::instance()->gui_debug_msg(pos, lines[j].toLatin1(), COLOR_GREEN);
                        // }
                        // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,-800),QString("cmds size:%1").arg(data.size()).toLatin1(),COLOR_GREEN);
                        
                        _n_sendSocket.writeDatagram(data.c_str(), data.size(), QHostAddress(_n_address[id][robot_id]), _n_sendPort);//segmentation fault here !!
                    }else{
    //                    qDebug() << "ERROR: address not valid but set to udp_wifi comm mode!" << (id==0?"blue":"yellow") << robot_id;
                    }
                }
            }
            if(DEBUG_SEND_TIME) {
                QDateTime UTC(QDateTime::currentDateTimeUtc());

                double id_length = 400 * i;
                GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3300),QString("id:%1").arg(i).toLatin1(),COLOR_GREEN);
                GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3450),QString("St:%1").arg(UTC.toMSecsSinceEpoch() - last_send_time[id][i]).toLatin1(),COLOR_GREEN);

                last_send_time[id][i] = UTC.toMSecsSinceEpoch();
            }
            
        }
        socket.writeDatagram(tx.data(), TRANSMIT_PACKET_SIZE, QHostAddress(radioSendAddress[id]), PORT_SEND);
        if (false) {
            QDateTime utc_time = QDateTime::fromTime_t( QDateTime::currentDateTimeUtc().toTime_t() );
            QString current_time = utc_time .toString("yyyy.MM.dd hh:mm:ss");
            GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800,-3150),QString("time : %1").arg(current_time).toLatin1(),COLOR_GREEN);
            for(int i = 0; i < PARAM::ROBOTNUM; i++) {
                double id_length = 400 * i;
                GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3300),QString("id:%1").arg(i).toLatin1(),COLOR_GREEN);
                GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3450),QString("b:%1").arg(kick_param[i].fb).toLatin1(),COLOR_GREEN);
                GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3600),QString("c:%1").arg(kick_param[i].fc).toLatin1(),COLOR_GREEN);
            }
        }
    }
    else{
        std::lock_guard<std::mutex> queuelock(queueMutex[t]);
        // std::cout << "ready to push queue" << std::endl;
        while (!sendQueue[t].empty()) {
            sendQueue[t].pop(); // 清除旧帧
        }
        sendQueue[t].push(commands);
        // std::cout << "queue pushed" << std::endl;
        queueCV[t].notify_one();
    }

}

// 单独发送单个车辆的数据
void ActionModule::sendVehicleData(int t, const ZSS::New::Robot_Command& command) {
    int id = -1;
    if(t == team[0])
        id = 0;
    else if(t == team[1])
        id = 1;
    else
        return;
    if (command.comm_type() == ZSS::New::Robot_Command_CommType_UDP_WIFI) {
        // 调用 encodeWifiCmd 对命令编码后，通过 writeDatagram 发送数据
        auto robot_id = command.robot_id();
        // auto velx = commands.command(i).cmd_vel().velocity_x();
        // auto vely = commands.command(i).cmd_vel().velocity_y();
        // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+400*robot_id,3300),QString("id:%1").arg(robot_id).toLatin1(),COLOR_GREEN);
        // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+400*robot_id,3450),QString("vx:%1").arg(velx).toLatin1(),COLOR_GREEN);
        // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+400*robot_id,3600),QString("vy:%1").arg(vely).toLatin1(),COLOR_GREEN);
        if(robot_id<0 || robot_id>=PARAM::ROBOTNUM){
            qDebug() << "ERROR: robot_id not correct in wifi comm mode!" << robot_id;
            return;
        }
        if(_n_address[id][robot_id] != ""){
            ZSS::New::Robot_Command cmd;
            cmd.CopyFrom(command);
            encodeWifiCmd(cmd,id/*(team)*/);
            cmd.clear_robot_id();
            cmd.clear_comm_type();
            cmd.clear_cmd_vel();
            std::string data = cmd.SerializeAsString();
            if(data.size() <= 0){
                qDebug() << "ERROR: wifi comm mode data size <= 0!" << (id==0?"blue":"yellow") << robot_id;
                return;
            }
//          qDebug() << QString::fromStdString(commands.command(i).DebugString());
//          qDebug() << "!!!!!" << id << robot_id << _n_address[id][robot_id];
            // QDateTime UTC(QDateTime::currentDateTimeUtc());
            // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-3500,1000),QString("comSendTime:%1").arg(UTC.toMSecsSinceEpoch()).toLatin1(),COLOR_GREEN);
            int size = data.size();
            // int size = cmd.ByteSize();
            GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,-800),QString("cmds size:%1").arg(size).toLatin1(),COLOR_GREEN);
            _n_sendSocket.writeDatagram(data.c_str(), data.size(), QHostAddress(_n_address[id][robot_id]), _n_sendPort);//segmentation fault here !!
        }else{
//          qDebug() << "ERROR: address not valid but set to udp_wifi comm mode!" << (id==0?"blue":"yellow") << robot_id;
        }
        if(DEBUG_SEND_TIME) {
            QDateTime UTC(QDateTime::currentDateTimeUtc());
            int i = robot_id;

            double id_length = 400 * i;
            GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3300),QString("id:%1").arg(i).toLatin1(),COLOR_GREEN);
            GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3450),QString("St:%1").arg(UTC.toMSecsSinceEpoch() - last_send_time[id][i]).toLatin1(),COLOR_GREEN);

            last_send_time[id][i] = UTC.toMSecsSinceEpoch();
        }
    }
}

// 如果需要一次性发送整个数据包，可以遍历所有车辆数据
void ActionModule::sendAllData(int t, const ZSS::New::Robots_Command& commands) {
    for (int i = 0; i < commands.command_size(); i++) {
        sendVehicleData(t, commands.command(i));
    }
}

void ActionModule::wifiSenderThread(int teamIndex) {
    // 定义周期时间，单位为微秒
    const std::chrono::microseconds cycleTime((int)(1000000 / PARAM::Vision::FRAME_RATE));
    
    while (true) {
        auto cycleStart = std::chrono::steady_clock::now();
        // 锁住对应队的互斥量，并等待数据到来（超时为一个周期）
        std::unique_lock<std::mutex> lock(queueMutex[teamIndex]);


        if (sendQueue[teamIndex].empty()) {
            // std::cout << "queue empty, waiting..." << std::endl;
            // QDateTime before(QDateTime::currentDateTimeUtc());
            queueCV[teamIndex].wait_for(lock, cycleTime);
            // QDateTime after(QDateTime::currentDateTimeUtc());
            // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-3500,1200),QString("wait4queueTime:%1").arg(after.toMSecsSinceEpoch()-before.toMSecsSinceEpoch()).toLatin1(),COLOR_GREEN);
        }
        
        if (!sendQueue[teamIndex].empty()) {
            // std::cout << "queue not empty, sending..." << std::endl;
            auto commands = sendQueue[teamIndex].front();
            sendQueue[teamIndex].pop();
            lock.unlock();
            
            int numVehicles = commands.command_size();
            if (numVehicles <= 1) {
                sendAllData(teamIndex, commands);
            }
            else {
                auto delayBetween = cycleTime / (numVehicles);
                int delayBetween_ms = std::chrono::duration_cast<std::chrono::milliseconds>(delayBetween).count();
                if(DEBUG_SEND_TIME) {
                    GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800,-3100),QString("SendBetweenTime:%1 ms").arg(delayBetween_ms).toLatin1(),COLOR_GREEN);
                }
                for (int j = 0; j < numVehicles; j++) {
                    sendVehicleData(teamIndex, commands.command(j));
                    if (j < numVehicles - 1) {
                        std::this_thread::sleep_for(delayBetween);
                    }
                }
            }
        }
        else {
            // std::cout << "queue empty after unlock" << std::endl;
            lock.unlock();
        }
        
        // queueCV[teamIndex].wait(lock, [&] { return !sendQueue[teamIndex].empty(); });

        // auto commands = sendQueue[teamIndex].front();
        // sendQueue[teamIndex].pop();
        // lock.unlock();

        // sendAllData(teamIndex, commands);




        // 保证整个周期的时间
        auto cycleEnd = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(cycleEnd - cycleStart);
        if (elapsed < cycleTime) {
            std::this_thread::sleep_for(cycleTime - elapsed);
        }
    }
}


void ActionModule::readData() {
    static QHostAddress address;
    static int color;
    while(true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        if(!IS_SIMULATION) {
            for (int color = PARAM::BLUE; color <= PARAM::YELLOW; color++) {
                for (int j = 0; j < PARAM::ROBOTNUM; j++ ) {
                    QDateTime UTC(QDateTime::currentDateTimeUtc());
                    qint64 current_time = UTC.toMSecsSinceEpoch();
                    if (current_time - last_receive_time[color][j] > 0.5 * VIEW_FREQUENCE * 1000 && !no_response[j]) {
                        no_response[color][j] = true;
                        GlobalData::instance()->robotInfoMutex.lock();
                        GlobalData::instance()->robotInformation[color][j].infrared = false;
                        GlobalData::instance()->robotInformation[color][j].flat = false;
                        GlobalData::instance()->robotInformation[color][j].chip = false;
                        GlobalData::instance()->robotInformation[color][j].wifiMulticast = false;
                        //GlobalData::instance()->robotInformation[color][j].battery = 0;
                        GlobalData::instance()->robotInfoMutex.unlock();
                        emit receiveRobotInfo(color, j);
                    }
                }
            }
        }
        while (receiveSocket.state() == QUdpSocket::BoundState && receiveSocket.hasPendingDatagrams()) {
            rx.resize(receiveSocket.pendingDatagramSize());
            receiveSocket.readDatagram(rx.data(), rx.size(), &address);
            color = (address.toString() == radioReceiveAddress[0]) ? team[0] : team[1];
            if (color == -1) {
                break;
            }
            auto& data = rx;
            int id = 0;
            bool infrared = false;
            bool flat = false;
            bool chip = false;
            int battery = 0;
            int capacitance = 0;
            short wheelVel[4] = {0};
            int truepower = 0;
//            qDebug() << "got data";
            if(data[0] == (char)0xff && data[1] == (char)0x02) {
                id       = (quint8)data[2];
                infrared = (quint8)data[3] & 0x40;
                flat     = (quint8)data[3] & 0x20;
                chip     = (quint8)data[3] & 0x10;
                battery  = (quint8)data[4];
                capacitance = (quint8)data[5];
                wheelVel[0] = (quint8)(data[6])*256 + (quint8)data[7];
                wheelVel[0] = wheelVel[0]>32767 ? wheelVel[0]-65535:wheelVel[0];
                wheelVel[1] = (quint8)(data[8])*256 + (quint8)data[9];
                wheelVel[1] = wheelVel[1]>32767 ? wheelVel[1]-65535:wheelVel[1];
                wheelVel[2] = (quint8)(data[10])*256 + (quint8)data[11];
                wheelVel[2] = wheelVel[2]>32767 ? wheelVel[2]-65535:wheelVel[2];
                wheelVel[3] = (quint8)(data[12])*256 + (quint8)data[13];
                wheelVel[3] = wheelVel[3]>32767 ? wheelVel[3]-65535:wheelVel[3];
                imu_dir = ((quint8)(data[14]) + 256 * (qint8)(data[15]));
                imu_rotate_vel = ((quint8)(data[16]) + 256 * (qint8)(data[17]));
                //truepower = (quint16)data[12];
                imu_dir = imu_dir > 32767 ? imu_dir - 65535 : imu_dir;
                imu_rotate_vel = imu_rotate_vel > 32767 ? imu_rotate_vel - 65535 : imu_rotate_vel;
                imu_dir = imu_dir / 100.0 * ZSS::Sim::PI / 180.0;
                imu_rotate_vel = imu_rotate_vel / 100.0 * ZSS::Sim::PI / 180.0 * 2;
                //qDebug()<<"imu_dir"<<imu_dir<<color<<id;
                GlobalData::instance()->robotInfoMutex.lock();
                GlobalData::instance()->robotInformation[color][id].rawImuDir = imu_dir;
                if(!infrared && (abs(wheelVel[0])<10 && abs(wheelVel[1])<10 && abs(wheelVel[2])<10 && abs(wheelVel[3])<10 && GlobalData::instance()->maintain[-1].robot[color][id].rotateVel<1)){
                    if(abs(imu_dir - GlobalData::instance()->processRobot[0].robot[color][id].angle) > M_PI/20 || !GlobalData::instance()->robotInformation[color][id].imucleaned){
                        const double rawImuZero = Normalize(imu_dir - GlobalData::instance()->processRobot[0].robot[color][id].angle);
                        updateImuZeroFiltered(color, id, rawImuZero);
                        RobotSensor::instance()->imuCorrect[color][id] = fmax(10,RobotSensor::instance()->imuCorrect[color][id]+1);
                    }
                    GlobalData::instance()->robotInformation[color][id].needreport = false;
                    GlobalData::instance()->robotInformation[color][id].imucleaned = true;
                    GlobalData::instance()->robotInformation[color][id].imuavailable = true;                }
                if(reportVec[color] == id ){
                    reportVec[color] = -1;
                    GlobalData::instance()->robotInformation[color][id].needreport = false;
                }
                GlobalData::instance()->robotInformation[color][id].imuDir = Normalize(imu_dir - RobotSensor::instance()->imuZero[color][id]);
                GlobalData::instance()->robotInformation[color][id].imuRotateDir = imu_rotate_vel;
                GlobalData::instance()->robotInformation[color][id].infrared = infrared;
                GlobalData::instance()->robotInformation[color][id].flat = flat;
                GlobalData::instance()->robotInformation[color][id].chip = chip;
                GlobalData::instance()->robotInformation[color][id].battery = battery/256.0;//std::min(std::max((battery - LOW_BATTERY) / (FULL_BATTERY - LOW_BATTERY), 0.0), 1.0);
                GlobalData::instance()->robotInformation[color][id].capacitance = std::min(std::max((capacitance - LOW_CAPACITANCE) / (FULL_CAPACITANCE - LOW_CAPACITANCE), 0.0), 1.0);
                GlobalData::instance()->robotInfoMutex.unlock();
//                qDebug() << id << infrared << flat << chip;
                emit receiveRobotInfo(color, id);
            }
            QDateTime UTC(QDateTime::currentDateTimeUtc());

            // if(DEBUG_RECEIVE_TIME) {
            //     double id_length = 400 * id;
            //     GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3800),QString("id:%1").arg(id).toLatin1(),COLOR_GREEN);
            //     GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3950),QString("Rt:%1").arg(UTC.toMSecsSinceEpoch()-last_receive_time[color][id]).toLatin1(),COLOR_GREEN);
            // }
            // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0,0),QString("ttttttttttttteeeeeeeeeesssssssssssssssttttttt!!!!!!!!!!").toLatin1(),COLOR_GREEN);

            // if(DEBUG_RECEIVE_TIME) {
            //     double id_length = 400 * id;
            //     GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3800),QString("id:%1").arg(id).toLatin1(),COLOR_GREEN);
            //     GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-4800+id_length,-3950),QString("Rt:%1").arg(UTC.toMSecsSinceEpoch()-last_receive_time[color][id]).toLatin1(),COLOR_GREEN);
            // }
            // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0,0),QString("ttttttttttttteeeeeeeeeesssssssssssssssttttttt!!!!!!!!!!").toLatin1(),COLOR_GREEN);
            last_receive_time[color][id] = UTC.toMSecsSinceEpoch();
            no_response[color][id] = false;
            if(NEED_SAVE_DATA){
                saveData(color, id, last_receive_time[color][id], wheelVel);
            }
        }
    }
}



QStringList ActionModule::getAllAddress(){
    return radioSendAddress2choose;
}


QString ActionModule::getRealAddress(int index){
    return radioSendAddress[index];
}


void ActionModule::changeAddress(int team, int index){
    radioSendAddress[team] = radioSendAddress2choose[index];
    radioReceiveAddress[team] = radioReceiveAddress2choose[index];
}

void ActionModule::saveData(int team, int id, qint64 time, short *wheelVel){
    std::ofstream file ("__temp__Receivedata.txt",std::ios::app);
    if(file.is_open()){
        file<<" "<<team<<" "<<id<<" "<<" "<<time<<" "<<wheelVel[0]<<" "<<wheelVel[1]<<" "<<wheelVel[2]<<" "<<wheelVel[3]<<" "<<std::endl;
        file.close();
    }
    else {
        qDebug() << "file write error";
    }
}

void ActionModule::saveCommand(int id, qint64 time, double vx, double vy, double vr){
    std::ofstream file ("__temp__SendCommands",std::ios::app);
    if(file.is_open()){
        file << id << " " << time << " " << vx <<" "<< vy << " " << vr << " " << std::endl;
        file.close();
    }
    else {
        qDebug() << "file write error";
    }
}
void encodeVelLegacy(ZSS::New::Robot_Command& command, QByteArray& tx, int num, int team) {
//    qDebug() << QString::fromStdString(command.DebugString());
//    const static qint16 V_MAX = (1 << 9) - 1;
//    const static qint16 VR_MAX = (1 << 11) - 1;
    // send back to vision module
    // num 0 ~ 3
    // id  0 ~ 15
    quint8 id = (quint8)command.robot_id();
    bool isNew;
    ZSS::ZParamManager::instance()->loadParam(isNew,QString::fromStdString(fmt::format("RobotVersion/{:02d}_New?",id)));
    double origin_vx = std::clamp(command.cmd_vel().velocity_x()*1.05, -5000.0, 5000.0);
    double origin_vy = std::clamp(command.cmd_vel().velocity_y()*1.05, -5000.0, 5000.0);
    // speedRegulation(origin_vx, origin_vy, id);
//    speedStandardization(id, isNew, origin_vx, origin_vy);
    origin_vx = origin_vx * 100.0; //m -> cm
    origin_vy = origin_vy * 100.0; //m -> cm
    bool use_dir = command.cmd_vel().use_imu();
    double origin_vr = command.cmd_vel().velocity_r();
//    double vel_hope = command.raw_power();
    double vel_hope = 0;
//    double dt = 1. / Athena::FRAME_RATE;
//    double theta = origin_vr * dt;
//    CVector v(origin_vx, origin_vy);
//    v = v.rotate(theta);

    QDateTime UTC(QDateTime::currentDateTimeUtc());
    qint64 current_time = UTC.toMSecsSinceEpoch();

    bool report = usedir? GlobalData::instance()->robotInformation[team][id].needreport || !GlobalData::instance()->robotInformation[team][id].imucleaned : false;
    report = report || (((current_time - ZActionModule::instance()->last_receive_time[team][id]) >= 3 * VIEW_FREQUENCE * 1000) && (ZSS::ZActionModule::instance()->reportVec[team] < 0));
//    if(id == 5) report = true;
    if (report && ZSS::ZActionModule::instance()->reportVec[team] == -1) {
        ZSS::ZActionModule::instance()->reportVec[team] = id;
    }
//    if (fabs(theta) > 0.00001) {
//        //            if (i==0) cout << theta << " " <<vx << " "<< vy << " ";
//        v = v * theta / (2 * sin(theta / 2));
//        origin_vx = v.x();
//        origin_vy = v.y();
//        //            if (i==0) cout << vx << " "<< vy << " " << endl;
//    }
    origin_vr = use_dir ? Normalize(origin_vr + RobotSensor::instance()->imuZero[team][id]) : origin_vr;
    qint16 vx = (qint16)(origin_vx);
    qint16 vy = (qint16)(origin_vy);
    qint16 vr = (qint16)(origin_vr * /*(command.use_dir()?650:*/160/*)*/);
//    if(use_dir && id ==15) qDebug()<<"use dir: "<<id<<"angle: "<<vr;
//    vx = limitRange(vx,(qint16)-V_MAX,V_MAX);
//    vy = limitRange(vy,(qint16)-V_MAX,V_MAX);
//    vr = limitRange(vr,(qint16)-VR_MAX,VR_MAX);
    if(NEED_SAVE_COMMAND) {
        ZSS::ZActionModule::instance()->saveCommand(id, current_time, origin_vx, origin_vy, origin_vr);
    }
    qint16 abs_vx = std::abs(vx);
    qint16 abs_vy = std::abs(vy);
    qint16 abs_vr = std::abs(vr);

    // old verision, bugs found when testing level of kick for old car

    // flat&chip m/s -> cm/s
    // quint16 speed = command.desire_power()*1000; //m -> mm
    // quint8 power = 0;
    // double send_power = 0;
    // bool kick = command.kick_mode() == ZSS::New::Robot_Command_KickMode_CHIP;

//     if(speed > 100) {
//         //    qDebug() << "getAllAddress------";
//         send_power = speed;
//         // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3000),QString("FlatPARAMTEST is running").toLatin1(),COLOR_GREEN);
//         if (!USE_LEVEL_OF_KICK) {
//             power = (quint8)speed;
//         } else {
//             if(command.kick_mode() != ZSS::New::Robot_Command_KickMode_NONE){
//                 power = quint8(std::clamp(int(kickStandardization(team, id, isNew, kick, speed, vel_hope)),0,126));
//             }
// //            GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0,200),QString("standarlized!").toLatin1());
//         }
//         if(power>127)power = 127;
//         AutoShootFit::instance()->getKickPower(power, send_power);
//     }
//    if(power>0)GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0,0),QString("kickpower:%1").arg(power).toLatin1());
//     dribble -1 ~ +1 -> -3 ~ +3

    // new version
    const qint16 power = command.desire_power()*1000; // m -> mm
    const auto kickmode = command.kick_mode();
    bool kick = command.kick_mode() == ZSS::New::Robot_Command_KickMode_CHIP;
    double discharge_time = 0;
    qint8 power_temp = 0;
    if(power > 0)
    {
        if (!USE_LEVEL_OF_KICK) {
            discharge_time = power;
        } else {
            switch (kickmode){
            case ZSS::New::Robot_Command_KickMode_CHIP:
                discharge_time = kickStandardization(team,command.robot_id(),true,true,power,power)*50;// [0-127]*50us;
                break;
            case ZSS::New::Robot_Command_KickMode_KICK:
                discharge_time = kickStandardization(team,command.robot_id(),true,false,power,power)*50;// [0-127]*50us;
                break;
            default:
                break;
            }
        }
        AutoShootFit::instance()->getKickPower(discharge_time, power);
        command.set_kick_discharge_time(discharge_time);
    }
    GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0,0),QString("kickpower:%1,discharge_time:%2").arg(power).arg(discharge_time).toLatin1());
    power_temp = quint8(std::clamp(int(discharge_time),0,126));


    qint8 dribble = command.dribble_spin() > 0.5 ? 2 : 0;
    tx[0] = (tx[0]) | (1 << (3 - num));
    tx[num * 4 + 1] = ((quint8)report << 7) | ((quint8)kick << 6) | dribble << 4 | id;
    tx[num * 4 + 2] = (vx >> 8 & 0x80) | (abs_vx & 0x7f);
    tx[num * 4 + 3] = (vy >> 8 & 0x80) | (abs_vy & 0x7f);
    tx[num * 4 + 4] = (vr >> 8 & 0x80) | (abs_vr & 0x7f);
    tx[num  + 17] = (abs_vx >> 1 & 0xc0) | (abs_vy >> 3 & 0x30) | (abs_vr >> 7 & 0x0f);
    tx[num  + 21] = 0x7f & power_temp;
    tx[num  + 21] = use_dir? (tx[num + 21] | 0x80) : tx[num  + 21];
    if (SHOW_FIT_RESULT){
        double DEBUG_X = 0;
        double DEBUG_SIZE = 40;
        double DEBUG_WEIGHT = 40;
        double DEBUG_Y_STEP = -PARAM::Field::PITCH_WIDTH / 35;
        double DEBUG_Y = PARAM::Field::PITCH_WIDTH / 2 - 500;
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 7),QString("[F]pow").toLatin1(),COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 8),QString("[F]vx").toLatin1(),COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 9),QString("[F]vy").toLatin1(),COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(DEBUG_X + (id+1)*200, DEBUG_Y + DEBUG_Y_STEP * 7),QString("%1").arg(power).toLatin1(),COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(DEBUG_X + (id+1)*200, DEBUG_Y + DEBUG_Y_STEP * 8),QString("%1").arg(vx*10).toLatin1(),COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(DEBUG_X + (id+1)*200, DEBUG_Y + DEBUG_Y_STEP * 9),QString("%1").arg(vy*10).toLatin1(),COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(DEBUG_X + (id+1)*200, DEBUG_Y + DEBUG_Y_STEP * 10),QString("%1").arg(id).toLatin1(),COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
    }
}

void encodeWifiCmd(ZSS::New::Robot_Command& cmd, int team){
    const auto power = cmd.desire_power()*1000; // m -> mm
    const auto kickmode = cmd.kick_mode();
    double discharge_time = 0;
    GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0,0),QString("kickpower:%1").arg(power).toLatin1());
    if(power > 0)
    {
        if (!USE_LEVEL_OF_KICK) {
            discharge_time = power*50;
        } else {
            switch (kickmode){
            case ZSS::New::Robot_Command_KickMode_CHIP:
                discharge_time = kickStandardization(team,cmd.robot_id(),true,true,power,power)*50;// [0-127]*50us;
                break;
            case ZSS::New::Robot_Command_KickMode_KICK:
                discharge_time = kickStandardization(team,cmd.robot_id(),true,false,power,power)*50;// [0-127]*50us;
                GDebugEngine::instance()->gui_debug_msg(CGeoPoint(0,200),QString("dict:%1").arg(discharge_time).toLatin1());
                break;
            default:
                break;
            }
        }
        if(debug_discharge_time)GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-3000,800),QString("discharge_time:%1").arg(discharge_time/50).toLatin1());
        int dribble_spin = std::clamp(cmd.dribble_spin(),0,3);
        if(cmd.dribble_spin()>0.1) cmd.set_dribble_spin(dribble_spin);
        cmd.set_kick_discharge_time(discharge_time);
        AutoShootFit::instance()->getKickPower(discharge_time, power);
    }
//    if(discharge_time>0) qDebug() << power << discharge_time;
}


namespace {
double Normalize(double angle)
{
    const double M_2PI = PARAM::Math::PI * 2;
            //    qDebug() << "getAllAddress------";

    while( angle > PARAM::Math::PI ) {
        angle -= M_2PI;
    }

    while( angle <= -PARAM::Math::PI ) {
        angle += M_2PI;
    }
    return angle;
}
//void speedRegulation(double& vx, double& vy, quint8 id) {
//    QString key = "";
//    double constant;
//    QSettings read_ini("kickparam.ini", QSettings::IniFormat);
//    key = QString("Robot%1/OPEN_SPEED").arg(id);
//    constant = read_ini.value(key).toDouble();
//    if (constant < 0.0001 || constant>100000){
//        constant = 1;
//    }
//    vx = vx * constant;
//    vy = vy * constant;
//}
double kickStandardization(int team, quint8 id, bool isNew, bool mode, quint16 power, double input_vel) {
    double new_power = 0;
    double a, b, c;
    double min_power, max_power;
    QString key = "";
    QSettings read_ini("kickparam.ini", QSettings::IniFormat);
    key = QString("Robot%1%2/%3_A").arg(id).arg(isNew ? "_New" : "").arg(mode ? "CHIP" : "FLAT");   // segmentation fault here !!!
    a = read_ini.value(key).toDouble();
    key = QString("Robot%1%2/%3_B").arg(id).arg(isNew ? "_New" : "").arg(mode ? "CHIP" : "FLAT");
    b = read_ini.value(key).toDouble();
    if(!mode){
        key = QString("Robot%1%2/%3_C").arg(id).arg(isNew ? "_New" : "").arg("FLAT");
        c = read_ini.value(key).toDouble();
    }
    key = QString("Robot%1%2/%3_MIN").arg(id).arg(isNew ? "_New" : "").arg(mode ? "CHIP" : "FLAT");
    min_power = read_ini.value(key).toDouble();
    key = QString("Robot%1%2/%3_MAX").arg(id).arg(isNew ? "_New" : "").arg(mode ? "CHIP" : "FLAT");
    max_power = read_ini.value(key).toDouble();
    new_power = mode ? (a * power + b) : (a * power * power + b * power + c);
    new_power = (std::max(min_power, std::min(new_power, max_power)));
    if (mode) { // 用于画debug
        ZActionModule::instance()->kick_param[id].cb = b;
        ZActionModule::instance()->kick_param[id].cc = c;
    }
    else {
        ZActionModule::instance()->kick_param[id].fb = b;
        ZActionModule::instance()->kick_param[id].fc = c;
    }

    return new_power;
}

void speedStandardization(quint8 id, bool isNew, double & speed_x, double & speed_y) {
    double a, b, c;
    double min_speed, max_speed;
    QString key = "";
    QSettings read_ini("kickparam.ini", QSettings::IniFormat);
    key = QString("Robot%1%2/%3_A").arg(id).arg(isNew ? "_New" : "").arg("SPEED");
    a = read_ini.value(key).toDouble();
    key = QString("Robot%1%2/%3_B").arg(id).arg(isNew ? "_New" : "").arg("SPEED");
    b = read_ini.value(key).toDouble();

    if (b<0.5 || b>1.5) {
        return;
    }

    speed_x = (a * speed_x * speed_x + b * speed_x);
    speed_y = (a * speed_y * speed_y + b * speed_y);
    // new_speed = (std::max(min_speed, std::min(new_speed, max_speed)));

}
}

}

