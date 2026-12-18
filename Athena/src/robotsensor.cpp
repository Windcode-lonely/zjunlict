#include "robotsensor.h"
#include "parammanager.h"
#include "actionmodule.h"
#include "globaldata.h"
#include "communicator.h"
#include <chrono>
#include <thread>
namespace  {
auto zpm = ZSS::ZParamManager::instance();
bool IMUDebug;
ZSS::New::Robots_Command command;
auto ipm = ZSS::IParamManager::instance();
double Normalize(double angle) {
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

CRobotSensor::CRobotSensor() :
    cleancount(0),
    MedusaOn(false) {
    imuend = false;
    for(int i = 0; i<PARAM::TEAMS; i++) {
        imucleaning[i] = false;
    }
}

void CRobotSensor::imuClean(int team) {
    imucleaning[team] = true;
    zpm->loadParam(IMUDebug, "IMU/IMUDebug", false);
    if(team) {
        ZSS::ZActionModule::instance()->connectRadio(team, 6);
    }
    else {
        ZSS::ZActionModule::instance()->connectRadio(team, 8);
    }
    while(!imuend){
        int i;
        if(IMUDebug) qDebug()<<"normal imu clean"<<team;
        for(i=0;i<PARAM::ROBOTNUM;i++) {
            if(MedusaOn) imucheck(team);
            if(GlobalData::instance()->processRobot[0].robot[team][i].valid){
                if(cleancount > 5){
                    GlobalData::instance()->robotInformation[team][i].needreport = false;
                    cleancount = 0;
                    continue;
                 }
                 if(IMUDebug) qDebug()<<"imu clean team"<<team<<" robot "<<i;
                 imuClean(team, i);
                 //std::this_thread::sleep_for(std::chrono::milliseconds(100));
                 cleancount++;
                 i--;
             }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
        //qDebug()<<"success clean";
    imucleaning[team] = false;
}

void CRobotSensor::imucheck(int team) {
    int i = 0;
    double commandradian;
    while(MedusaOn) {
        for(i=0;i<PARAM::ROBOTNUM;i++){
            if (!GlobalData::instance()->robotCommand[team][0].robotSpeed[i].use_dir) continue;
            commandradian = Normalize(GlobalData::instance()->processRobot[0].robot[team][i].angle - GlobalData::instance()->robotCommand[team][0].robotSpeed[i].vr);
//            imuradian = Normalize(GlobalData::instance()->processRobot[0].robot[team][i].angle - GlobalData::instance()->robotInformation[team][i].imuDir);
            if(abs(commandradian)<0.2){
                if(imuCorrect[team][i]<10) imuCorrect[team][i]++;
            }
            else imuCorrect[team][i]--;
            if(imuCorrect[team][i]>6) GlobalData::instance()->robotInformation[team][i].imucleaned = true;
            else if(imuCorrect[team][i]<3){
                GlobalData::instance()->robotInformation[team][i].needreport = true;
                GlobalData::instance()->robotInformation[team][i].imucleaned = false;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}

void CRobotSensor::testforIMU(){
    while(!imuend) {
        imuZero[0][3] = 0;
        qDebug()<<"I am coming";
        std::this_thread::sleep_for(std::chrono::seconds(4));
    }
}

void CRobotSensor::imuClean(int team, int i) {
    command.Clear();
    GlobalData::instance()->robotInformation[team][i].needreport = true ;
    auto robot_command = command.add_command();
    robot_command->set_robot_id(i);
    robot_command->set_cmd_type(ZSS::New::Robot_Command_CmdType_CMD_VEL);
    auto cmd_vel = robot_command->mutable_cmd_vel();
    cmd_vel->set_use_imu(false);
    cmd_vel->set_velocity_r(0);
    cmd_vel->set_velocity_x(0);
    cmd_vel->set_velocity_y(0);
    robot_command->set_kick_mode(ZSS::New::Robot_Command_KickMode_NONE);
    robot_command->set_desire_power(0.0);
    robot_command->set_kick_discharge_time(0.0);
    robot_command->set_dribble_spin(0.0);
    ZSS::ZActionModule::instance()->sendLegacy(team, command);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
}

void CRobotSensor::imureset(int team) {
    for(int i=0;i<PARAM::ROBOTNUM;i++) {
        GlobalData::instance()->robotInformation[team][i].imucleaned = false;
    }
}


