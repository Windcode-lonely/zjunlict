#include <fmt/core.h>
#include "kickregulation.h"
#include "staticparams.h"
#include "Global.h"
#include "GDebugEngine.h"
#include "RobotSensor.h"
#include "parammanager.h"

namespace  {
double ROLL_FRICTION_RADIO[2] = {1.05, 1.28};
double HIGH_REGULATION_RADIO = 3.75;
double DRIBBLE_POWER_RADIO = 1;
double FLAT_KICK_MAX = 6300.0;
bool IS_SIMULATION = false;
bool KICK_DEBUG = true;
bool IS_RIGHT = false;
bool DEBUG_PRINT = true;
double coef4Robot = 0.0;
double coef4Ball = 0.0;
double coef4Chip = 0.8;
double chipDegree = 45.0;
double coef4RealVel = 0.3;
double coef4RealRotVel = 0.5;
const double DRIBBLE_CHIP_DIR = 50.0 * PARAM::Math::PI / 180.0;
double CHIP_POWER_PRECISION = 50;
double last_dirError = PARAM::Math::PI / 2;
bool useBallNotatMidCompensate = true;
double judgeRotateDirectionThreshold = 0.4;
double compensateAngleValue = atan2(210, 4000);
double rollingvel = 100;
int delayFrame = 2;
}

CKickRegulation::CKickRegulation(): needDirHistory(2), needBallVelHistory(2), rotateVelHistory(4)
{
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    if(IS_SIMULATION)delayFrame = 0;    // 仿真无需延时
    ZSS::ZParamManager::instance()->loadParam(KICK_DEBUG, "KickRegulation/Debug", true);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_PRINT, "Debug/KickRegulation", false);
    ZSS::ZParamManager::instance()->loadParam(ROLL_FRICTION_RADIO[0], "KickRegulation/lowPowerRadio", 1.05);
    ZSS::ZParamManager::instance()->loadParam(ROLL_FRICTION_RADIO[1], "KickRegulation/HighPowerRadio", 1.28);
    ZSS::ZParamManager::instance()->loadParam(HIGH_REGULATION_RADIO, "KickRegulation/HighRadio4Vx/Vy", 3.75);
    ZSS::ZParamManager::instance()->loadParam(DRIBBLE_POWER_RADIO, "KickRegulation/dribblePowerRadio", 1.0);
    ZSS::ZParamManager::instance()->loadParam(FLAT_KICK_MAX, "Shoot/FlatKickMax", 6300.0);
    ZSS::ZParamManager::instance()->loadParam(IS_RIGHT, "ZAlert/IsRight", false);

    ZSS::ZParamManager::instance()->loadParam(coef4Robot, "KickRegulation/coef4Robot", 0.8);
    ZSS::ZParamManager::instance()->loadParam(coef4Ball, "KickRegulation/coef4Ball", 0.2);
    ZSS::ZParamManager::instance()->loadParam(coef4Chip, "KickRegulation/coef4Chip", 0.65);
    ZSS::ZParamManager::instance()->loadParam(coef4RealVel, "KickRegulation/coef4RealVel", 0.5);
    ZSS::ZParamManager::instance()->loadParam(coef4RealRotVel, "KickRegulation/coef4RealRotVel", 0.5);
    ZSS::ZParamManager::instance()->loadParam(chipDegree, "KickRegulation/chipDegree", 45.0);
    ZSS::ZParamManager::instance()->loadParam(CHIP_POWER_PRECISION, "KickRegulation/chipPowerPrecision", 50.0);//100mm
    ZSS::ZParamManager::instance()->loadParam(rollingvel, "KickRegulation/rollingVel", 20.0);
    if(IS_SIMULATION)rollingvel = 0; // 仿真中无需考虑球的滚动对平动的影响
}

// 机器人给球带来的影响速度
CVector CKickRegulation::getRobotSupportVel(int player, bool forceDebug){
    auto& me = vision->ourPlayer(player);
    auto& ball = vision->ball();
    static double lastDir = me.RawDir();
    double rotVel = ((IS_SIMULATION || !RobotSensor::Instance()->IsIMUAvailable(player))  ? (1-coef4RealRotVel)*me.RotVel()+coef4RealRotVel*me.RawRotVel() : me.ImuRotateVel());
    // rotVel = Utils::Normalize(me.RawDir()-lastDir)*PARAM::Vision::FRAME_RATE;
    // const auto meDir = me.Dir();//my direction
    // double compensateAngle = (rotVel * delayFrame / PARAM::Vision::FRAME_RATE - 1/2.0*200*pow(delayFrame / PARAM::Vision::FRAME_RATE,2));
    const double dt = delayFrame / PARAM::Vision::FRAME_RATE;
    double compensateAngle = rotVel * dt - 0.5 * std::copysign(200.0, rotVel) * dt * dt;
    if (fabs(rotVel) < 1e-6 || rotVel * compensateAngle < 0) compensateAngle = 0;
    if(rotVel*compensateAngle < 0)compensateAngle = 0;
        double meDir = me.RawDir() + (fabs(rotVel) > 2 ? compensateAngle : 0);
    // double meDir = me.RawDir() + pow((fabs(rotVel) / 9), 2) * compensateAngle; //?怎么这里还有 - mly 2026.5.17
    const auto ballVel = vision->ball().Vel();// ball velocity from vision
    const auto raw_ballVel = vision->ball().RawVel();
    //??? PLAYER_CENTER_TO_BALL_CENTER is not constant value 
    // const auto temp_rotateSupport = Utils::Polar2Vector(1,meDir)*((1-coef4RealRotVel)*me.RotVel()+coef4RealRotVel*me.RawRotVel())*PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;



    // const auto temp_rotateSupport = Utils::Polar2Vector(1,meDir)*me.ImuRotateVel()*PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;    // 大小对的, 但是方向沿机器人朝向, 在下一行修正
    // // const CVector temp_rotateSupport = (ball.RawPos() - me.RawPos()) * me.ImuRotateVel();
    // const auto rotateSupport = CVector(-temp_rotateSupport.y(),temp_rotateSupport.x()); // 将rotateSupport旋转90度, 得到正确的方向
    // //calculate ball rotate velocity contribute to robot, coeficent: coef4RealRotVel

    double l = sqrt(pow(23,2)+pow(96,2));
    double merotvel = (IS_SIMULATION || !RobotSensor::Instance()->IsIMUAvailable(player))  ? (1-coef4RealRotVel)*me.RotVel()+coef4RealRotVel*me.RawRotVel() : me.ImuRotateVel();
    double ct = 0.23515097 * (merotvel>0 ? 1 : -1);
    const auto temp_rotateSupport = Utils::Polar2Vector(1,meDir)*merotvel*l;    // 大小对的, 但是方向沿机器人朝向, 在下一行修正
    // const CVector temp_rotateSupport = (ball.RawPos() - me.RawPos()) * me.ImuRotateVel();
    const auto rotateSupport = CVector(-temp_rotateSupport.y(),temp_rotateSupport.x()).rotate(ct) + (Utils::Polar2Vector(rollingvel,meDir)*merotvel).rotate(PARAM::Math::PI/2); // 将rotateSupport旋转90度, 得到正确的方向
    //calculate ball rotate velocity contribute to robot, coeficent: coef4RealRotVel

    // GDebugEngine::Instance()->gui_debug_msg(
    //     CGeoPoint(-2280, 20), 
    //     fmt::format("RS x:{:.1f} y:{:.1f} angle:{:.1f}", 
    //                 rotateSupport.x(), 
    //                 rotateSupport.y(), 
    //                 rotateSupport.dir() * 180.0 / PARAM::Math::PI).c_str(), 
    //     COLOR_CYAN
    // );

    double rotateTime = 1.6; // 26.4.8, mly, 额外的旋转补偿系数
    if(IS_SIMULATION) rotateTime = 1.0;
    const auto meSupportVel = ((1-coef4RealVel)*me.Vel()+coef4RealVel*me.RawVel())+rotateSupport * rotateTime;
    //calculate ball flat velocity plus rotate velocity contribute to robot, coeficent: coef4RealVel
    
    const auto temp_meSupportVel = meSupportVel.rotate(-meDir); // 将meSupportVel转换到机器人坐标系
    const auto ball_vel = vision->ball().Valid() ? ballVel : meSupportVel;
    const auto temp_ballVel = ball_vel.rotate(-meDir);  // 将ballVel转换到机器人坐标系
    if(DEBUG_PRINT || forceDebug){
        const auto drawStart1 = me.Pos()+CVector(-300,300);
        // GDebugEngine::Instance()->gui_debug_line(drawStart1,drawStart1+0.2*ballVel,COLOR_BLUE);
        GDebugEngine::Instance()->gui_debug_line(drawStart1,drawStart1+0.2*rotateSupport,COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_line(drawStart1,drawStart1+0.2*meSupportVel,COLOR_PURPLE);
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2400),QString("coef4RealRotVel:%1").arg(coef4RealRotVel).toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2200),QString("coef4RealVel:%1").arg(coef4RealVel).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2000),QString("meRotVel:%1").arg(me.RotVel()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1800),QString("meRawRotVel:%1").arg(me.RawRotVel()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1600),QString("meVel:%1").arg(me.Vel().mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1400),QString("meRawVel:%1").arg(me.RawVel().mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1200),QString("ballvel:%1").arg(ballVel.mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1000),QString("rawballvel:%1").arg(raw_ballVel.mod()).toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,800),QString("meDir:%1").arg(meDir).toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,600),QString("ball valid:%1").arg(vision->ball().Valid()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,100),QString("rotatevel:%1").arg(merotvel).toLatin1());
        if(lastDir!=me.RawDir())GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,300),QString("rotDir:%1").arg((fabs(rotVel) > 2 ? rotVel * delayFrame / PARAM::Vision::FRAME_RATE - 1/2.0*200*pow(delayFrame / PARAM::Vision::FRAME_RATE,2) : 0)).toLatin1());
        if(lastDir!=me.RawDir())GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-100),QString("visionW:%1").arg(Utils::Normalize(me.RawDir()-lastDir)*PARAM::Vision::FRAME_RATE).toLatin1());
    }
    lastDir = me.RawDir();
    //??? temp_ballVel.x() is not used in the following code
    // return CVector(temp_meSupportVel.x()*coef4Robot,temp_ballVel.y()*coef4Ball+temp_meSupportVel.y()*coef4Robot).rotate(meDir);
    return CVector(temp_meSupportVel.x()*coef4Robot+temp_ballVel.x()*coef4Ball,temp_ballVel.y()*coef4Ball+temp_meSupportVel.y()*coef4Robot).rotate(meDir);  // 转回世界坐标系
}

/**
 * @deprecated this function seems never to be called
 */
bool CKickRegulation::regulate(int player, const CGeoPoint& target, double& needBallVel, double& playerDir, bool isChip) {
    auto& ball = vision->ball();
    auto& kicker = vision->ourPlayer(player);

    if (std::fabs(kicker.Dir() - playerDir) > PARAM::Math::PI / 2 ) {
        return false;
    }

    double originVel = needBallVel;
    double vel2targetDir;
    double tanVel2Target;
    double paralVel2Target;
    double ballRotVel;
//    if (ball.Valid()) {
//        vel2targetDir = Utils::Normalize(ball.RawVel().dir() - playerDir);
//        tanVel2Target = ball.RawVel().mod() * std::sin(vel2targetDir);
//        paralVel2Target = ball.RawVel().mod() * std::cos(vel2targetDir);
//        ballRotVel = 0;
//    } else {
        vel2targetDir = Utils::Normalize(kicker.RawVel().dir() - playerDir);
        tanVel2Target = kicker.RawVel().mod() * std::sin(vel2targetDir);//车相对于目标点的切向速度
        paralVel2Target = kicker.RawVel().mod() * std::cos(vel2targetDir);//车在与目标点连线上的速度
        ballRotVel = kicker.ImuRotateVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;//在吸球的情况下球的旋转线速度
//    }


    CVector originDirVector = CVector(needBallVel,0).rotate(playerDir);
    GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + originDirVector, COLOR_WHITE);
    //速度合成
    //1. 切向补偿
    double tanVelCompensate = (tanVel2Target + ballRotVel);// * std::cos(vel2targetDir));
    tanVelCompensate *= std::abs(kicker.ImuRotateVel()) / 1.5;
    //todo!!!! tanvel dir is wrong!!!
    //paralVel2Target -= ballRotVel * std::sin(vel2targetDir);
    if(false){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), QString("kicker_vel: %1  ballrot_vel: %2").arg(kicker.RawVel().mod()).arg(ballRotVel).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -200), QString("tan_vel: %1  paral_vel: %2").arg(tanVelCompensate).arg(paralVel2Target).toLatin1());
    }
//    if (isChip && !IS_SIMULATION) {
//        tanVelCompensate *= 1;
//    }

    //2. 连线方向补偿
    if (IS_SIMULATION) {
        paralVel2Target = 0;
    } else {
        if (isChip) {
            needBallVel = std::sqrt(9800.0 * needBallVel/ (2 * std::tan(DRIBBLE_CHIP_DIR)));//挑球需要把距离换算为x方向速度
            needBallVel = (-paralVel2Target + std::sqrt(paralVel2Target * paralVel2Target + 2 * originVel * 9800.0 / std::tan(DRIBBLE_CHIP_DIR))) / 2;//利用补偿前后vy = vx*tan50不变来计算t，根据路程(originVel)计算补偿后的vx，一元二次方程中，两个根一正一负，取正值
        }
        else {//some trick
            needBallVel -= paralVel2Target;
//            if (needBallVel / std::fabs(tanVelCompensate) < HIGH_REGULATION_RADIO) {
//                needBallVel *= ROLL_FRICTION_RADIO[1];
//            } else {
//                needBallVel *= ROLL_FRICTION_RADIO[0];
//            }
        }
    }

    //4. 力度合成及调整
    needBallVel = std::sqrt(std::pow(needBallVel, 2) + std::pow(tanVelCompensate, 2));
    if (!(IS_SIMULATION || isChip)) {
        needBallVel *= DRIBBLE_POWER_RADIO;
    }
    if (isChip) {
        needBallVel = 2 * std::pow(needBallVel, 2) * std::tan(DRIBBLE_CHIP_DIR) / 9800.0;
    }
    
    //3. 角度合成及调整
    double compensateDir = std::atan2(tanVelCompensate, needBallVel);
    playerDir -= compensateDir;
    
//    needBallVel = needBallVel > 6000 ? 6000 : needBallVel;
//    //射门时力度特例
//    if (Utils::InTheirPenaltyArea(target, 0)) {
//        needBallVel = std::max(6500.0, needBallVel);
//    }

    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-200, -200), QString("CALCREGU").toLatin1(), COLOR_YELLOW);
    if (KICK_DEBUG) {
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + CVector(5000,0).rotate(kicker.Dir()));
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + CVector(5000,0).rotate(kicker.Dir() + 3 * PARAM::Math::PI / 180), COLOR_GRAY);
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + CVector(5000,0).rotate(kicker.Dir() - 3 * PARAM::Math::PI / 180), COLOR_GRAY);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -3500) * (IS_RIGHT ? -1 : 1), QString("vy: %1  vx: %2  rotV: %3  v: %4").arg(paralVel2Target).arg(tanVel2Target).arg(kicker.RotVel()).arg(vel2targetDir).toLatin1(),COLOR_ORANGE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -3300) * (IS_RIGHT ? -1 : 1), QString("oV: %1   V: %2").arg(originVel).arg(needBallVel).toLatin1(),COLOR_ORANGE);
        CVector dirVector = CVector(needBallVel,0).rotate(playerDir);
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + dirVector, COLOR_YELLOW);//调整后角度方向
        CVector tanVel2TargetVector = CVector(tanVelCompensate,0).rotate(originDirVector.dir()-PARAM::Math::PI/2.0);// (target - kicker.Pos()).rotate(-PARAM::Math::PI/2.0) / (target - kicker.Pos()).mod() * tanVelCompensate;
        CVector paralVel2TargetVector = CVector(paralVel2Target,0).rotate(originDirVector.dir());// (target - kicker.Pos())/ (target - kicker.Pos()).mod() * paralVel2Target;
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + tanVel2TargetVector, COLOR_PURPLE);//切向补偿
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + paralVel2TargetVector, COLOR_GREEN);//连线方向补偿
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + kicker.RawVel(), COLOR_RED);
    }

    return true;
}

CVector CKickRegulation::predictWithKickPower(const int player,const double kickPower, const bool isChip, bool forceDebug) {
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-200, -400), QString("CALCREGU in predictWithKickPower").toLatin1(), COLOR_YELLOW);
    auto& me = vision->ourPlayer(player);
    auto meSupportVel = getRobotSupportVel(player, forceDebug);
    if(!isChip){
        return meSupportVel+Utils::Polar2Vector(kickPower,me.Dir());
    }
    meSupportVel = 0.5*meSupportVel;
    double rotVel = ((IS_SIMULATION || !RobotSensor::Instance()->IsIMUAvailable(player)) ? (1-coef4RealRotVel)*me.RotVel()+coef4RealRotVel*me.RawRotVel() : me.ImuRotateVel());
    // double compensateAngle = (rotVel * delayFrame / PARAM::Vision::FRAME_RATE - 1/2.0*200*pow(delayFrame / PARAM::Vision::FRAME_RATE,2));
    const double dt = delayFrame / PARAM::Vision::FRAME_RATE;
    double compensateAngle = rotVel * dt - 0.5 * std::copysign(200.0, rotVel) * dt * dt;
    if (fabs(rotVel) < 1e-6 || rotVel * compensateAngle < 0) compensateAngle = 0;
    if(rotVel*compensateAngle < 0)compensateAngle = 0;
    double meDir = me.RawDir() + (fabs(rotVel) > 2 && fabs(rotVel) < 4 ? compensateAngle : 0);
    const auto RkickVx = std::sqrt(kickPower*coef4Chip*PARAM::Physics::G*1000/(2*std::tan(chipDegree/180.0*M_PI)));
    const auto RkickVz = RkickVx*std::tan(chipDegree/180.0*M_PI);
    const auto floatTime = 2*RkickVz/(PARAM::Physics::G*1000);
    const auto float2d = (meSupportVel+Utils::Polar2Vector(RkickVx,meDir))*floatTime;
    if(forceDebug){
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(2000,meDir), COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(2000,me.RawDir()), COLOR_RED);
        const auto drawStart1 = me.Pos()+CVector(300,300);
        // GDebugEngine::Instance()->gui_debug_line(drawStart1,drawStart1+0.2*Utils::Polar2Vector(RkickVx,meDir),COLOR_BLUE);
        GDebugEngine::Instance()->gui_debug_line(drawStart1,drawStart1+0.2*meSupportVel,COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_line(drawStart1,drawStart1+float2d,COLOR_PURPLE);
    }
    return float2d*(1/coef4Chip);
}

double CKickRegulation::predict(const int player,const double needBallVelMod,const bool isChip,double& predictDir){
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-200, -600), QString("CALCREGU in predict").toLatin1(), COLOR_YELLOW);
    if(!RobotSensor::Instance()->IsInfraredOn(player)){
        return 0.0;
    }
    auto& me = vision->ourPlayer(player);
    const auto meSupportVel = getRobotSupportVel(player);
    if(!isChip){
        const auto ballVel = vision->ball().Vel();
        const auto belta = std::abs(Utils::Normalize(ballVel.dir()-me.Dir()));
        const double a = meSupportVel.mod();
        const double b = needBallVelMod;
        const auto cos_belta = std::cos(belta);
        const auto realKickMod = 2*(a*cos_belta+std::sqrt(std::max(0.0,a*a*cos_belta*cos_belta+b*b-a*a)));
        if(b*b - a*a*std::sin(belta)*std::sin(belta)) {
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-200, -700), QString("warning: negative in predict REGU sqrt").toLatin1(), COLOR_YELLOW);
        }
        const auto predictVel = meSupportVel+Utils::Polar2Vector(realKickMod,me.Dir());
        predictDir = predictVel.dir();
        return realKickMod;
    }
    return 0.0;
}

CVector CKickRegulation::getRegulateFlatVel(const int player, double needBallVel, double needDir) {
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-200, -800), QString("CALCREGU in getRegulateFlatVel").toLatin1(), COLOR_YELLOW);
    auto& me = vision->ourPlayer(player);
    // const auto ballVel = vision->ball().Vel();
    const double needVel = needBallVel;
    const CVector originBallVelNeed = Utils::Polar2Vector(needVel,needDir);
    const auto meDir = me.Dir();
    CVector meSupportVel = getRobotSupportVel(player);
    CVector kickVel = originBallVelNeed + (-meSupportVel);//希望的射球速度
    if (DEBUG_PRINT) {
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + meSupportVel, COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + originBallVelNeed, COLOR_ORANGE);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + kickVel, COLOR_BLUE);
    }
    return kickVel;
}


double CKickRegulation::regulateCheck(int player, double needBallVel, double needDir, bool isChip, double tolerance, bool isTurnAroundBall, bool forceDebug) {
    auto& me = vision->ourPlayer(player);
    if (std::fabs(Utils::Normalize(me.Dir() - needDir)) > PARAM::Math::PI / 2) {
        if(DEBUG_PRINT || forceDebug) {
            const auto drawStart = me.Pos() + CVector(300, 500);
            GDebugEngine::Instance()->gui_debug_msg(drawStart, "Kr:incorrect direction", COLOR_GREEN);
        }
        return 0.0;
    }
    if(!isChip){
        const auto ballVel = vision->ball().Vel();
        const double needVel = needBallVel;
        const CVector originBallVelNeed = Utils::Polar2Vector(needVel,needDir);
        static double lastDir = me.RawDir();
        double rotVel = ((IS_SIMULATION || !RobotSensor::Instance()->IsIMUAvailable(player))  ? (1-coef4RealRotVel)*me.RotVel()+coef4RealRotVel*me.RawRotVel() : me.ImuRotateVel());
        // if(player == 7) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500, -300), QString("IMU?:%1, %2").arg(RobotSensor::Instance()->IsIMUAvailable(player)).arg(me.ImuRotateVel()).toLatin1());
        // double rotVel = (1-coef4RealRotVel)*me.RotVel()+coef4RealRotVel*me.RawRotVel();
        lastDir = me.RawDir();
        // rotVel = Utils::Normalize(me.RawDir()-lastDir)*PARAM::Vision::FRAME_RATE;
        // const auto meDir = me.RawDir();
        // double compensateAngle = (rotVel * delayFrame / PARAM::Vision::FRAME_RATE - 1/2.0*200*pow(delayFrame / PARAM::Vision::FRAME_RATE,2));
        const double dt = delayFrame / PARAM::Vision::FRAME_RATE;
        double compensateAngle = rotVel * dt - 0.5 * std::copysign(200.0, rotVel) * dt * dt;
        if (fabs(rotVel) < 1e-6 || rotVel * compensateAngle < 0) compensateAngle = 0;
        if(rotVel*compensateAngle < 0)compensateAngle = 0;
        // double meDir = me.RawDir() + (fabs(rotVel) > 2 ? compensateAngle : 0);
        double meDir = me.RawDir() + pow((fabs(rotVel) / 12.0), 0.1) * compensateAngle; // 26.4.10, mly, 防止上一行写法出现的补偿角跳
        if(player == 7) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500, -300), QString("rotVel:%1, meDir:%2, compensateAngle:%3").arg(rotVel).arg(meDir).arg(compensateAngle).toLatin1());
        // bool isCompensated = fabs(rotVel) > 2; // old
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6000, -20), fmt::format("RawDir:{:.2f}° Compensate:{} CompAngle:{:.2f}° meDir:{:.2f}°", me.RawDir()/M_PI*180, isCompensated ? "Yes" : "No", compensateAngle/M_PI*180, meDir/M_PI*180).c_str());
        
        // //calculate ball velocity by vision data and robot data
        CVector meSupportVel = getRobotSupportVel(player, forceDebug);
        // // if (isTurnAroundBall) meSupportVel = CVector(0,0); // should not use -- 2023.7.9 France
        // const CVector kickVel = originBallVelNeed + (-meSupportVel);//希望的射球速度
        const CVector kickVel = getRegulateFlatVel(player, needBallVel, needDir);

        const CVector kickVel_real = Utils::Polar2Vector(kickVel.mod(), meDir);//实际的射球速度
        const CVector calculateBallVel = kickVel_real + meSupportVel;//出球后加上惯性的球速
        // const double dirError = Utils::Normalize(calculateBallVel.dir() - originBallVelNeed.dir());
        // const double dirError = Utils::Normalize(meDir - kickVel.dir());
        const double dirError = std::abs(Utils::Normalize(meDir - kickVel.dir()));
        if(DEBUG_PRINT || forceDebug){
            GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(2000,meDir), COLOR_YELLOW);
            GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(2000,me.RawDir()), COLOR_RED);
            const auto drawStart = me.Pos()+CVector(300,300);
            // GDebugEngine::Instance()->gui_debug_line(drawStart,drawStart+0.2*kickVel,COLOR_BLUE);
            GDebugEngine::Instance()->gui_debug_line(drawStart,drawStart+0.2*meSupportVel,COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_line(drawStart,drawStart+0.2*originBallVelNeed,COLOR_PURPLE);
            // GDebugEngine::Instance()->gui_debug_msg(drawStart,fmt::format("KrE:{:.1f}°",(Utils::Normalize(meDir - kickVel.dir()))/M_PI*180).c_str(),COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_msg(drawStart, fmt::format("KrE:{:.1f}° meDir:{:.2f} kickDir:{:.2f}° RawTarget:{:.2f}° supportVelDir:{:.2f}°", (Utils::Normalize(meDir - kickVel.dir()))/M_PI*180, meDir/M_PI*180, kickVel.dir()/M_PI*180, needDir/M_PI*180, meSupportVel.dir()/M_PI*180).c_str(), COLOR_GREEN);        
            }
        double merotvel = (IS_SIMULATION || !RobotSensor::Instance()->IsIMUAvailable(player))  ? (1-coef4RealRotVel)*me.RotVel()+coef4RealRotVel*me.RawRotVel() : me.ImuRotateVel();
        // if(tolerance < 3/180.0 * M_PI){
        //     if(fabs(merotvel) < 3) tolerance = 1.3 / 180 * M_PI;
        //     else tolerance = 2.3 / 180 * M_PI;
        // }

        const bool in_tolerance = std::abs(dirError)<tolerance || (std::abs(dirError) < 1.2*tolerance && std::abs(last_dirError) < 1.2*tolerance );
        if(DEBUG_PRINT || forceDebug) {
            const auto drawStart = me.Pos() + CVector(300, 500);
            GDebugEngine::Instance()->gui_debug_msg(drawStart, QString("Kr tolerance:%1 %2").arg(tolerance/M_PI*180).arg(in_tolerance).toLatin1(), COLOR_GREEN);
        }
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(2000, meDir), COLOR_ORANGE);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(2000, kickVel.dir()), COLOR_BLUE);
        last_dirError = dirError;
        if(in_tolerance){ 
            //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1200),QString("tolerance:%1").arg(tolerance).toLatin1());
            // std::cout << "dirError:" << dirError << "\n" << "last_dirError" << last_dirError << " \ntolerance:" << tolerance << endl ;
            if(kickVel.mod() > 1.2 * needBallVel)
                return 1.2 * needBallVel;
            else if(kickVel.mod() < 0.8 * needBallVel)
                return 0.8 * needBallVel;
            return kickVel.mod();
        }
        return 0.0;
    }
    // dichotomy to find the best kick power
    double power_min = needBallVel*0.8;
    double power_max = std::min(1.2*4300.0,needBallVel*1.2);

    double best_power = 0.0;
    double best_dir_err = M_PI;
    for(double power = power_min; power < power_max; power += CHIP_POWER_PRECISION) {
        auto predictVel = predictWithKickPower(player,power,true);
        double dirErr = std::abs(Utils::Normalize(needDir - predictVel.dir()));
        if(dirErr < best_dir_err && dirErr < tolerance) {
            best_power = power;
            best_dir_err = dirErr;
        }
    }
    predictWithKickPower(player, best_power, true, forceDebug);
    return best_power;
}

// 预测出球速度（返回朝向）
double CKickRegulation::getBallVel(int player, double& needBallVel, double needDir, bool forceDebug) {
    auto& me = vision->ourPlayer(player);
    const auto ballVel = vision->ball().Vel();
    const double needVel = needBallVel;
    const CVector originBallVelNeed = Utils::Polar2Vector(needVel,needDir);
    static double lastDir = me.RawDir();
    double rotVel = ((IS_SIMULATION || !RobotSensor::Instance()->IsIMUAvailable(player))  ? (1-coef4RealRotVel)*me.RotVel()+coef4RealRotVel*me.RawRotVel() : me.ImuRotateVel());
    lastDir = me.RawDir();
    // rotVel = Utils::Normalize(me.RawDir()-lastDir)*PARAM::Vision::FRAME_RATE;
    // const auto meDir = me.RawDir();
    double compensateAngle = (rotVel * delayFrame / PARAM::Vision::FRAME_RATE - 1/2.0*200*pow(delayFrame / PARAM::Vision::FRAME_RATE,2));
    if(rotVel*compensateAngle < 0)compensateAngle = 0;
    double meDir = me.RawDir() + (fabs(rotVel) > 2 && fabs(rotVel) < 4 ? compensateAngle : 0);
    // double meDir = me.RawDir() + pow((fabs(rotVel) / 9), 2) * compensateAngle; // same, mly
    // //calculate ball velocity by vision data and robot data
    CVector meSupportVel = getRobotSupportVel(player, forceDebug);
    // // if (isTurnAroundBall) meSupportVel = CVector(0,0); // should not use -- 2023.7.9 France
    // const CVector kickVel = originBallVelNeed + (-meSupportVel);//希望的射球速度
    const CVector kickVel = getRegulateFlatVel(player, needBallVel, needDir);

    const CVector kickVel_real = Utils::Polar2Vector(kickVel.mod(), meDir);//实际的射球速度
    const CVector calculateBallVel = kickVel_real + meSupportVel;//出球后加上惯性的球速
    // const double dirError = Utils::Normalize(calculateBallVel.dir() - originBallVelNeed.dir());
    // const double dirError = Utils::Normalize(meDir - kickVel.dir());
    const double dirError = std::abs(Utils::Normalize(meDir - kickVel.dir()));
    if(DEBUG_PRINT || forceDebug){
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(2000,meDir), COLOR_YELLOW);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(2000,me.RawDir()), COLOR_RED);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(2000,calculateBallVel.dir()), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_x(me.Pos() + Utils::Polar2Vector(2000,calculateBallVel.dir()), COLOR_GREEN);
        // const auto drawStart = me.Pos()+CVector(300,300);
        // GDebugEngine::Instance()->gui_debug_line(drawStart,drawStart+0.2*kickVel,COLOR_BLUE);
        // GDebugEngine::Instance()->gui_debug_line(drawStart,drawStart+0.2*meSupportVel,COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_line(drawStart,drawStart+0.2*originBallVelNeed,COLOR_PURPLE);
        // GDebugEngine::Instance()->gui_debug_msg(drawStart,fmt::format("KrE:{:.1f}°",(Utils::Normalize(meDir - kickVel.dir()))/M_PI*180).c_str(),COLOR_GREEN);
    }
    if(kickVel.mod() > 1.2 * needBallVel)
        needBallVel = 1.2 * needBallVel;
    else if(kickVel.mod() < 0.8 * needBallVel)
        needBallVel = 0.8 * needBallVel;
    else needBallVel = kickVel.mod();
    return calculateBallVel.dir();
}

// 加上补偿角度，避免机器人转不到位
double CKickRegulation::getRegulateAngle(int player) {
    // if (!needCompensateAngle) {
    //     return 0.0;
    // }
    auto& me = vision->ourPlayer(player);
    double rotVel = (IS_SIMULATION || !RobotSensor::Instance()->IsIMUAvailable(player)) ? (1 - coef4RealRotVel) * me.RotVel() + coef4RealRotVel * me.RawRotVel() : me.ImuRotateVel();
    constexpr double ROT_VEL_DEADBAND = 0.2;
    if (fabs(rotVel) > ROT_VEL_DEADBAND) getBallRotateDirection[player] = rotVel > 0 ? 1 : -1;
    if (getBallRotateDirection[player] == 0) return 0.0;
    double factor = getBallRotateDirection[player] < 0 ? 1.0 : 0.95;
    return getBallRotateDirection[player] * compensateAngleValue * factor;
}

double CKickRegulation::getZbreakRegulateAngle(int player) {
    // if (!needCompensateAngle) {
    //     return 0.0;
    // }
    auto& me = vision->ourPlayer(player);
    rotateDirection = me.RawRotVel() > 0 ? 1 : -1; // 旋转方向
    double factor = rotateDirection < 0 ? 1.0 : 0.95;
    return rotateDirection * (PARAM::Math::PI/180*6) * factor * 1.0;
}

double CKickRegulation::getRegulateTouchPower(double needpower, double alpha, double beta, double inVel, double e, bool isChip) {
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-200, -1200), QString("CALCREGU in getRegulateTouchPower").toLatin1(), COLOR_YELLOW);
    double touch_power = needpower;
    double inVel_t = inVel * sin(beta-alpha);
    double inVel_n = inVel * cos(beta-alpha);
    double ball_m = 0.046;
    if(!isChip){
        double outVel_t = e * inVel_t;
        double outVel_n = 0 * inVel_n;
        double outVel_pow = std::pow(outVel_t, 2) + std::pow(outVel_n, 2);
        double ball_E = ball_m * outVel_pow / 2;
        double ball_needE = ball_m * std::pow(needpower, 2) / 2;
        double touch_W = ball_needE - ball_E;
        touch_power = std::sqrt(2 * touch_W / ball_m);
    }
    touch_power *=0.98;
    return touch_power;
}
