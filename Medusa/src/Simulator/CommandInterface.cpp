#include "CommandInterface.h"
#include "OptionModule.h"
#include <iostream>
#include "staticparams.h"
#include "parammanager.h"
#include "staticparams.h"
#include <cmath>
#include <QUdpSocket>
#include "RobotSensor.h"
#include "VisionModule.h"
#include <thread>
#include <GDebugEngine.h>
#include <fmt/format.h>
#include "SkillUtils.h"
CCommandInterface* CCommandInterface::_instance = 0;
namespace {
bool side;
bool IS_SIM = false;
bool USEIMU;
bool COMMANDDEBUG;
int SELF_PORT = 0;
int CHIP_ANGLE = 1;
int TEAM;
double IMU_ANGLE_P;
double IMU_ANGLE_I;
double IMU_ANGLE_D;
const double DEBUG_X = 0;
const double DEBUG_TEXT_LENGTH = 10.0;
const double DEBUG_TITLE = 600;
const double DEBUG_X_STEP = PARAM::Field::PITCH_LENGTH / 32;
const double DEBUG_Y = PARAM::Field::PITCH_WIDTH / 2 - 500;
const double DEBUG_Y_STEP = -PARAM::Field::PITCH_WIDTH / 35;
const double DEBUG_SIZE = 40;
const double DEBUG_WEIGHT = 40;
ZSS::New::Robots_Command robots_command;
std::thread *_thread = nullptr;
int scaledParam(const QString& key, double defaultValue, double scale = 1.0)
{
    return static_cast<int>(ZSS::ZParamManager::instance()->value(key, QVariant(defaultValue)).toDouble() * scale);
}

// Synchronize motion-limit parameters from the runtime param panel into the
// robot command protobuf. Translation values in Medusa are mm-based, which is
// numerically identical to the protobuf convention "m/s^n * 1000".
// Yaw values are rad-based in Medusa, so they are explicitly scaled by 1000.
void setChassisLimitParams(ZSS::New::Robot_Command* robotCommand)
{
    const int xyMaxAcc = scaledParam("CGotoPositionV2/MNormalAcc_New", 450*10);
    const int xyMaxDec = scaledParam("CGotoPositionV2/MNormalDec_New", 450*10);
    // New robot.cpp defaults to 1000 m/s^3, i.e. 1000 * 1000 in protobuf units.
    const int xyMaxJerk = scaledParam("CGotoPositionV2/JerkLimit", 1000*1000);

    robotCommand->set_xy_max_acc_x(xyMaxAcc);
    robotCommand->set_xy_max_acc_y(xyMaxAcc);
    robotCommand->set_xy_max_dec_x(xyMaxDec);
    robotCommand->set_xy_max_dec_y(xyMaxDec);
    robotCommand->set_xy_max_jerk_x(xyMaxJerk);
    robotCommand->set_xy_max_jerk_y(xyMaxJerk);
    robotCommand->set_yaw_max_vel(scaledParam("CGotoPositionV2/RotationSpeed_New", 15, 1000.0));
    robotCommand->set_yaw_max_acc(scaledParam("CGotoPositionV2/RotationAcc_New", 50, 1000.0));
    robotCommand->set_yaw_max_jerk(scaledParam("CGotoPositionV2/AngJerkLimit", 2000, 1000.0));
}

double Normalize(double angle)
{
    const double M_2PI = PARAM::Math::PI * 2;

    while( angle > PARAM::Math::PI ) {
        angle -= M_2PI;
    }

    while( angle <= -PARAM::Math::PI ) {
        angle += M_2PI;
    }
    return angle;
}
}

CCommandInterface::CCommandInterface(const COptionModule *pOption, QObject *parent)
    : pOption(pOption), QObject(parent),
      receiveSocket(nullptr), command_socket(nullptr) {
    bool isYellow = false;
    ZSS::ZParamManager::instance()->loadParam(SELF_PORT, "Sim/SimSelfPort", 30015);
    ZSS::ZParamManager::instance()->loadParam(CHIP_ANGLE, "Sim/ChipAngle", 45);
    ZSS::ZParamManager::instance()->loadParam(isYellow, "ZAlert/IsYellow", false);
    ZSS::ZParamManager::instance()->loadParam(IS_SIM, "Alert/IsSimulation", false);
    ZSS::ZParamManager::instance()->loadParam(side, "ZAlert/IsRight", false);
    ZSS::ZParamManager::instance()->loadParam(USEIMU, "IMU/useIMU", true);
    ZSS::ZParamManager::instance()->loadParam(COMMANDDEBUG, "Debug/CommandDebug", false);
    ZSS::ZParamManager::instance()->loadParam(IMU_ANGLE_P, "IMU/IMU_ANGLE_P", 5.0);
    ZSS::ZParamManager::instance()->loadParam(IMU_ANGLE_I, "IMU/IMU_ANGLE_I", 0.0);
    ZSS::ZParamManager::instance()->loadParam(IMU_ANGLE_D, "IMU/IMU_ANGLE_D", 0.01);
    for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
        auto res = ZSS::ZParamManager::instance()->value(QString::fromStdString(fmt::format("CommType/{:02d}_New?",i)), false).toBool();
        ROBOT_COMM_TYPE[i] = res?ZSS::New::Robot_Command_CommType_UDP_WIFI:ZSS::New::Robot_Command_CommType_UDP_24L01;
        if(res){
            qDebug() << "ROBOT_COMM_TYPE[" << i << "] = " << ROBOT_COMM_TYPE[i];
        }
    }
    TEAM = isYellow ? PARAM::YELLOW : PARAM::BLUE;
    command_socket = new QUdpSocket();
    receiveSocket = new QUdpSocket();
    receiveSocket->bind(QHostAddress::AnyIPv4, ZSS::Athena::CONTROL_BACK_RECEIVE[TEAM], QUdpSocket::ShareAddress);
    _thread = new std::thread([ & ] {receiveInformation();});
    _thread->detach();
}

CCommandInterface::~CCommandInterface(void) {
    delete receiveSocket;
    delete command_socket;
    delete _thread;
    //delete _pServerIf;
}

void CCommandInterface::setSpeed(int num, double dribble, double vx, double vy, double vr, bool use_dir) {
    setSpeed(num, dribble, vx, vy, vr, use_dir, 0, 0);
}

void CCommandInterface::setSpeed(int num, double dribble, double vx, double vy, double vr, bool use_dir, double ax, double ay) {
    int number = num;
    if (number < 0 || number > PARAM::Field::MAX_PLAYER - 1) {
        //std::cout << "Robot Number Error in Simulator setSpeed" << number<< std::endl;
        return;
    }
    commands[number].dribble_spin = dribble;
    commands[number].velocity_x = vx/1000.0;
    commands[number].velocity_y = vy/1000.0;
    commands[number].velocity_r = vr;
    commands[number].use_dir = use_dir;
    commands[number].acceleration_x = ax/1000.0;
    commands[number].acceleration_y = ay/1000.0;
    // commands[number].compVel_x = compVel_x/1000.0;
    // commands[number].compVel_y = compVel_y/1000.0;
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, (num-8)*150), fmt::format("CommandInterface.cpp {}: CMDvx: {:4.2f}, CMDvy: {:4.2f}, CMDvr: {:4.2f}",num,vx,vy,vr).c_str(), COLOR_GREEN);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1000, -4700), QString("[set] id:%1 vx:%2 vy:%3 vr:%4 use:%5").arg(num).arg(vx, 0, 'f', 0).arg(vy, 0, 'f', 0).arg(vr, 0, 'f', 2).arg(use_dir ? 1 : 0).toLatin1(), COLOR_GREEN);

}
// 用于调试车轮PID参数 added by lhc Apr. 13 2024
void CCommandInterface::setPIDSpeed(int num, double dribble, double vx, double vy, double vr,double* Kp, double* Ki, double* Kd, bool use_dir) {
    int number = num;
    if (number < 0 || number > PARAM::Field::MAX_PLAYER - 1) {
        //std::cout << "Robot Number Error in Simulator setSpeed" << number<< std::endl;
        return;
    }
    commands[number].dribble_spin = dribble;
    commands[number].velocity_x = vx/1000.0;
    commands[number].velocity_y = vy/1000.0;
    commands[number].velocity_r = vr;
    commands[number].use_dir = use_dir;
    commands[number].Kd = Kd;
    commands[number].Ki = Ki;
    commands[number].Kp = Kp;
    commands[number].use_pid = true;
}

void CCommandInterface::setKick(int num, double kp, double cp) {
    int number = num;
    if (number < 0 || number > PARAM::Field::MAX_PLAYER - 1) {
        //std::cout << "Robot Number Error in Simulator setKick" << std::endl;
        return;
    }
    commands[number].flat_kick = kp/1000.0;
    commands[number].chip_kick = cp/1000.0;
}
void CCommandInterface::sendCommands() {
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-400,-200),"COMMAND_VALID : ",COLOR_GRAY);
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-216+i*13,-200),VisionModule::Instance()->ourPlayer(i).Valid()?"1":"0",COLOR_GRAY);
        if(!VisionModule::Instance()->ourPlayer(i).Valid()){
            continue;
        }
        auto robot_command = robots_command.add_command();
        robot_command->set_robot_id(i);
        robot_command->set_comm_type(ROBOT_COMM_TYPE[i]);
        setChassisLimitParams(robot_command);
        const auto& visionRobot = VisionModule::Instance()->ourPlayer(i);
        const CVector localRawVisionVel = visionRobot.RawVelUnfiltered().rotate(-visionRobot.Dir());
        robot_command->set_raw_vision_vel_x(static_cast<int>(localRawVisionVel.x()));
        robot_command->set_raw_vision_vel_y(static_cast<int>(localRawVisionVel.y()));
        robot_command->set_vision_source(4);
        robot_command->set_dribble_mode(commands[i].dribble_spin);
        robot_command->set_cmd_type(ZSS::New::Robot_Command::CmdType::Robot_Command_CmdType_CMD_VEL);
        auto robot_cmd_vel = robot_command->mutable_cmd_vel();
        robot_cmd_vel->set_velocity_x((int)(commands[i].velocity_x*1000)); // mm/s
        robot_cmd_vel->set_velocity_y((int)(commands[i].velocity_y*1000));
        robot_cmd_vel->set_velocity_r((int)(commands[i].velocity_r*1000));
        robot_cmd_vel->set_acceleration_x((int)(commands[i].acceleration_x*1000)); // mm/s^2
        robot_cmd_vel->set_acceleration_y((int)(commands[i].acceleration_y*1000));
        // robot_cmd_vel->set_compvel_x(commands[i].compVel_x);
        // robot_cmd_vel->set_compvel_y(commands[i].compVel_y);
        robot_command->set_dribble_spin((int)(commands[i].dribble_spin));
        if(/*USEIMU && */commands[i].use_dir){
            robot_cmd_vel->set_use_imu(true);
            robot_command->add_angle_pid((int)(IMU_ANGLE_P*1000));
            robot_command->add_angle_pid((int)(IMU_ANGLE_I*1000));
            robot_command->add_angle_pid((int)(IMU_ANGLE_D*1000));
            if(side){
                robot_cmd_vel->set_imu_theta((int)((Normalize(commands[i].velocity_r+PARAM::Math::PI))*1000));
                robot_cmd_vel->set_velocity_r((int)((Normalize(commands[i].velocity_r + PARAM::Math::PI))*1000));
            }
            else{
                robot_cmd_vel->set_imu_theta((int)((Normalize(commands[i].velocity_r))*1000));
                robot_cmd_vel->set_velocity_r((int)((Normalize(commands[i].velocity_r))*1000));
            }
            
        }
        else {
            robot_cmd_vel->set_use_imu(false);
            robot_cmd_vel->set_velocity_r((int)(commands[i].velocity_r*1000));
        }
        //qDebug()<<"command use_dir: "<<robot_command->use_dir();
        if(commands[i].dribble_spin >=1){
            GDebugEngine::Instance()->gui_debug_arc(VisionModule::Instance()->ourPlayer(i).RawPos(),5,0,360,COLOR_BLACK);
        }
        if(commands[i].flat_kick > 0.001) { //flat kick
            //qDebug()<<"id: "<<i<<commands[i].flat_kick;
            robot_command->set_kick_mode(ZSS::New::Robot_Command::KickMode::Robot_Command_KickMode_KICK);
            robot_command->set_desire_power(commands[i].flat_kick);
        }
        else if(commands[i].chip_kick > 0.001) {
            robot_command->set_kick_mode(ZSS::New::Robot_Command::KickMode::Robot_Command_KickMode_CHIP);
            robot_command->set_desire_power(commands[i].chip_kick);
        }else{
            robot_command->set_kick_mode(ZSS::New::Robot_Command::KickMode::Robot_Command_KickMode_NONE);
        }
    }
    if(COMMANDDEBUG){
        showCommands();
    }
    int size = ::robots_command.ByteSize();
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-800),fmt::format("COMMAND SIZE: {}",size).c_str(),COLOR_GREEN);
    QByteArray data(size, 0);
    ::robots_command.SerializeToArray(data.data(), size);
    command_socket->writeDatagram(data.data(), size, QHostAddress(ZSS::LOCAL_ADDRESS), ZSS::Athena::CONTROL_SEND[TEAM]);
//    qDebug() << QString::fromStdString(::robots_command.DebugString());
    ::robots_command.Clear();
    memset(commands,0,sizeof(RobotCommand)*PARAM::Field::MAX_PLAYER);
}

void CCommandInterface::receiveInformation() {
    ZSS::New::Robot_Status robot_status;
    QByteArray datagram;
    QHostAddress address;
    quint16 udp_port;
    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        while (receiveSocket->state() == QUdpSocket::BoundState && receiveSocket->hasPendingDatagrams()) {
            datagram.resize(receiveSocket->pendingDatagramSize());
            receiveSocket->readDatagram(datagram.data(), datagram.size(), &address, &udp_port);
            robot_status.ParseFromArray(datagram, datagram.size());
            auto&& id = robot_status.robot_id();
            if(!robot_status.have_imu())GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000,4000),QString("%1 not have imu!!!").arg(id).toLatin1(), COLOR_YELLOW,40,40);
            else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000,4200),QString("have imu %1").arg(id).toLatin1(), COLOR_YELLOW,40,40);
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000, 3000), robot_status.DebugString().c_str(), COLOR_YELLOW,40,40);
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800, 2000),QString("robot %1 has packet").arg(id).toLatin1(), COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
            if(!(id >= 0 && id < PARAM::Field::MAX_PLAYER)) {
                qDebug() << "ERROR received error robot id in command interface." << id;
                continue;
            }
            auto& msg = RobotSensor::Instance()->robotMsg[id];
            msg._mutex.lock();
            msg.infrared = robot_status.infrared();
            msg.haveIMU = robot_status.have_imu();
            msg.battery = robot_status.battery();
            msg.chip_kick = robot_status.chip_kick() ? 5 : (msg.chip_kick);
            msg.flat_kick = robot_status.flat_kick() ? 5 : (msg.flat_kick);
            msg._mutex.unlock();
//            qDebug() << address << udp_port << id << msg.infrared
//                     << msg.chip_kick
//                     << msg.flat_kick;
        }
    }
}

CCommandInterface* CCommandInterface::instance(const COptionModule *pOption) {
    if(_instance == 0)
        _instance = new CCommandInterface(pOption);
    return _instance;
}

void CCommandInterface::destruct() {
    if(_instance)
        delete _instance;
}

void CCommandInterface::showCommands(){

    QString ID = "ID";
    QString Velocity_X = "VX";
    QString Velocity_Y = "VY";
    QString Velocity_R = "VR";
    QString Kick_Power = "KP";
    QString Chip_Power = "CP";
    QString Use_Dir = "UD";
    QString isDribbling = "DRI";
    QString interTime = "IT";

    QTextStream ID_stream(&ID);
    QTextStream Velocity_X_stream(&Velocity_X);
    QTextStream Velocity_Y_stream(&Velocity_Y);
    QTextStream Velocity_R_stream(&Velocity_R);
    QTextStream Kick_Power_stream(&Kick_Power);
    QTextStream Chip_Power_stream(&Chip_Power);
    QTextStream Use_Dir_stream(&Use_Dir);
    QTextStream isDribbling_stream(&isDribbling);
    QTextStream interTime_stream(&interTime);

    for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
        ID_stream << qSetFieldWidth(6) << i;
        Velocity_X_stream << qSetFieldWidth(6) << QString::number(commands[i].velocity_x*1000,'f',0);
        Velocity_Y_stream << qSetFieldWidth(6) << QString::number(commands[i].velocity_y*1000,'f',0);
        Velocity_R_stream << qSetFieldWidth(6) << QString::number(commands[i].velocity_r,'f',2);
        Kick_Power_stream << qSetFieldWidth(6) << QString::number(commands[i].flat_kick*1000,'f',0);
        Chip_Power_stream << qSetFieldWidth(6) << QString::number(commands[i].chip_kick*1000,'f',0);
        isDribbling_stream << qSetFieldWidth(6) << QString::number(commands[i].dribble_spin,'f',0);
        Use_Dir_stream << qSetFieldWidth(6) << (commands[i].use_dir ? "1" : "0");
        double _t = ZSkillUtils::instance()->getOurInterTime(i);
        interTime_stream << qSetFieldWidth(6) << ((_t > 9990) ? (QString("nan")) : (QString::number(_t,'f',2)));
    }
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * -1), ID.toLatin1() , COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 0), Velocity_X.toLatin1() , COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 1), Velocity_Y.toLatin1() , COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 2), Velocity_R.toLatin1() , COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 3), Kick_Power.toLatin1() , COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 4), Chip_Power.toLatin1() , COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 5), Use_Dir.toLatin1() , COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 6), isDribbling.toLatin1() , COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X , DEBUG_Y + DEBUG_Y_STEP * 7), interTime.toLatin1() , COLOR_YELLOW, DEBUG_WEIGHT, DEBUG_SIZE);
}
