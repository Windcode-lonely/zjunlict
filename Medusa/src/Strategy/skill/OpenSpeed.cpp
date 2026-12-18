#include "OpenSpeed.h"
#include "CommandFactory.h"
#include "DribbleStatus.h"
#include "GDebugEngine.h"
#include "VisionModule.h"
#include "robot_power.h"
#include "parammanager.h"
#include "kickregulation.h"
#include "KickStatus.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <ctime>
#include "RobotSensor.h"


namespace  {
bool SAVE_DATA = false;
std::ofstream file;
const double maxAcc = 3000;
double SHOOT_ACCURACY;

const bool WRITE_DATA_TO_FILE = false;
const std::string TO_FILE_PATH = "../example.txt";
int last_v = 0;
int last_v1 = 0;
bool testPID = false;
}
COpenSpeed::COpenSpeed() {
    ZSS::ZParamManager::instance()->loadParam(SAVE_DATA, "ZAutoFit/TestSpeedConstant", false);
    ZSS::ZParamManager::instance()->loadParam(SHOOT_ACCURACY, "GetBall/ShootAccuracy", 5.0);
    ZSS::ZParamManager::instance()->loadParam(testPID, "CGotoPositionV2/testPID", false);
}

std::string openspeed_get_time () {
    std::time_t t = time(0);   // get time now
    tm* now = localtime(&t);
    std::string time_string = "";
    time_string = time_string + std::to_string(now->tm_year + 1900) + '-' + std::to_string(now->tm_mon + 1) + '-' + std::to_string(now->tm_mday) + '-' + std::to_string(now->tm_hour) + '-' + std::to_string(now->tm_min) + '-' + std::to_string(now->tm_sec) + "\n";
    return time_string;
}

CPlayerCommand* COpenSpeed::execute(const CVisionModule* pVision) {
    const int vecNumber = task().executor;
    const PlayerVisionT& self = pVision->ourPlayer(vecNumber);
    double Kp[4] = {61, 62, 63, 64}; // 60
    double Ki[4] = {55, 56, 57, 58}; // 50
    double Kd[4] = {0, 0, 0, 0};    // 不使用
    int num = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(num);
	double speedX = task().player.speed_x; // x方向平动速度
	double speedY = task().player.speed_y; // y方向平动速度
    double speedR = task().player.rotate_speed; // 转动速度
    double commandangle =Utils::Normalize(task().player.angle + pVision->ourPlayer(vecNumber).ImuDirBias());
    // GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(0, -100), QString("cmd angle: %1").arg(commandangle).toLatin1(), COLOR_ORANGE);
    // GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(0, -200), QString("player angle: %1").arg(Utils::Normalize(task().player.angle)).toLatin1(), COLOR_ORANGE);
    // GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(0, -300), QString("imu bias: %1").arg(pVision->ourPlayer(vecNumber).ImuDirBias()).toLatin1(), COLOR_ORANGE);
    double acc = task().player.max_acceleration; //expected acceleration
//    if(WRITE_DATA_TO_FILE) acc = 30;
    double dribblePower = 0;
    CVector localVelocity = VisionModule::Instance()->previousLocalCommand(num, 1);
    CVector commandVelocity = pVision->ourPlayer(num).Vel();
    CVector Acc = CVector(speedX, speedY) - localVelocity;
    if (fabs(acc) > 1e-4) Acc = Acc.unit()*acc;
    // if(Acc.mod() >= maxAcc/PARAM::Vision::FRAME_RATE) {Acc = Acc.unit() *  maxAcc/PARAM::Vision::FRAME_RATE; std::cout<<"[openspeed] acc is too large"<<std::endl;}
    // std::cout<<"num: "<<num<<" expected speed: "<<sqrt(speedX*speedX+speedY*speedY)<<" actual speed: "<<pVision->ourPlayer(num).RawVel().mod()<<std::endl;
    /*else*/ if(SAVE_DATA&&sqrt(speedX*speedX+speedY*speedY)>100&&pVision->ourPlayer(num).RawVel().mod()/sqrt(speedX*speedX+speedY*speedY)>0.75){
        std::ofstream file ("data/Speedconstant.txt",std::ios::app);
        if(file.is_open()){
            file<<" "<<num<<" "<<sqrt(speedX*speedX+speedY*speedY)<<" "<<pVision->ourPlayer(num).RawVel().mod()<<" "<<std::endl;
            file.close();
        }
        else {
            qDebug() << "file write error";
        }
    }
    CVector localcommand = localVelocity + Acc;
//    localcommand = localcommand.rotate(-me.RawDir());
    speedX = localcommand.x();
    speedY = localcommand.y();
    // if(task().player.flag & PlayerStatus::KICK){
    //     CGeoPoint targetPos = task().player.pos;
    //     double power = task().player.kickpower;
    //     qDebug()<<"power:"<<power;
    //     GDebugEngine::Instance()->gui_debug_x(targetPos);
    //     if(power > 6300) power = KickRegulation::instance()->regulateCheck(num, 6300, (targetPos-pVision->ourPlayer(num).Pos()).dir(), false, 5.0/180.0*M_PI);
    //     qDebug()<<"Regulation power:"<<power;
    //     KickStatus::Instance()->setKick(num, power);
    // }

    if(task().player.flag & PlayerStatus::KICK){
        double power = task().player.kickpower;
        qDebug()<<"power:"<<power;
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, 1000), QString("Force Kick").toLatin1(), 4);
        if(task().player.flag & PlayerStatus::CHIP){
            KickStatus::Instance()->setChipKick(num, power);
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, 800), QString("chip Kick").toLatin1(), 4);
        }
        else {
            KickStatus::Instance()->setKick(num, power);
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, 800), QString("flat Kick").toLatin1(), 4);
        }
    }
    if(task().player.flag & PlayerStatus::DRIBBLING || task().player.flag & PlayerStatus::DRIBBLE){
        dribblePower = 3;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, 600), QString("dribble").toLatin1(), 4);
    }

    if(WRITE_DATA_TO_FILE){
//        const PlayerVisionT& me = pVision->ourPlayer(num);
//        double frame_time = 1.0f / PARAM::Vision::FRAME_RATE;
        std::string time_string = openspeed_get_time();
        std::ofstream myfile;
        myfile.open (TO_FILE_PATH.c_str(), std::ios::app);
        // myfile.open ("example.txt");

        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), QString("     RawVel: %1").arg(me.RawVel().mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-200), QString("     Acc.mod(): %2").arg(Acc.mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-400), QString("     Accmod(): %2").arg((me.RawVel().mod() - last_v)*PARAM::Vision::FRAME_RATE).toLatin1());
        myfile << " num " << num << " mod(speedx, speedy) " << sqrt(speedX*speedX+speedY*speedY) << " RawVel.mod " << me.RawVel().mod() << " Vel.mod " << me.Vel().mod() << " speedR " << speedR << " RawRotVel " << me.RawRotVel() << " Acc.mod " << Acc.mod() << " AccMod " << (me.Vel().mod() - last_v1)*PARAM::Vision::FRAME_RATE << " IsInfraredOn " << RobotSensor::Instance()->IsInfraredOn(num) <<  " " << time_string;
        myfile.close();
        last_v = me.RawVel().mod();
        last_v1 = me.Vel().mod();

//        std::cout << time_string << " num " << num << " speedX " << speedX << " speedY " << speedY << " speedR " << speedR << " acc " << acc;
    }

    if (testPID == false){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1000), QString("No Test PID").toLatin1(), 4);
        return CmdFactory::Instance()->newCommand(CPlayerSpeedV2(num, speedX, speedY, speedR, task().player.use_dir, dribblePower));
    }else {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1000), QString("Test PID").toLatin1(), 4);
        return CmdFactory::Instance()->newCommand(CPlayerSpeedV2(num, speedX, speedY, speedR, task().player.use_dir, dribblePower, 0, Kp, Ki, Kd, true));
    }
}
