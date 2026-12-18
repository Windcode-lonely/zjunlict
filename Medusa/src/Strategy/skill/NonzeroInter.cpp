#include "NonzeroInter.h"
#include "GDebugEngine.h"
#include <VisionModule.h>
#include "skill/Factory.h"
#include <utils.h>
#include <DribbleStatus.h>
#include "BallSpeedModel.h"
#include <RobotSensor.h>
#include <KickStatus.h>
#include "KickDirection.h"
#include "PlayInterface.h"
#include "TaskMediator.h"
#include "CMmotion.h"
#include "SkillUtils.h"
#include "Compensate.h"
#include "ShootModule.h"
#include "kickregulation.h"
#include <algorithm>
#include "staticparams.h"
#include "parammanager.h"
#include <fmt/format.h>
#include <CommandFactory.h>


namespace {
    auto zpm = ZSS::ZParamManager::instance();
    const double DEBUG_TEXT_HIGH = 50*10;
    bool IF_DEBUG = true;
    int dangercnt = 0;
    CGeoPoint DangerPoint;
    int dangerflag = 0;
    int lastdangerflag = 0;
    bool USE_IMU = true;
    PlayerCapabilityT CAPABILITY;
    double ang_p;
    double ang_i;
    double ang_d;
    double MAX_ROTATION_SPEED;
    CVector getNoneZeroSpeed(double time_ball_point, CGeoPoint final, const PlayerVisionT& me, int& mode);
    double getNoneZeroTime(CGeoPoint final, const PlayerVisionT& me);
    bool use_imu[PARAM::Field::MAX_PLAYER] = {};
}

CNonzeroInter::CNonzeroInter():_state(NOTHING) {
    ZSS::ZParamManager::instance()->loadParam(CAPABILITY.maxAccel        ,"NonzeroInter/MaxAcc"   ,450*10);//450*10
    ZSS::ZParamManager::instance()->loadParam(CAPABILITY.maxSpeed        ,"NonzeroInter/MaxSpeed" ,400*10);//400*10
    ZSS::ZParamManager::instance()->loadParam(CAPABILITY.maxAngularAccel ,"NonzeroInter/RotationAcc"  ,15 );
    ZSS::ZParamManager::instance()->loadParam(CAPABILITY.maxAngularSpeed ,"NonzeroInter/RotationSpeed",15 );
    ZSS::ZParamManager::instance()->loadParam(CAPABILITY.maxDec          ,"NonzeroInter/MGoalieDec"   ,600*10);
    ZSS::ZParamManager::instance()->loadParam(CAPABILITY.maxAngularDec   ,"NonzeroInter/RotationAcc"  ,15 );
    ZSS::ZParamManager::instance()->loadParam(ang_p, "NonzeroInter/angP", 10);//5
    ZSS::ZParamManager::instance()->loadParam(ang_i, "NonzeroInter/angI", 0.05);//0.05
    ZSS::ZParamManager::instance()->loadParam(ang_d, "NonzeroInter/angD", 5);//8
    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_SPEED,"NonzeroInter/MaxRotateSpeed",15);
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        ZSS::ZParamManager::instance()->loadParam(use_imu[i], QString("IMU/use_imu%1").arg(i), false);
    }

    _lastCycle = 0;
    ang_pid.set_param(ang_p, ang_i, ang_d, -MAX_ROTATION_SPEED, MAX_ROTATION_SPEED);
}

void CNonzeroInter::plan(const CVisionModule* pVision) {
    // new call
    if (pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1) {
        _state = CNonzeroInter::NOTHING;
    }
    TaskT myTask(task());
    const int robotNum = task().executor;
    double resetflag = task().player.kickpower;  //使用该接口判断是否重置dangercnt
    auto& self = pVision->ourPlayer(robotNum);
    const MobileVisionT& ball = pVision->ball();
    const CVector me2Ball = ball.RawPos() - self.RawPos();


    targetPoint = task().player.pos;//目标点
    const int kick_flag = task().player.kick_flag;
    needkick = kick_flag & PlayerStatus::KICK;//是否需要射出球
    needforcekick = kick_flag & PlayerStatus::FORCE_KICK;
    chip = kick_flag & PlayerStatus::CHIP;//是否挑射
    needdribble = kick_flag & PlayerStatus::DRIBBLE;
    ballplacement = kick_flag & PlayerStatus::NOT_AVOID_PENALTY;

    int enemyNum = task().ball.Sender;  //敌方
    const PlayerVisionT& enemy = pVision->theirPlayer(enemyNum);
    const PlayerVisionT& theirBestPlayer = pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer());
    auto ball_vel_dir = pVision->ball().Vel().dir();
    auto ball_valid = pVision->ball().Valid();
    auto ball_pos = ball_valid ? pVision->ball().RawPos() : pVision->ball().Pos();
    CGeoSegment ball_line = getBallLine(pVision, ball_pos);                     
    CGeoPoint target_pos = ball_pos;                                                

    int mode = 0;

    danger = true;                                    
    if(checkCollision(pVision,robotNum, self.Pos())){       
        danger = false;
    }

    // if(self.Vel().mod()<200){
    //     _state = CNonzeroInter::GOTO; 
    //     myTask.player.pos = ZSkillUtils::instance()->getOurInterPoint(robotNum);;
    //     myTask.player.angle = me2Ball.dir();
    //     myTask.player.flag |= PlayerStatus::ALLOW_DSS;
    //     setSubTask(PlayerRole::makeItGoto(robotNum, myTask.player.pos, myTask.player.angle,myTask.player.flag));
    // }
    // else 
        if (danger) {    
        _state = CNonzeroInter::DANGER;          
        const MobileVisionT Ball = pVision->ball();
        double delT = -9999;
        CGeoPoint testPoint = Ball.Pos();
        double deltalength = 25;
        for (int index = 0; index < 25; index++) {
            if (dangercnt >= 6) {                    
                target_pos = DangerPoint;
                target_pos = aviodCollision(pVision, robotNum, target_pos);
                if(target_pos.x() != DangerPoint.x() || target_pos.y() != DangerPoint.y())
                GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, PARAM::Math::PI/1.5), "Collision!!!!!!!", COLOR_GREEN);
                if (IF_DEBUG) {
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-250 * 10, -160 * 10), QString("DangerPoint : %1, %2")
                                                        .arg(DangerPoint.x())
                                                        .arg(DangerPoint.y())
                                                        .toLatin1(), 0);
                }
                break;
            }

            testPoint = target_pos + Utils::Polar2Vector(deltalength * index, Ball.Vel().dir());
            // double dis = pow(testPoint.x() - theirBestPlayer.Pos().x(), 2) + pow(testPoint.y() - theirBestPlayer.Pos().y(), 2);
            // double r = pow(300, 2);
            // if (dis < r) {
            //     break;
            // }
            // if (fabs(testPoint.x()) > (fabs(theirBestPlayer.Pos().x())-200) && !(target_pos == testPoint) && (testPoint.x()*theirBestPlayer.Pos().x()>=0)) {
            //     break;
            // }

            double time_ball_to_testpoint = BallSpeedModel::Instance()->timeForDist(Ball.Pos().dist(testPoint), pVision);
            double time_car_to_testPoint = getNoneZeroTime(testPoint, self);

            if (time_ball_to_testpoint - time_car_to_testPoint > delT && time_ball_to_testpoint - time_car_to_testPoint < 0) {  
                delT = time_ball_to_testpoint - time_car_to_testPoint;
                target_pos = testPoint;
                DangerPoint = testPoint;
                dangerflag = index;
            }

            if (IF_DEBUG) {
                GDebugEngine::Instance()->gui_debug_x(testPoint, 0);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5500, -500 + index * 200), QString("index : %1")
                                                    .arg(index)
                                                    .toLatin1(), 0);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4200, -500 + index * 200), QString("carT : %1")
                                                    .arg(time_car_to_testPoint)
                                                    .toLatin1(), 0);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -500 + index * 200), QString("ballT : %1")
                                                    .arg(time_ball_to_testpoint)
                                                    .toLatin1(), 0);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1400, -500 + index * 200), QString("deltT : %1")
                                                    .arg(-time_car_to_testPoint + time_ball_to_testpoint)
                                                    .toLatin1(), 0);
            }
        }

        if (IF_DEBUG) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -3800), QString("dangercnt : %1")   
                                                .arg(dangercnt)
                                                .toLatin1(), 0);
        }
        if ((lastdangerflag == dangerflag) && dangerflag != 0) {
            dangercnt++;
        } else {
            dangercnt = 0;
        }
        lastdangerflag = dangerflag;
        double time_ball_point = BallSpeedModel::Instance()->timeForDist(ball_pos.dist(target_pos), pVision);
        time_ball_point < 0 ? 9999 : time_ball_point;
        rushSpeed = getNoneZeroSpeed(time_ball_point, target_pos, self, mode).rotate(-self.Dir());
        double ang_factor = 2;
        rushDir = target_pos.dist(self.Pos()) > 20 
                            ? ((ball_pos - self.Pos()).unit() * ang_factor + (target_pos - self.Pos()).unit()).dir()
                            : ball_vel_dir + PARAM::Math::PI;
        if (self.Pos().dist(ball_pos) < PARAM::Vehicle::V2::PLAYER_SIZE) {
            rushDir = ball_vel_dir + PARAM::Math::PI;
        }
        // DribbleStatus::Instance()->setDribbleCommand(robotNum, 3);
        // if (pVision->ourPlayer(robotNum).Dir() < M_PI / 2.0 && pVision->ourPlayer(robotNum).Dir() > -M_PI / 2.0) {   //是否踢？
        //     KickStatus::Instance()->setKick(robotNum, 3700);
        // }
        if (IF_DEBUG) {
            GDebugEngine::Instance()->gui_debug_line(target_pos, target_pos + Utils::Polar2Vector(100, rushDir));
        }

    }
    else{
        _state = NOTHING;
        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Stop", COLOR_YELLOW);
        // setSubTask(PlayerRole::makeItStop(robotNum, PlayerStatus::ALLOW_DSS));
        myTask.player.pos = ZSkillUtils::instance()->getOurInterPoint(robotNum);;
        myTask.player.angle = me2Ball.dir();
        myTask.player.flag |= PlayerStatus::ALLOW_DSS;
        setSubTask(PlayerRole::makeItGoto(robotNum, myTask.player.pos, myTask.player.angle,myTask.player.flag));
    }
    if(resetflag == 0){
        dangercnt = 0;
    }
    
    _laststate = _state;
    _lastCycle = pVision->getCycle();
    CStatedTask::plan(pVision);
}

CPlayerCommand* CNonzeroInter::execute(const CVisionModule* pVision) {
    if (_state != CNonzeroInter::DANGER) return subTask()->execute(pVision);
    CCommandFactory* pCmdFactory = CmdFactory::Instance();
    const int vecNumber = task().executor;
    // DribbleStatus::Instance()->setDribbleCommand(vecNumber, 3);
    auto& self = pVision->ourPlayer(vecNumber);
    bool use_imu_flag = USE_IMU && use_imu[vecNumber];
    double rotVel = use_imu_flag? Utils::Normalize(rushDir + pVision->ourPlayer(vecNumber).ImuDirBias()) : ang_pid.control(Utils::Normalize(rushDir - self.Dir()));
    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNumber,
                                                  rushSpeed.x(),
                                                  rushSpeed.y(),
                                                  rotVel/*Utils::Normalize(2 - task().player.dirBias)*/,
                                                  use_imu_flag,
                                                  2));
}

CGeoSegment CNonzeroInter::getBallLine(const CVisionModule* pVision, const CGeoPoint& ball) {
    CGeoSegment ball_line(ball, BallSpeedModel::Instance()->posForTime(9999, pVision));
    GDebugEngine::Instance()->gui_debug_line(ball_line.start(), ball_line.end(), COLOR_GREEN);
    return ball_line;
}

bool CNonzeroInter::checkCollision(const CVisionModule* pVision, const int robotNum, CGeoPoint me_pos){
    if(Utils::InOurPenaltyArea(me_pos, 200) || Utils::InTheirPenaltyArea(me_pos, 200)) return true;
    double stop_dis = 200;//400                                                                                      
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(me_pos.dist(pVision->theirPlayer(i).Pos()) <= stop_dis){
            return true;
        }
        if(me_pos.dist(pVision->ourPlayer(i).Pos()) <= stop_dis && i != robotNum){
            return true;
        }
    }
    return false;
}

CGeoPoint CNonzeroInter::aviodCollision(const CVisionModule* pVision, const int robotNum, CGeoPoint& target_pos){   
    if(Utils::InOurPenaltyArea(target_pos, 200)) target_pos = Utils::MakeOutOfOurPenaltyArea(target_pos, 200);
    if(Utils::InTheirPenaltyArea(target_pos, 200)) target_pos = Utils::MakeOutOfTheirPenaltyArea(target_pos, 200);
    double stop_dis = 200;                                                                                         
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(target_pos.dist(pVision->theirPlayer(i).Pos()) <= stop_dis){
            target_pos = Utils::MakeOutOfCircle(pVision->theirPlayer(i).Pos(), PARAM::Vehicle::V2::PLAYER_SIZE, target_pos, stop_dis);
        }
        if(target_pos.dist(pVision->ourPlayer(i).Pos()) <= stop_dis && i != robotNum){
            target_pos = Utils::MakeOutOfCircle(pVision->ourPlayer(i).Pos(), PARAM::Vehicle::V2::PLAYER_SIZE, target_pos, stop_dis);
        }
    }
    return target_pos;
}

namespace{

double getNoneZeroTime(CGeoPoint final, const PlayerVisionT& me){
    CVector me2target = final - me.Pos();
    double startVel = me.Vel() * me2target.unit();
    double wasteVel = me.Vel() * me2target.unit().rotate(M_PI/2.0);
    double t = (-startVel + sqrt(pow(startVel, 2.0) + 2 * CAPABILITY.maxAccel * me2target.mod())) / CAPABILITY.maxAccel;
    return t;
}

CVector getNoneZeroSpeed(double time_ball_point, CGeoPoint final, const PlayerVisionT& me, int& mode) {
    CVector me2target = final - me.Pos();
    double startVel = me.Vel() * me2target.unit();
    double wasteVel = me.Vel() * me2target.unit().rotate(M_PI/2.0);
    double factor = 0;
    if (time_ball_point < 1) factor = 0;//time_ball_factor;
    double needacc = (me2target.mod() - startVel * time_ball_point) * 2 * std::exp(factor * time_ball_point) / pow(time_ball_point, 2.0);
    double endVel = needacc * time_ball_point + startVel;
//    wasteVel
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-180*10),QString("time: %1").arg(time_ball_point).toLatin1(),0);
    if (endVel <= CAPABILITY.maxSpeed && needacc <= CAPABILITY.maxAccel){
        if(IF_DEBUG) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-170*10),QString("OKK: %1").arg(needacc).toLatin1(),0);
        }
        needacc = needacc * 1.1;
        mode = 1;
    }
    else if(needacc <= CAPABILITY.maxAccel){
        if(IF_DEBUG) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-170*10),QString("ODK: %1").arg(needacc).toLatin1(),0);
        }
        needacc = pow(startVel-CAPABILITY.maxSpeed, 2.0) / (2.0 * CAPABILITY.maxSpeed*time_ball_point-me2target.mod());
        mode = 2;
    }
    else{
        if(IF_DEBUG) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-170*10),QString("FUCK: %1").arg(needacc).toLatin1(),0);
        }
//        needacc = CAPABILITY.maxAccel;
        mode = 3;
    }
    needacc = 1.1 * (me2target.mod() - startVel * time_ball_point) * 2 * std::exp(factor * time_ball_point) / pow(time_ball_point, 2.0);
    CVector crossVel = (startVel + needacc / PARAM::Vision::FRAME_RATE) * me2target.unit();
    CVector paralVel = std::copysign(std::fmax(std::abs(wasteVel) - CAPABILITY.maxAccel / PARAM::Vision::FRAME_RATE, 0), wasteVel) * me2target.unit().rotate(M_PI/2.0);
    if(IF_DEBUG) {
        GDebugEngine::Instance()->gui_debug_line(me.Pos(),me.Pos() + crossVel, COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(),me.Pos() + paralVel, COLOR_RED);
    }
    return  crossVel + paralVel;
}

}