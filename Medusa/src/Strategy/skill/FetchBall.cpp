#include "FetchBall.h"
#include "GDebugEngine.h"
#include <VisionModule.h>
#include "RobotSensor.h"
#include "skill/Factory.h"
#include <utils.h>
#include <DribbleStatus.h>
#include "TaskMediator.h"
#include "SkillUtils.h"
#include "CircleMotionV2.h"
#include "parammanager.h"

namespace {
const int verbose = true;
double SHOOT_ACCURACY = 2 * PARAM::Math::PI / 180;
int fraredOn = 0;
int fraredOff = 0;
bool lastInfered = false;
constexpr double DEBUG_TEXT_HIGH = 50;
int BPFraredOn = 60;
CGeoPoint ballLast = CGeoPoint(0,0);
const double pushSpeed = 1000;
bool WEAK_DRIBBLE_FETCH = true;
bool isSim;
bool USE_VISION_FRARED;
bool FETCH_USE_KICK;
}

CFetchBall::CFetchBall(){
    ZSS::ZParamManager::instance()->loadParam(BPFraredOn, "GetBall/FraredBuffer", 30);
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    ZSS::ZParamManager::instance()->loadParam(WEAK_DRIBBLE_FETCH, "GetBall/WeakDribbleFetch", false);
    ZSS::ZParamManager::instance()->loadParam(USE_VISION_FRARED,"Alert/UseVisionFrared",false);
    ZSS::ZParamManager::instance()->loadParam(FETCH_USE_KICK, "GetBall/UseFetchKick", false);
}

void CFetchBall::plan(const CVisionModule* pVision) {
    if (pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1) {
        setState(BEGINNING);
        fraredOn = 0;
        fraredOff = 20;
        goBackBall = true;
        notDribble = false;

        MIN_DIST = 300;

        cnt = 0;
    }
    
    notDribble = false;
    const MobileVisionT& ball = pVision->ball();
    const CGeoPoint target = task().player.pos;
    int vecNumber = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNumber);
    double power = task().player.kickpower;
    int kick_flag = task().player.kick_flag;
    bool SAFEMODE = kick_flag & PlayerStatus::SAFE;
    CGeoPoint ballPos = ball.Valid() ? ball.Pos() : ballLast;
    CVector me2ball = ballPos - me.Pos();
    CVector target2me = me.Pos() - target;
    static double medirstatic = me.Dir();

    static CGeoPoint carPos;
    static bool inDubins = false;

    bool valid = ((ball.Pos() - target).mod() < 130);

    GDebugEngine::Instance()->gui_debug_x(target, COLOR_ORANGE);

    bool isKickFetch = false;
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if (pVision->ourPlayer(i).Valid() && i != vecNumber && !TaskMediator::Instance()->isGoalie(i)) {
            isKickFetch = true;
            break;
        }
    }
    if (!FETCH_USE_KICK) {
        isKickFetch = false;
    }

    bool frared = RobotSensor::Instance()->IsInfraredOn(vecNumber);
    if (frared && !ball.Valid()){
        ballPos = me.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER, me.Dir());
    }

    if (frared) {
        fraredOn = fraredOn >= 1024 ? 1024 : fraredOn + 1;
        if(!ball.Valid()){
            me2ball = CVector(PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER*cos(me.Dir()), PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER*sin(me.Dir()));
            ballPos = me.Pos() +me2ball;
        }
        fraredOff = 0;
    } else {
        if (!ball.Valid()){
            ballPos = ballLast/* + (ballLast - me.Pos()).unit()*20*/;
//            ballLast = ballPos;
        }
//        cnt = 0;
        fraredOn = 0;
        fraredOff = fraredOff >= 1024 ? 1024 : fraredOff + 1;
    }
    if((fabs(Utils::Normalize((ball.Pos()-me.Pos()).dir() - me.Dir())) > 30 * PARAM::Math::PI / 180) && (fabs((ballPos-me.Pos()).theta(Utils::Polar2Vector(1, me.Dir()))) > atan2(40, PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER))) goBackBall = true;  // 如果角度偏差大，设置返回球位置
    // if(fraredOn > 1)goBackBall = true;
    /*********************** set subTask ********************/
    double in_field_factor = -1.0;
    if(WEAK_DRIBBLE_FETCH) in_field_factor = 4.0;
    if(!Utils::IsInField(ballPos, in_field_factor * PARAM::Vehicle::V2::PLAYER_SIZE)){//ball out of field
        if(fraredOn < BPFraredOn && fraredOff > 20){//not have ball
            if(goBackBall){
                CGeoPoint gotoPoint = Utils::MakeInField(ballPos, 2*PARAM::Vehicle::V2::PLAYER_SIZE);
                if((me.RawPos() - gotoPoint).mod() < 5 * 10){
                    goBackBall = false;
                }
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "GoBackBall", COLOR_WHITE);
                setSubTask(PlayerRole::makeItGoto(vecNumber, gotoPoint, me2ball.dir(), PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));
            }
            else{  // 否则前往球位置
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "GotoBall", COLOR_WHITE);
//                CVector temp =  CVector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER*cos(me2ball.dir()), PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER*sin(me2ball.dir()));
                // setSubTask(PlayerRole::makeItGoto(vecNumber, ballPos, me2ball.dir(), PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));
                
                TaskT newTask(task());
                newTask.player.pos = ballPos;
                newTask.player.angle = me2ball.dir();
                newTask.player.style = OnlyTrackLine;
                newTask.player.dribble_power = 1;
                newTask.player.flag = PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY;
                newTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
                // newTask.player.FORCE_ACC = true;
                // newTask.player.force_acc = 1000;
                setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(newTask));
            }
        }
        else{//have ball
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "MakeInField", COLOR_WHITE);
            // setSubTask(PlayerRole::makeItGoto(vecNumber, Utils::MakeInField(ballPos, 3*PARAM::Vehicle::V2::PLAYER_SIZE), me.Dir(), CVector(0, 0), 0, 500, 2, 500, 2, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));  //before japan
            double make_in_field_factor = 3.0;
            if(WEAK_DRIBBLE_FETCH) make_in_field_factor = 6.0;
            setSubTask(PlayerRole::makeItGoto(vecNumber, Utils::MakeInField(ballPos, make_in_field_factor*PARAM::Vehicle::V2::PLAYER_SIZE), me.Dir(), CVector(0, 0), 0, 400, 1.5, 400, 1.5, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));
        }
    }
    else{  // 如果球在场内
        if (isKickFetch && ballPos.dist(target) > 1000) {  
            CGeoPoint gotoPoint = ballPos + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + 80, (ballPos - target).dir());  // 计算前往点
            double gotoDir = (target - ballPos).dir();  // 计算前往方向
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1500, 1100), QString("ball vel: %1").arg(ball.Vel().mod()).toLatin1(), COLOR_YELLOW);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1500, 1000), QString("dist: %1").arg(me.Pos().dist(gotoPoint)).toLatin1(), COLOR_YELLOW);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1500, 900), QString("dir diff: %1").arg(fabs(Utils::Normalize(gotoDir - me.Dir()))).toLatin1(), COLOR_YELLOW);
            if (me.Pos().dist(gotoPoint) < 100 && fabs(Utils::Normalize(gotoDir - me.Dir())) < 1e-1) {
                if (verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Kick", COLOR_WHITE);
                double kickPower = std::min(5000.0, std::max(2000.0, (target - ballPos).mod()));
                setSubTask(PlayerRole::makeItFreeKickoff(vecNumber, target, kickPower, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY|PlayerStatus::KICK, -1));
            } else if (ball.Vel().mod() < 1e-2 && (me.Pos().dist(gotoPoint) > 50 || fabs(Utils::Normalize(gotoDir - me.Dir())) > 5e-2)) {// 如果执行踢球，设置前往目标任务
                if (verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "K-GOTO", COLOR_WHITE);
                setSubTask(PlayerRole::makeItGoto(vecNumber, gotoPoint, gotoDir, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY|PlayerStatus::DODGE_BALL));
            } else {
                if (verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "K-STOP", COLOR_WHITE);
                // setSubTask(PlayerRole::makeItStop(vecNumber, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY|PlayerStatus::DODGE_BALL));  // 否则停球
                setSubTask(PlayerRole::makeItGoto(vecNumber, gotoPoint, gotoDir, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY|PlayerStatus::DODGE_BALL));
            }
        } else {
            double fraredOffBuffer = WEAK_DRIBBLE_FETCH ? 30 : 10;
            if(((fraredOff > fraredOffBuffer || (USE_VISION_FRARED && fraredOn < 10)) && cnt == 0))  /*&& !lastInfered*/ /*&& !WorldModel::Instance()->getBPFinish()*/{//not have ball
                // qDebug() << fraredOn << '\n';
                // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), QString("state:%1, chip:%2").arg(fraredOn).arg(cnt).toLatin1(), COLOR_WHITE);
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "GetBall", COLOR_WHITE);
                notDribble = false;
                int getball_flag = PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY|PlayerStatus::SAFE|PlayerStatus::DRIBBLE;
                if(WEAK_DRIBBLE_FETCH) getball_flag |= PlayerStatus::NO_RUSH | PlayerStatus::KICK;
                else getball_flag |= PlayerStatus::RUSH;
                setSubTask(PlayerRole::makeItGetBallV4(vecNumber, getball_flag, target, CGeoPoint(9999,9999), 0, 5));
            }
            else{//have ball
                // qDebug() << "Have ball";
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "HaveBall", COLOR_WHITE);

                if(!SAFEMODE){
                    if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "KickBall", COLOR_WHITE);
                    setSubTask(PlayerRole::makeItGoto(vecNumber, me.RawPos()+Utils::Polar2Vector(30, target2me.dir()), target2me.dir(), CVector(0, 0), 0, 3000, 50, 3000, 50, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));
                    if (fabs(Utils::Normalize(me.RawDir() - target2me.dir())) < SHOOT_ACCURACY){
                        KickStatus::Instance()->setKick(vecNumber, power);
                    }
                }
                else{  // 如果是安全模式
                    double me_to_target_anglediff = abs(Utils::Normalize(me.Dir() - (target - me.Pos()).dir()));
                    if (cnt > 30){
                        // qDebug() << "Step out\n";
                        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 3, -PARAM::Math::PI/1.5), "Step out", COLOR_ORANGE);

                        notDribble = true;
                        CVector ball2me = me.RawPos() - ballPos;
                        CGeoPoint go_out_pos = target + 3 * Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, ball2me.dir());
                        CVector pos2Ball = ballPos - go_out_pos;
                        setSubTask(PlayerRole::makeItGoto(vecNumber, go_out_pos, pos2Ball.dir(), CVector(0, 0), 0, 300, 0, 100, 0, PlayerStatus::AVOID_STOP_BALL_CIRCLE | PlayerStatus::NOT_AVOID_PENALTY));
                    }
    ////                else if((ballPos - target).mod() < MIN_DIST /*|| (abs(me.Dir() - me2target.dir())>M_PI/10 && me.RawRotVel()>2 && (ballPos - target).mod() > 1000)*/){
    ////                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 0), QString("%1").arg("Close to target").toLatin1());
    ////                    if(verbose){
    ////                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), QString("Stop: %1").arg(fraredOn).toLatin1(), COLOR_WHITE);
    ////                        GDebugEngine::Instance()->gui_debug_x(target);
    ////                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*3, -PARAM::Math::PI/1.5), QString("dist: %1").arg((ballPos - target).mod()).toLatin1(), COLOR_WHITE);
    ////                    }//                        setSubTask(PlayerRole::makeItGoto(vecNumber, me.RawPos(), me.RawDir(), CVector(0, 0), 0, 300, 50, 300, 50, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));
    ////                    setSubTask(PlayerRole::makeItGoto(vecNumber, carPos, medirstatic, CVector(0, 0), 0, 1000, 10, 2000, 5, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));
    ////                    //                    }
    ////                }
                    else if ((ballPos - target).mod() < 300){  // 如果球接近目标
                        // qDebug() << "very Close\n";
                        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 6, -PARAM::Math::PI/1.5), "Very CLose", COLOR_RED);
                        notDribble = false;
                        if (cnt > 20){
                            notDribble = true;
                        }
    //                    setSubTask(PlayerRole::makeItStop(vecNumber, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));
                        setSubTask(PlayerRole::makeItGoto(vecNumber, carPos, medirstatic, CVector(0, 0), 0, 600, 8, 500, 5, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));
                        // setSubTask(PlayerRole::makeItGoto(vecNumber, carPos, medirstatic, CVector(0, 0), 0, 300, 3, 100, 3, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));  // 设置前往位置任务
    //                    setSubTask(PlayerRole::makeItOpenRun(vecNumber, ))
                    }
                    else if ((me_to_target_anglediff > M_PI / 8 && !inDubins) || (inDubins && me_to_target_anglediff > M_PI / 5/* 2 before japan */) ){  // 如果角度差大
                        if (inDubins){
                            inDubins = false;
                        }
                        if(WEAK_DRIBBLE_FETCH) {  // 如果弱带球
                            CGeoPoint leave_pos = ball.Pos() + Utils::Polar2Vector(2*PARAM::Vehicle::V2::PLAYER_SIZE, (ball.Pos() - target).dir());
                            CVector pos2Ball = ball.Pos() - leave_pos;
                            notDribble = true;
                            setSubTask(PlayerRole::makeItGoto(vecNumber, leave_pos, me2ball.dir(), CVector(0, 0), 0, 1000, 0, 1000, 0, PlayerStatus::AVOID_STOP_BALL_CIRCLE | PlayerStatus::NOT_AVOID_PENALTY | PlayerStatus::DODGE_BALL));

                            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 6, -PARAM::Math::PI/1.5), "Leave Ball", COLOR_BLUE);
                        }
                        else {  // 否则调整角度
                            // qDebug() << "Adjust angle\n";
                            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 6, -PARAM::Math::PI/1.5), "Adjust angle", COLOR_BLUE);

                            notDribble = false;
                            carPos = target + 1.2 * Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, target2me.dir());
                            medirstatic = (target - me.Pos()).dir();
                            setSubTask(PlayerRole::makeItGoto(vecNumber, me.Pos(), medirstatic, CVector(0, 0), 4, 600, 2, 100, 0, PlayerStatus::ALLOW_DSS|PlayerStatus::NOT_AVOID_PENALTY));
                        }
                    }
                    else{  // 否则进行圆周运动
                        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 6, -PARAM::Math::PI/1.5), "Normal CirCle Motion", COLOR_WHITE);

                        static double cur_pushSpeed = 0;
                        if(!inDubins){
                            cur_pushSpeed = 0;
                        }
                        else{  // 否则计算推球速度
                            CVector ball2target = target - ballPos;
                            if(ball2target.mod() < 450) { // 600
                                cur_pushSpeed = ball2target.mod() / 450 * pushSpeed;
                                if(cur_pushSpeed < 100){
                                    cur_pushSpeed = 100;
                                }
                            }
                            else {  // 否则增加速度
                                cur_pushSpeed += pushSpeed / 60;
                                if(cur_pushSpeed > pushSpeed){
                                    cur_pushSpeed = pushSpeed;
                                }
                            }
                        }

                        if(verbose){
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, PARAM::Math::PI/1.5), "PushBall", COLOR_WHITE);
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*6, PARAM::Math::PI/1.5), QString("medir: %1").arg(me.Dir()).toLatin1(), COLOR_WHITE);
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*8, PARAM::Math::PI/1.5), QString("dist: %1").arg((ballPos - target).mod()).toLatin1(), COLOR_WHITE);
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*10, PARAM::Math::PI/1.5), QString("dirflag: %1").arg(dirflag).toLatin1(), COLOR_WHITE);
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*12, PARAM::Math::PI/1.5), QString("cur_pushSpeed: %1").arg(cur_pushSpeed).toLatin1(), COLOR_WHITE);
                        }
                        inDubins = true;
                        notDribble = true;
                        myFinalTarget = target + 1.2 * Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, target2me.dir());
                        carPos = myFinalTarget;
                        medirstatic = me.Dir();
                        TaskT myTask(task());
                        myTask.player.pos = ballPos;
                        myTask.player.rotate_radius = 200;
                        myTask.player.style = 2; //style
                        myTask.player.dribble_power = isSim ? 2 : 1 ; //dribble_power
                        myTask.player.vel = CVector(cur_pushSpeed, 0).rotate(me.Dir());
                        myTask.player.angle = (target-me.RawPos()).dir(); //circle_out_angle
                        myTask.player.max_rot_speed = 2; //wmax
                        setSubTask(TaskFactoryV2::Instance()->CircleMoveV2(myTask));
                    }
                }
            }
        }
    }

    if (ball.Valid() || fraredOn) ballLast = ballPos;

    if((ballPos - target).mod() < 110) cnt++; // Previously by not dribble
    else cnt = 0;
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,1000),QString("targetdist,%1,%2").arg((ballPos - target).mod()).arg(cnt).toLatin1(),COLOR_YELLOW);
    if(cnt > 70) WorldModel::Instance()->setBPFinish(true);
    else WorldModel::Instance()->setBPFinish(false);
    GDebugEngine::Instance()->gui_debug_x(ballPos, COLOR_BLUE);
    GDebugEngine::Instance()->gui_debug_x(ballLast, COLOR_GREEN);
//    qDebug() << cnt << '\n';

    // GDebugEngine::Instance()->gui_debug_msg(me.RawPos()+Utils::Polar2Vector(DEBUG_TEXT_HIGH*2, -PARAM::Math::PI/1.5),QString("%1").arg(cnt).toLatin1(),COLOR_BLACK);
    /****************** other ***************/
    //    if (cnt < 30 && (me2ball.mod() < 50 || frared)) {
    if ((me2ball.mod() < 500 || frared) && cnt<= 50 && !notDribble) {
        DribbleStatus::Instance()->setDribbleCommand(vecNumber, 3); //3 before japan
    }
    else {
        DribbleStatus::Instance()->setDribbleCommand(vecNumber, 0);
    }
    /******************************/
    lastInfered = RobotSensor::Instance()->IsInfraredOn(vecNumber);
    _lastCycle = pVision->getCycle();
    return CStatedTask::plan(pVision);
}

CPlayerCommand* CFetchBall::execute(const CVisionModule* pVision) {
    if (subTask()) {
        return subTask()->execute(pVision);
    }
    return nullptr;
}