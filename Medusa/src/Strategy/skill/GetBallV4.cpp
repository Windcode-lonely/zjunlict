#include "GetBallV4.h"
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
#include "WaitKickPos.h"
#include "Compensate.h"
#include "ShootModule.h"
#include "kickregulation.h"
#include <algorithm>
#include "staticparams.h"
#include "parammanager.h"
#include "CommandInterface.h"
#include "CircleMotionV2.h"
#include <fmt/format.h>
#include <CommandFactory.h>
#include <cmath>

namespace {
auto zpm = ZSS::ZParamManager::instance();

/* -------------------- basic getball param -------------------- */
// kick accuracy
double SHOOT_ACCURACY = 1.5;       //射门精度，角度制
double PASS_ACCURACY = 3.0;       //射门精度，角度制
double TOUCH_ACCURACY = 6.0;       //Touch射门精度，角度制
double STATIC_TOUCH_ACCURACY = 8.0;

// rush param
const double MIN_BALL_MOVING_VEL = 500;  // 球速小于这个值就算不在滚 //used to be 700 only in judgemode for challenge for the ball
double RUSH_BALL_DIR = 24;       //车到球向量与球速线夹角小于这个值就rush
double RUSH_BALL_BUFFER_DIR = 50;
double AVOID_PENALTY = 320;
double AVOID_FIELD_SIDE = 100;
double RUSH_ACC = 4000;
double RUSH_SPEED = 1200;
double RUSH_MAX_SPEED = 3500;
double RUSH_ROTATE_ACC = 100;
double STATIC_ROTATE_ACC = 16;
bool RUSH_FORCE_ACC = false;
double RUSH_FORCE_NEAR_ACC = -2000;

// turn param
double RONALDO_TURN_MAX_SPEED = 760;
double RONALDO_TURN_MAX_ROT_SPEED = 10;

// static param
double aroundTurnBuffer = 30;
double AROUNDBALLTURN_RADIUS = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
const int STATIC_GET = 0;
const int STATIC_TURN = 1;
const int STATIC_TOUCH = 2;
int staticMode = STATIC_GET;
int lastStaticMode = STATIC_GET;
const double directGetBallDist = 35*10;               // 直接冲上去拿球的距离
const double directGetBallDirLimit = PARAM::Math::PI / 180*10;
int FraredBuffer = 30;

// touch param
double kn = 0.3; // [-1, 1] -1 for just vel addition ; 1 for perfact reflaction
double kt = 0.6; // [ 0, 1]   v_y_out / v_y_in

/* -------------------- getball mode -------------------- */
// mode define
// const int WAIT_TOUCH = 0;
// const int STATIC = 1;
// const int INTER_TOUCH = 2;
// const int INTER = 3;
// const int CHASE = 4;
// const int RUSH = 5;
// const int CHIP = 6;
// const int ROBBERY = 7;
// judgemode param
double NORMAL_CHASE_DIR = 45.0;   //根据球踢出后偏移的角度判断是否要chase
double NORMAL_TOUCH_DIR = 60.0;   //根据球踢出后偏移的角度判断是否要touch

/* -------------------- switches -------------------- */
bool FORCE_AVOID = true;
bool USE_INTER_TOUCH = false;
bool USE_RUSH = false;
bool USE_NEW_STATIC = true;
bool IS_SIMULATION;
bool FlatParamTest;
bool ChipParamTest;
bool NEW_RUSH = true;
bool useOldRush = false;    //和敌方近距离争球时，用old rush
bool mildRush = false;   //低速追球
double decDist = 400;
bool IF_DEBUG = true;
bool USE_CHIPSOLVER;
bool CHIP_GETBALL_DEBUG;
bool TEST_REGULATION;
bool WEAK_DRIBBLE_FETCH;
bool tackle = false;
bool USE_NEW_INTER;

/* --------------------- other param --------------------- */

const double touchDist = 150*10;					   //在touchDist内能截球则Touch
double FRICTION;
const double DEBUG_TEXT_HIGH = 50*10;
double responseTime = 0;
double waittime_coef;
double secpos_coef;
const double DELTA_T = 8.0 / PARAM::Vision::FRAME_RATE;
const double ourResponseTime = 0.2;
const double radius = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
int low_speed_cnt = 0;
double shoot_limit = 0;
int DRIBBLE_POWER = 3;
double resetflag = 0;
bool touch_debug = false;

int last_robot = -1;
int last_rush_cycle = 0;
bool weakDribble = false;
            
CVector last_ball_vel;

double MAX_ACC_GET = 7000;
double MAX_DEC_GET = 5000;
}

CGetBallV4::CGetBallV4() {
    ZSS::ZParamManager::instance()->loadParam(IF_DEBUG, "Debug/ZGet", false);
    ZSS::ZParamManager::instance()->loadParam(NEW_RUSH, "GetBall/NewRush", false);
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION, "Alert/IsSimulation", false);

    ZSS::ZParamManager::instance()->loadParam(RUSH_SPEED, "CircleMotion/MaxtracklineVel", 1200);
    // ZSS::ZParamManager::instance()->loadParam(RUSH_ACC,"CGotoPositionV2/MNormalAcc",4000);
    ZSS::ZParamManager::instance()->loadParam(RUSH_MAX_SPEED,"CGotoPositionV2/MNormalSpeed",450*10);
    ZSS::ZParamManager::instance()->loadParam(SHOOT_ACCURACY, "GetBall/ShootAccuracy", 5.0);
    ZSS::ZParamManager::instance()->loadParam(PASS_ACCURACY, "GetBall/PassAccuracy", 3.0);
    ZSS::ZParamManager::instance()->loadParam(TOUCH_ACCURACY, "GetBall/TouchAccuracy", 6.0);
    ZSS::ZParamManager::instance()->loadParam(NORMAL_TOUCH_DIR, "GetBall/TouchAngle", 70.0);
    ZSS::ZParamManager::instance()->loadParam(NORMAL_CHASE_DIR, "GetBall/ChaseAngle", 45.0);
    ZSS::ZParamManager::instance()->loadParam(RUSH_BALL_DIR, "GetBall/RushBallAngle", 30.0);
    ZSS::ZParamManager::instance()->loadParam(RUSH_BALL_BUFFER_DIR, "GetBall/RushBallBufferAngle", 45.0);
    ZSS::ZParamManager::instance()->loadParam(FORCE_AVOID, "GetBall/ForceAvoid", true);
    // ZSS::ZParamManager::instance()->loadParam(responseTime, "GetBall/ResponseTime", 0.15);
    ZSS::ZParamManager::instance()->loadParam(AVOID_PENALTY, "GetBall/AvoidPenalty", 300);
    ZSS::ZParamManager::instance()->loadParam(FraredBuffer, "GetBall/FraredBuffer", 30);
    ZSS::ZParamManager::instance()->loadParam(FlatParamTest,"ZAutoFit/flatparamtest",false);
    ZSS::ZParamManager::instance()->loadParam(ChipParamTest,"ZAutoFit/chipparamtest",false);
    ZSS::ZParamManager::instance()->loadParam(USE_CHIPSOLVER, "chipsolver/USE_CHIPSOLVER_IN_MEDUSA", false);
    ZSS::ZParamManager::instance()->loadParam(waittime_coef,"chipsolver/waittime_coef",0.2);
    ZSS::ZParamManager::instance()->loadParam(secpos_coef,"chipsolver/secpos_coef",0.5);
    ZSS::ZParamManager::instance()->loadParam(CHIP_GETBALL_DEBUG, "chipsolver/CHIP_GETBALL_DEBUG", false);
    ZSS::ZParamManager::instance()->loadParam(USE_INTER_TOUCH, "GetBall/USE_INTER_TOUCH", true);
    ZSS::ZParamManager::instance()->loadParam(USE_RUSH, "GetBall/USE_RUSH", true);
    ZSS::ZParamManager::instance()->loadParam(decDist, "GetBall/decDist", 400);
    ZSS::ZParamManager::instance()->loadParam(mildRush, "GetBall/USE_MILD_RUSH", false);
    ZSS::ZParamManager::instance()->loadParam(aroundTurnBuffer, "GetBall/aroundTurnBuffer", 30);
    ZSS::ZParamManager::instance()->loadParam(USE_NEW_STATIC, "GetBall/USE_NEW_STATIC", true);
    ZSS::ZParamManager::instance()->loadParam(STATIC_TOUCH_ACCURACY, "GetBall/STATIC_TOUCH_ACCURACY", 8.0);
    ZSS::ZParamManager::instance()->loadParam(DRIBBLE_POWER, "GetBall/DribblePower", 3);
    ZSS::ZParamManager::instance()->loadParam(RONALDO_TURN_MAX_SPEED, "GetBall/RonaldoTurnMaxSpeed", 760);
    ZSS::ZParamManager::instance()->loadParam(RONALDO_TURN_MAX_ROT_SPEED, "GetBall/RonaldoTurnMaxRotSpeed", 10);
    ZSS::ZParamManager::instance()->loadParam(TEST_REGULATION, "KickRegulation/reguTestMode", false);
    ZSS::ZParamManager::instance()->loadParam(WEAK_DRIBBLE_FETCH, "GetBall/WeakDribbleFetch", false);
    ZSS::ZParamManager::instance()->loadParam(touch_debug, "GetBall/TouchDebug", false);
    ZSS::ZParamManager::instance()->loadParam(USE_NEW_INTER, "GetBall/USE_NEW_INTER", false);
    ZSS::ZParamManager::instance()->loadParam(RUSH_FORCE_ACC, "GetBall/useRushForceAcc", false);
    ZSS::ZParamManager::instance()->loadParam(RUSH_FORCE_NEAR_ACC, "GetBall/RushForceNearAcc", -2000);
    // ZSS::ZParamManager::instance()->loadParam(shoot_limit,"Shoot/FlatKickMax",6300);

    ZSS::ZParamManager::instance()->loadParam(tackle, "GetBall/USE_NONZERO_INTER", false);
    ZSS::ZParamManager::instance()->loadParam(MAX_ACC_GET,"CGotoPositionV2/MNormalAcc_GET",700*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_DEC_GET,"CGotoPositionV2/MNormalDec_GET",500*10);
    ZSS::ZParamManager::instance()->loadParam(USE_NEW_INTERPREDICT, "GetBall/USE_NEW_INTERPREDICT", true);

    if (IS_SIMULATION) {
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
        aroundTurnBuffer = 30;
    }
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);

    _lastCycle = 0;
    _lastUpdate = 0;
    canForwardShoot = false;
    getBallMode = GetBallModes::STATIC;
    RUSH_DIR = 0;
    newRushStartPos = CGeoPoint(-9999,-9999);
    lastBallPos = CGeoPoint(-9999,-9999);   // fix bugs in new rush very ugly, need a more elegant way
    interTouchCnt = 0;
    useInterLock = false; // 是否使用interpoint锁，其中稳定缓冲帧数可调 // 4.21备注，目前来看纯调运动学参数即可，暂时用不到此功能 
    //    inters.clear();
}
void CGetBallV4::reset(const TaskT& task){
    CPlayerTask::reset(task);
    setState(BEGINNING);
    needAvoidBall = false;
    canGetBall = false;

    lastInterState = false;
    //        hysteresisPredict(pVision, robotNum, interPoint, interTime, 0.1);
    interPoint = ZSkillUtils::instance()->getOurInterPoint(task.executor);
    interTime = ZSkillUtils::instance()->getOurInterTime(task.executor);
    chipInterPoint = CGeoPoint(99999,99999);

    // lastInterTouchPoint = interPoint;
    // hasLastInterTouchPoint = false;
}
void CGetBallV4::plan(const CVisionModule* pVision) {
    const int robotNum = task().executor;
    TaskMediator::Instance()->setRoleInLua(robotNum, "getBallV4");
    // new call
    if (pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1) {
        setState(BEGINNING);
        needAvoidBall = false;
        canGetBall = false;

        lastInterState = false;
        //        hysteresisPredict(pVision, robotNum, interPoint, interTime, 0.1);
        // interPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);
        // interTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
        if (!isInterPointLocked) { // 非锁定情况下才进行更新
            interPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);
            // GDebugEngine::Instance()->gui_debug_arc(interPoint, 100, 0.0f, 360.0f, COLOR_PURPLE);
            interTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
        }
        chipInterPoint = CGeoPoint(99999,99999);

        //        for(int i=0; i<FILTER_NUM; i++){
        //            interTimes[i] = interTime;
        //            interPointXs[i] = interPoint.x();
        //            interPointYs[i] = interPoint.y();
        //        }
        //        inters.clear();


    }

    /******************视觉初步处理****************************/
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);

    //    int power = task().player.rotdir;
    double power = task().player.rotdir;
    double orig_power = power;
    //wang lijie correct
    //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2800),QString("zget_power:%1").arg(power).toLatin1());
    const CVector me2Ball = ball.RawPos() - me.RawPos();
    const CVector ball2Me = me.RawPos() - ball.RawPos();
    CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
    ballLineProjection = ballLine.projection(me.RawPos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER+10, me.RawDir()));
    CVector ball2Projection = ballLineProjection - ball.Pos();
    targetPoint = task().player.pos;//目标点
    //    CVector me2target = targetPoint - me.Pos();
    waitPoint = CGeoPoint(task().player.kickpower, task().player.chipkickpower);//等待截球点
    int goalieNumber = TaskMediator::Instance()->goalie();
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6500, 0), QString("GOALIE: %1").arg(goalieNumber).toLatin1(), COLOR_WHITE);

    const int kick_flag = task().player.kick_flag;
    needkick = kick_flag & PlayerStatus::KICK;//是否需要射出球
    needforcekick = kick_flag & PlayerStatus::FORCE_KICK;
    chip = kick_flag & PlayerStatus::CHIP;//是否挑射
    needdribble = kick_flag & PlayerStatus::DRIBBLE;
    safeMode = kick_flag & PlayerStatus::SAFE;
    rushMode = !(kick_flag & PlayerStatus::NO_RUSH) && USE_RUSH;
    ballplacement = kick_flag & PlayerStatus::NOT_AVOID_PENALTY;

    double index = 150;
    double vi_dir = ball.Vel().dir()+PARAM::Math::PI-me.Dir();
    double vi_dir_ang = vi_dir * 180/PARAM::Math::PI;
    double vo_dir = me.Dir()-ball.Vel().dir();
    double vo_dir_ang = vo_dir * 180/PARAM::Math::PI;
    if(touch_debug){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-1*index), QString("BALL_VEL: %1").arg(ball.Vel().mod()).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-2*index), QString("MAX_BALL_VEL: %1").arg(BallStatus::Instance()->getBallMaxVel()).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-3*index), QString("BALL_VEL_DIR: %1").arg(ball.Vel().dir()).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-4*index), QString("BALL_POS: (%1,%2)").arg(ball.Pos().x()).arg(ball.Pos().y()).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-5*index), QString("BALL_RAWPOS: (%1,%2)").arg(ball.RawPos().x()).arg(ball.RawPos().y()).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-6*index), QString("ME_POS: (%1,%2)").arg(me.Pos().x()).arg(me.Pos().y()).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-7*index), QString("ME_RAWPOS: (%1,%2)").arg(me.RawPos().x()).arg(me.RawPos().y()).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-15*index), QString("vi_dir(angle): %1").arg(vi_dir_ang).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-16*index), QString("vo_dir(angle): %1").arg(vo_dir_ang).toLatin1(), COLOR_WHITE);
    }
    
    // qDebug()<<"czkdebug::getballv4 flag: "<<kick_flag;
    /*****************拿球Task初始化***************/
    TaskT getballTask(task());
    getballTask.player.max_acceleration = MAX_ACC_GET;
    getballTask.player.max_deceleration = MAX_DEC_GET;
    if(ballplacement){
        getballTask.player.flag |= PlayerStatus::NOT_AVOID_PENALTY;
    }

    bool shootGoal = Utils::InTheirPenaltyArea(targetPoint, 0);
//     if(shootGoal && !ballplacement){//shoot goal
//         power = shoot_limit;
// //        ShootModule::Instance()->generateBestTarget(pVision, targetPoint, me.RawPos());
//         targetPoint = ShootModule::Instance()->leaderBestTarget();
//     }
    getballTask.player.angle = (targetPoint - me.Pos()).dir();
    if(IF_DEBUG) {
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), targetPoint, COLOR_RED);
        GDebugEngine::Instance()->gui_debug_x(targetPoint, COLOR_RED);
    }

    double finalDir = getballTask.player.angle;

    if(robotNum == goalieNumber || !FORCE_AVOID || (me2Ball.mod() < 100*10 && me.Vel().mod() < 200*10)){
        //nothing
    } else {
        getballTask.player.flag |= PlayerStatus::ALLOW_DSS;
        //GDebugEngine::Instance()->gui_debug_arc(me.Pos(), 20*10, 0.0f, 360.0f, COLOR_YELLOW);
    }
    if (Utils::IsInField(waitPoint)) {//若下发了wait的点，则尽量用touch
        isTouch = true;
    }

    // 传球精度控制
    double precision = task().player.kickprecision > 0 ? task().player.kickprecision
                                                       : shootGoal ? (SHOOT_ACCURACY) : PASS_ACCURACY;
    if(TaskMediator::Instance()->isGoalie(robotNum)) {
        precision = 5.0;
    }
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 100), QString("task precision: %1").arg(task().player.kickprecision).toLatin1(), COLOR_YELLOW);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 200), QString("shootgoal: %1").arg(shootGoal).toLatin1(), COLOR_YELLOW);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 300), QString("set shoot accuracy: %1").arg(SHOOT_ACCURACY).toLatin1(), COLOR_YELLOW);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), QString("get precision: %1").arg(precision).toLatin1(), COLOR_YELLOW);


    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    fraredOn = RobotSensor::Instance()->fraredOn(robotNum);
    fraredOff = RobotSensor::Instance()->fraredOff(robotNum);


    // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ CVector(-500, 300), QString("INTERTOUCH?%1,%2").arg((int)kick_flag).arg((int)PlayerStatus::KICK).toLatin1(), COLOR_YELLOW);

    /********* 判断方式 **********/
    // judgeMode(pVision);
    getBallMode = ZSkillUtils::instance()->judgeOurGetBallMode(pVision, robotNum, targetPoint, lastGetBallMode, chip, needkick, isTouch, rushMode, safeMode);

    if(useInterLock && getBallMode != GetBallModes::INTER){ // 不进入inter则清空变量
        interTouchCnt = 0;
        isInterPointLocked = false;
    }

    if(getBallMode != GetBallModes::INTER_TOUCH){
        hasLastInterTouchPoint = false;
    }


//    getBallMode = ball.Vel().mod()<500?RUSH:INTER;
    /*****************决策执行********************/
    /*************** Touch **************/
    if (getBallMode == GetBallModes::WAIT_TOUCH) {
        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "WAIT_TOUCH", COLOR_ORANGE);
        //        getballTask.player.angle = (targetPoint - me.RawPos()).dir() * 0.75 + (ball.RawPos() - me.RawPos()).dir() * 0.25;
        //        GDebugEngine::Instance()->gui_debug_line(me.RawPos(), me.RawPos()+Utils::Polar2Vector(99999, getballTask.player.angle), COLOR_RED);
        //        double beta = Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - (targetPoint - me.RawPos()).dir());
        //        double alpha = atan2(power * sin(beta) / 0.7 + 1e-5, ball.Vel().mod() + power * cos(beta) / 0.7 + 1e-5);
        //        getballTask.player.angle = (targetPoint - me.RawPos()).dir() + beta - alpha;
        double inVel; // ball vel when been catched
        if(ball.Vel().mod2() > FRICTION * ball2Me.mod())
            inVel = sqrt(ball.Vel().mod2() - FRICTION * ball2Me.mod());
        else
            inVel = ball.Vel().mod();
        double beta = Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - (targetPoint - me.RawPos()).dir());
        // double alpha = atan2(power * sin(beta) / 0.4 + 1e-5, inVel + power * cos(beta) / 0.4 + 1e-5);
        // //        if(abs(beta) > PARAM::Math::PI / 6) alpha = atan2(power * sin(beta) / 0.3 + 1e-5, inVel + power * cos(beta) / 0.3 + 1e-5);
        // getballTask.player.angle = (targetPoint - me.RawPos()).dir() + beta - alpha;

        double alpha = beta/2;
        for (int j = 0; j < 5; j++) {
            alpha = alpha - ( power*sin(alpha) + kn*inVel*sin(alpha)*cos(beta-alpha) - kt*inVel*cos(alpha)*sin(beta-alpha) ) / ( power*cos(alpha) + (kn+kt)*inVel*cos(2*alpha-beta) + 1e-5 );
        }
        getballTask.player.angle = (targetPoint - me.RawPos()).dir() + alpha;

        CGeoLine ballVelLine(ball.Pos(), ball.Vel().dir());//球线
        double perpendicularDir = Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI / 2);//垂直球线的方向
        CGeoLine perpLineAcrossMyPos(waitPoint, perpendicularDir);//过截球点的垂线
        CGeoPoint projectionPos = CGeoLineLineIntersection(ballVelLine, perpLineAcrossMyPos).IntersectPoint();//垂线与球线的交点
        double ballDist = (ball.RawPos() - projectionPos).mod();
        bool isBallMovingToWaitPoint = ball.Vel().mod() > 30*10;//球是30否在动
        bool canInterceptBall = false;
        //在touch半径内，且离场地边界9cm内，且球向waitpoint移动
        if (Utils::IsInFieldV2(projectionPos, PARAM::Vehicle::V2::PLAYER_SIZE) && projectionPos.dist(waitPoint) < touchDist && isBallMovingToWaitPoint) {
            double meArriveTime = predictedTime(me, projectionPos + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, getballTask.player.angle));
            if((me.RawPos() - (projectionPos + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, getballTask.player.angle))).mod() < 5*10) meArriveTime = 0;
            double ballArriveTime = 0;
            if (ball.Vel().mod2() / FRICTION > ballDist) {//球能到
                ballArriveTime = (ball.Vel().mod() - sqrt(ball.Vel().mod2() - FRICTION * ballDist)) / (FRICTION/2);
                if (meArriveTime < ballArriveTime) canInterceptBall = true;
            }
        }
        CVector interPoint2target =  targetPoint - projectionPos;
        double ballBias = fabs(Utils::Normalize(ball.Vel().dir() - interPoint2target.dir()));
        double ballAngleDiff = fabs(Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - interPoint2target.dir()));

        //加特判，不要用屁股截球
        if (canInterceptBall && ballAngleDiff > 90 * PARAM::Math::PI / 180){
            waitPoint = CGeoPoint(99999,99999);
            isTouch = false;
            // judgeMode(pVision);
            getBallMode = ZSkillUtils::instance()->judgeOurGetBallMode(pVision, robotNum, targetPoint, lastGetBallMode, chip, needkick, isTouch, rushMode, safeMode);
        }
        else if (canInterceptBall) {
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Wait Touch", COLOR_YELLOW);
            getballTask.player.pos = projectionPos + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, getballTask.player.angle);
            if (Utils::InTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY))
                getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY,ball.Vel().dir());
            setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle, getballTask.player.flag));
        } else {
            isTouch = false;
            // judgeMode(pVision);//随你咋办
            getBallMode = ZSkillUtils::instance()->judgeOurGetBallMode(pVision, robotNum, targetPoint, lastGetBallMode, chip, needkick, isTouch, rushMode, safeMode);
        }
    }
    /***************** rush *****************/
    if(getBallMode == GetBallModes::RUSH) {
            CVector balltoMe = ball.Pos() - me.Pos();
            CVector ballVel = ball.Vel();

            // ？ if ball rolls to me reverse the ball vel
            // if(fabs(balltoMe.theta(ball.Vel())) > M_PI/2.0) ballVel = -ballVel;
            if(fabs(balltoMe.theta(ball.Vel())) > M_PI/2.0) ballVel = CVector(0,0);
            //以上写法是为了在截球的时候进入rush（球在低速时抢球）不要用屁股截球，但会导致球擦肩而过的时候车的朝向没有前瞻性

            if(ballVel.mod()<150) ballVel = CVector(cos(RUSH_DIR), sin((RUSH_DIR)))*50;
            // double angle = ((ball.Pos() - me.Pos()) + ballVel + CVector(cos(RUSH_DIR), sin((RUSH_DIR)))*300).dir();
            double angle = (ball.Pos() - me.Pos()).dir();

            CVector ball2target = targetPoint - ball.RawPos();
            if (!Utils::InTheirPenaltyArea(targetPoint, PARAM::Vehicle::V2::PLAYER_SIZE)) {
                getballTask.player.angle = ball2target.dir();
            }

            getballTask.player.flag |= PlayerStatus::DRIBBLING;
            getballTask.player.flag |= PlayerStatus::RUSH;
//            getballTask.player.flag |= PlayerStatus::MIN_DSS;
            getballTask.player.flag |= !PlayerStatus::ALLOW_DSS;
            // if(fraredOn > 5)needdribble = true;
            // else if(RobotSensor::Instance()->fraredOff(robotNum)>30) needdribble = false;
            needdribble = true;
            
            bool rushDirFix = false;
            if(me.Pos().dist(ball.RawPos()) < 1000 && ball.Vel().mod() < 600){
                for(int i = 0; i < PARAM::Vehicle::V2::PLAYER_SIZE; i++){
                    if(pVision->theirPlayer(i).Valid() && pVision->theirPlayer(i).Pos().dist(ball.RawPos()) < 1000){
                        useOldRush = true;
                        break;
                    }
                }
            }
            else{
                useOldRush = false;
            }
            useOldRush = false;
            if(useOldRush&&IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, PARAM::Math::PI/1.5), "USE OLD Rush", COLOR_GREEN);
                        
            if(fraredOn < 10){  // 10
                if (!useOldRush && NEW_RUSH)
                {
                    double rushAngDiff = fabs(Utils::Normalize(me2Ball.dir() - me.Dir()));
                    double fixDir = ball.Vel().dir();
                    double fixDirDiff = fabs(Utils::Normalize(fixDir - me.Dir()));
                    bool USE_RUSH_DIR_FIX = false;
                    if(USE_RUSH_DIR_FIX && (me.RawPos().dist(ball.RawPos()) <= (PARAM::Vehicle::V2::PLAYER_SIZE + PARAM::Field::BALL_SIZE)*2) && rushAngDiff > PARAM::Vehicle::V2::DRIBBLE_ANGLE && ball.Valid() && fixDirDiff < PARAM::Math::PI/2.0) {
                        // fix direction
                        // double fixDir = me2Ball.dir();
                        CVector ball_bel_uint = ball.Vel().mod() > 50 ? ball.Vel().unit() : me2Ball.unit();
                        CVector fixVel = fmax(20, ball.Vel().mod()*0.8)*ball_bel_uint;
                        rushDirFix = true;
                        setSubTask(PlayerRole::makeItGoto(robotNum, ball.RawPos(), Utils::Normalize(fixDir), fixVel, 0, kick_flag));
                        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "RushDirFix", COLOR_RED);
                    }
                    else {
                        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "New_Rush", COLOR_RED);
                        TaskT newTask(getballTask);
                        // double meDirRatio = fmin(500, me2Ball.mod())/500;
                        double meDirRatio = 0.5;
                        double meBallDist = me.Pos().dist(ball.Pos());
                        // if(ballVel.mod()<1000)meDirRatio = std::fmin(std::fmax((-0.5/1000.0*(meBallDist-1000) + 1.0),0.5),1.0);   //越靠近越大
                        // double meDirRatio = (me.Pos().dist(ball.Pos()) < 1000)? 0 : 0.5; // 0.2

                        // ball almost static, added by wzf 2024.5.16
                        double ballStaticVel = 20;
                        if(ball.Vel().mod() < ballStaticVel && pVision->getCycle() - _lastCycle < 10 && ball.Pos().dist(lastBallPos) < 6) {
                            double rushAng = fabs(Utils::Normalize((newRushStartPos - ball.RawPos()).dir() - ball2Me.dir()));   // rush over the ball, reset the start pos
                            if((newRushStartPos == CGeoPoint(-9999,-9999) || (!(newRushStartPos == CGeoPoint(-9999,-9999)) && rushAng > PARAM::Math::PI / 4.0)) && Utils::IsInField(me.RawPos()))
                                newRushStartPos = me.RawPos();
                        }
                        else newRushStartPos = CGeoPoint(-9999,-9999);

                        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2000), QString("merawpos: %1,%2").arg(me.RawPos().x()).arg(me.RawPos().y()).toLatin1(),COLOR_GREEN);
                        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2100), QString("ballrawpos: %1,%2").arg(ball.RawPos().x()).arg(ball.RawPos().y()).toLatin1(),COLOR_GREEN);
                        // GDebugEngine::Instance()->gui_debug_line(me.RawPos(), me.Pos(), COLOR_GREEN);
                        // GDebugEngine::Instance()->gui_debug_line(ball.RawPos(), ball.Pos(), COLOR_GREEN);
                        // GDebugEngine::Instance()->gui_debug_x(me.RawPos(), COLOR_GREEN);
                        // GDebugEngine::Instance()->gui_debug_x(ball.RawPos(), COLOR_GREEN);
                        CVector meFrontVec = Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, me.Dir());
                        CGeoPoint ballPos = ball.Valid() ? ball.Pos() : me.RawPos() + meFrontVec;
                        CVector ballVel;
                        static CVector ballFiltered = ball.Vel();
                        double newRatio = 0.2;
                        ballFiltered = (1-newRatio)*ballFiltered + newRatio*ball.Vel();
                        bool renewParam = false;
                        if(last_rush_cycle - pVision->getCycle() > 10 || last_robot != robotNum) {
                            renewParam = true;
                        }
                        if(renewParam || fabs(last_ball_vel.theta(ball.Vel())) > PARAM::Math::PI/3.0) {
                            ballFiltered = ball.Vel();
                        }
                        if(newRushStartPos == CGeoPoint(-9999,-9999))
                            ballVel = ball.Vel().mod() > ballStaticVel && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ballFiltered : ballPos-me.RawPos();
                        else ballVel = ball.Vel().mod() > ballStaticVel && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ballFiltered : ballPos-newRushStartPos;
                        if(IF_DEBUG && !(newRushStartPos == CGeoPoint(-9999,-9999))) {
                            GDebugEngine::Instance()->gui_debug_x(newRushStartPos, COLOR_YELLOW);
                            GDebugEngine::Instance()->gui_debug_line(newRushStartPos, ball.Pos(), COLOR_YELLOW);
                        }
                        static CVector me2ball_vel = (ballPos-me.RawPos());
                        me2ball_vel = me2ball_vel*(1-newRatio) + (ballPos-me.RawPos())*newRatio;
                        if(renewParam) {
                            me2ball_vel = (ballPos-me.RawPos());
                        }
                        static double last_target_angle, ballangle;
                        bool use_last_angle = false;
                        static bool firstNear = true;   // 是否刚靠近球
                        static bool angleInit = false;  // 现在的targetangle是否合理

                        CGeoLine ballLine(ball.Pos(), last_target_angle);
                        CGeoPoint meproPoint = ballLine.projection(me.Pos());
                        // GDebugEngine::Instance()->gui_debug_msg(meproPoint,"mepro", COLOR_CYAN);
                        // GDebugEngine::Instance()->gui_debug_msg(me.Pos(),"me", COLOR_CYAN);
                        // GDebugEngine::Instance()->gui_debug_msg(ball.Pos(),"ball", COLOR_CYAN);
                        double errorAngle = std::atan2(meproPoint.dist(me.Pos()) , meproPoint.dist(ball.Pos()));
                        if(fabs(errorAngle) > (20.0/180.0*PARAM::Math::PI)) angleInit = false;
                        if(me.Pos().dist(ball.Pos()) > 300){
                            firstNear = true;
                            use_last_angle = false;
                        }
                        else if(ball.Vel().mod() < 500){
                            if(firstNear && !angleInit){
                                use_last_angle = true;
                                firstNear = false;
                                angleInit = true;
                            }
                            else if(angleInit){
                                use_last_angle = true;
                            }
                        }
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2300),QString("errorAngle:%1").arg(errorAngle/PARAM::Math::PI*180).toLatin1());

                        CGeoLine last_target_line(ballPos, last_target_angle);
                        CGeoPoint melastProPoint = last_target_line.projection(me.Pos());
                        double lla = last_target_angle;
                        double theta = fabs(std::atan(melastProPoint.dist(me.Pos()) / melastProPoint.dist(ballPos)));
                        static int nearCycle = pVision->getCycle();
                        // if(!ball.Valid())use_last_angle = true;
                        // else if(fabs(Utils::Normalize((meDirRatio*(ballPos-me.RawPos()).unit() + (1-meDirRatio)*ballVel.unit()).dir() - last_target_angle))>PARAM::Math::PI/2.0){    //不合理
                        //     use_last_angle = false;
                        // }
                        // else if(melastProPoint.dist(ballPos) < 250 && melastProPoint.dist(me.Pos())< 50){   //非常近
                        //     use_last_angle = true;
                        //     // if(ball.Vel().mod()>300)last_target_angle = ballVel.dir();
                        // }
                        // else if(ball.Vel().mod()>300){
                        //     use_last_angle = false;
                        // }
                        // else if(theta > (20.0/180.0*PARAM::Math::PI)) {
                        //     use_last_angle = false;
                        // }
                        // else if(theta > (10.0/180.0*PARAM::Math::PI)){
                        //     use_last_angle = true;
                        //     if((meDirRatio*(ballPos-me.RawPos()).unit() + (1-meDirRatio)*ballVel.unit()).dir() > last_target_angle)last_target_angle = last_target_angle + 10.0/180.0*PARAM::Math::PI;
                        //     else last_target_angle = last_target_angle - 10.0/180.0*PARAM::Math::PI;
                        // }
                        // else {
                        //     use_last_angle = true;
                        // }
                        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2500),QString("uselastangle: %1 tar:%2 initL:%3 lastAng:%4 ").arg(use_last_angle).arg((meDirRatio*(ballPos-me.RawPos()).unit() + (1-meDirRatio)*ballVel.unit()).dir()).arg(lla).arg(last_target_angle).toLatin1());

                        // if(robotNum == MessiDecisionNew::Instance()->getLeaderNum()){
                        //     if(ball.Vel().mod() > 1000 && ball.Vel().mod() < 2000){
                        //         ballangle = last_target_angle;
                        //     }
                        // }

                        double target_angle = (meDirRatio*me2ball_vel.unit() + (1-meDirRatio)*ballVel.unit()).dir();

                        // GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(1000, target_angle), COLOR_RED);
                        // GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(1000*meDirRatio, me2ball_vel.dir()), COLOR_RED);
                        // GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(1000*(1-meDirRatio), ballVel.dir()), COLOR_ORANGE);
                        // GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(2000, ball.Vel().dir()), COLOR_GREEN);
                        // GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(2000, ballFiltered.dir()), COLOR_BLUE);
        
                        if(!firstNear)angleInit = true;
                        // if(me2ball_vel.mod()<200)target_angle = me2ball_vel.dir();
                        // GDebugEngine::Instance()->gui_debug_line(ballPos, ballPos + Utils::Polar2Vector(1000, me2ball_vel.dir()), COLOR_CYAN);
                        if(use_last_angle){//PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER){
                            // target_angle = last_target_angle;
                        }
                        
                        int NEAR_THRESHOLD = 5;
                        if(ballPos.dist(me.RawPos())<200 && fabs(Utils::Polar2Vector(1,target_angle).theta((ball.RawPos() - me.RawPos()))) > PARAM::Math::PI/180.0*10 ){
                            // if(pVision->getCycle()-nearCycle > NEAR_THRESHOLD)nearCycle = pVision->getCycle();
                            // else if(pVision->getCycle()-nearCycle == NEAR_THRESHOLD){
                                // use_last_angle = false;
                                // target_angle = (ball.RawPos() - me.RawPos()).dir();
                                // if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Rush Near", COLOR_GREEN);
                            // }
                        }
                        // if (needforcekick && me.RawPos().dist(ball.RawPos()) < 500) {           //penalty有bug！！！
                        //     target_angle = Utils::Normalize((task().player.pos - ball.RawPos()).dir());
                        // }
                        CGeoLine target_line(ballPos, target_angle);
                        CGeoPoint meProPoint = target_line.projection(me.Pos());
                        double relative_vel0 = ball.Vel().mod() > 180 && ball.Vel().mod() < 7000 ? (me.Vel()-ball.Vel())*Utils::Polar2Vector(1, target_angle) : me.Vel()*Utils::Polar2Vector(1, target_angle);

                        double traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat;
                        compute_motion_1d(-meProPoint.dist(ballPos), relative_vel0, 0,
                                        RUSH_ACC+FRICTION/2.0, RUSH_ACC-FRICTION/2.0, RUSH_MAX_SPEED, 1.0, 1.0, 1.0,
                                        traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat,
                                        MOVE_X, ACCURATE);
                        // double run_dist = fmin(BallModel::instance()->flatMoveDist(ball.Vel(), traj_time*0.8), PARAM::Field::PENALTY_AREA_DEPTH / 2.0)*0.9;
                    //     run_dist = fmax(20, run_dist);
                    //    if(me.Pos().dist(ball.Pos()) < 100){
                    //        run_dist = 10.0;
                    //    }

                        double run_dist = fmin(BallModel::instance()->flatMoveDist(ball.Vel(), traj_time*0.8), 1360)*0.9;    //确保匀速跟球的速度在3500左右
                        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1000),QString("run_dist: %1").arg(run_dist).toLatin1());
                        if (ball.Vel().mod()>2000 && me.Pos().dist(ball.Pos()) > decDist)run_dist = 1360*0.9;
                        CGeoSegment runSeg(ballPos, ballPos + Utils::Polar2Vector(run_dist, target_angle));
                        CGeoPoint theirProj = runSeg.projection(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos());
                        bool onSeg = runSeg.IsPointOnLineOnSegment(theirProj);
                        if (onSeg && theirProj.dist(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos()) < 300) {    //防止目标点上存在障碍，导致不必要的避障
                            run_dist = fmax(theirProj.dist(ballPos) - 200,20);
                        }
                        if(mildRush || ballplacement /*|| IS_SIMULATION*/)run_dist = fmin(BallModel::instance()->flatMoveDist(ball.Vel(), traj_time*0.8), PARAM::Field::PENALTY_AREA_DEPTH / 2.0)*0.9;
                        run_dist = fmax(20, run_dist);
                        if(ball.Vel().mod() < 500 || (me.Pos().dist(ball.Pos()) < 200) || (me.Pos().dist(ball.Pos()) < 300 && fabs(errorAngle) > (20.0/180.0*PARAM::Math::PI))) {
                            run_dist = 50.0; // 50.0; // 6.2, mly
                        }
    //                    double vclose = fmin(fmax(ball.Vel().mod()+400, RUSH_SPEED), 4000);

                        // do not avoid their vehicle when close to ball
                        std::vector<int> enemiesAroundBall;
                        bool enemyBlockBall = false;
                        if(WorldModel::Instance()->getEnemyAmountInArea(ball.Pos(), 1000, enemiesAroundBall, 0)) {
                            for(auto enemyNum : enemiesAroundBall) {
                                auto enemy = pVision->theirPlayer(enemyNum);
                                CVector ball2enemy = enemy.Pos() - ball.Pos();
                                CVector ball2Me = me.Pos() - ball.Pos();
                                double enemyBlockAngle = fabs(Utils::Normalize(ball2enemy.dir() - ball2Me.dir()));
                                if(enemyBlockAngle < PARAM::Math::PI/3.0) {
                                    enemyBlockBall = true;
                                    break;
                                }
                            }
                        }
                        if(!enemyBlockBall && me2Ball.mod() < 1000 && me.RawVel().mod() < 1100) {
                            newTask.player.flag |= PlayerStatus::NOT_AVOID_THEIR_VEHICLE;
                            // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 100), "NOT_AVOID_THEIR_VEHICLE", COLOR_YELLOW);
                        }
                        last_target_angle = target_angle;

                        // double vclose = fmin(ball.Vel().mod()+me.Pos().dist(ball.Pos())*2.0, ((fraredOn>5) || (me.Pos().dist(ball.Pos()) < 300 && fabs(errorAngle) > (20.0/180.0*PARAM::Math::PI))) ? 1000 : fmin(ball.Vel().mod(), 3000));
                        double vclose = fmin(ball.Vel().mod() * 1.1, ((fraredOn>5) || (me.Pos().dist(ball.Pos()) < 300 && fabs(errorAngle) > (20.0/180.0*PARAM::Math::PI))) ? 1000 : fmin(ball.Vel().mod() * 1.05, 3000)); // mly, *1.05
                        if((me.Pos().dist(ball.Pos()) < 200 && fabs(errorAngle) < (10.0/180.0*PARAM::Math::PI) && ball.Vel().mod()<1500)) vclose = fmin(ball.Vel().mod()+500, 1500);
                        bool ready2acc = me.Pos().dist(meProPoint) < 200 && fabs(Utils::Normalize(me.Dir()-ballFiltered.dir())) < PARAM::Math::PI/180.0*30;
                        if( (fabs(errorAngle)<10.0/180.0*PARAM::Math::PI && (me.Pos().dist(ball.Pos())>300 || me.Pos().dist(ball.Pos())>100&&ball.Vel().mod()>1000) )){
                            vclose = fmin(ball.Vel().mod() * (ready2acc ? 1.2 : 1.0), RUSH_SPEED); // ballvel+500 originally
                            GDebugEngine::Instance()->gui_debug_msg(ball.Pos(),QString("vclose case2").toLatin1(),COLOR_CYAN);
                            if(ready2acc)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-3100),QString("high vclose!!").toLatin1(),COLOR_GREEN);
                        }
                        if(fraredOn>1){
                            run_dist = 10; // 20
                            // vclose = fmax(ball.Vel().mod(), 0);
                            vclose = fmax(ball.Vel().mod() - fraredOn * 100, 0);
                            if(fraredOn > 10)
                                weakDribble = false;
                        }
                        if(errorAngle < PARAM::Math::PI/180.0*10 && me.Pos().dist(ballPos) < 110 && fabs(Utils::Normalize(me.Dir()-ballFiltered.dir())) < PARAM::Math::PI/180.0*20){
                            target_angle = ballFiltered.dir();
                        }
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-3300),QString("vclose: %1").arg(vclose).toLatin1(),COLOR_GREEN);
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-3500),QString("run_dist: %1").arg(run_dist).toLatin1(),COLOR_GREEN);
                        newTask.player.pos = ball.RawPos() + Utils::Polar2Vector(run_dist, target_angle);
                        newTask.player.angle = Utils::Normalize(target_angle);
                        // if(robotNum == goalieNumber) newTask.player.angle = Utils::Normalize((ball.RawPos() - me.RawPos()).dir());
                        newTask.player.style = OnlyTrackLine;
                        newTask.player.vel = CVector(vclose, 0).rotate(me.Dir());
                        newTask.player.max_speed = RUSH_MAX_SPEED;
                        // newTask.player.dribble_power = weakDribble ? 1 : 3;
                        newTask.player.dribble_power = 3;
                        newTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
    //                    newTask.player.motion_mode = PlayerStatus::MotionMode::DEFAULT;
                        if(!Utils::IsInField(newTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)){
                            Utils::MakeInField(newTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE);
                        }
                        // if(Utils::InOurPenaltyArea(newTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)  ) {
                        //     Utils::MakeOutOfOurPenaltyArea(newTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE);
                        // }
                        // if ( Utils::InTheirPenaltyArea(newTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)) {
                        //     Utils::MakeOutOfTheirPenaltyArea(newTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE);
                        // }
                        if(!Utils::IsInFieldV2(newTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)){
                            newTask.player.vel = CVector(0,0);
                        }
                        // if (!ballplacement && Utils::InTheirPenaltyArea(newTask.player.pos,AVOID_PENALTY)){
                        //     newTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(newTask.player.pos,AVOID_PENALTY);
                        //     newTask.player.vel = CVector(0,0);
                        // }
                        // if (!ballplacement && robotNum != goalieNumber && Utils::InOurPenaltyArea(newTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)){
                        //     newTask.player.pos = Utils::MakeOutOfOurPenaltyArea(ball.Pos(),PARAM::Vehicle::V2::PLAYER_SIZE);
                        //     newTask.player.vel = CVector(0,0);
                        // }
                        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(newTask));
                        last_robot = robotNum;
                        last_rush_cycle = pVision->getCycle();
                        last_ball_vel = ball.Vel();
                        GDebugEngine::Instance()->gui_debug_msg(ball.Pos(), QString("FRARED: %1").arg(fraredOn).toLatin1(),COLOR_RED);
                    }
                }
                else
                {
                    CVector vel = CVector(0,0);

                    //// 旧的目标点
                    // if(ball.Valid()&&ballVel.mod()>100) {
                    //     double temp_angle  = ball2Me.dir();
                    //     getballTask.player.pos = ball.RawPos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, /*temp_angle*/angle);
                    // }
                    // else if(ballVel.mod()<=100){
                    //     getballTask.player.pos = ball.Pos();
                    // }
                    // else getballTask.player.pos = ball.Pos();//used to be interPoint + Utils::Polar2Vector(2*10, (interPoint-me.RawPos()).dir());

                    ///// add some prediction to make it rush faster
                    CGeoPoint inter = ZSkillUtils::instance()->getOurInterPoint(robotNum);
                    // double k_pre = fmin(fmin((ball.Vel() - me.Vel()).mod(), ball.Vel().mod())/ 15000, 0.2);
                    // //本意是添加预测信息，近球后取消预测，实际上由于不连续，会导致球规划突变，所以取消
                    // if (ball.RawPos().dist(me.RawPos())<400 && me.Vel().mod()>RUSH_SPEED) {
                    //     k_pre = 0.0;
                    // }
                    double k_pre = 0.0;
                    getballTask.player.pos = CGeoPoint(k_pre*inter.x()+(1-k_pre)*ball.Pos().x(), k_pre*inter.y()+(1-k_pre)*ball.Pos().y());
                    // double NormalizeDistance = min(ball.Pos().dist(me.Pos()), 300.0);
                    // double NormalizeVelocity = 2000*abs(me.Vel()*ball.Vel()/(ball.Vel().mod()*me.Vel().mod()+0.01));
                    double temp_RUSH_SPEED = RUSH_SPEED;
                    temp_RUSH_SPEED *= std::clamp((balltoMe.mod())/700,0.5,1.0);
                    if(ballVel.mod()>100) vel = Utils::Polar2Vector(temp_RUSH_SPEED + ballVel.mod(), ballVel.dir()); // used to be NormalizeDistance / 300.0 * NormalizeVelocity+ballVel.mod()
                    else vel = Utils::Polar2Vector(temp_RUSH_SPEED, angle);

                    if(!Utils::IsInField(getballTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE) || !Utils::IsInField(ball.Pos(),PARAM::Vehicle::V2::PLAYER_SIZE)){
                        Utils::MakeInField(getballTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE);
                        vel = CVector(0,0);
                    }
                    if (!(getballTask.player.flag&PlayerStatus::NOT_AVOID_PENALTY) && Utils::InTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY)){
                        getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY);
                        vel = CVector(0,0);
                    }
                    if (!(getballTask.player.flag&PlayerStatus::NOT_AVOID_PENALTY) && robotNum != goalieNumber && Utils::InOurPenaltyArea(getballTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)){
                        getballTask.player.pos = Utils::MakeOutOfOurPenaltyArea(ball.Pos(),PARAM::Vehicle::V2::PLAYER_SIZE);
                        vel = CVector(0,0);
                    }
                    if(IF_DEBUG) {
                        GDebugEngine::Instance()->gui_debug_line(getballTask.player.pos,getballTask.player.pos+Utils::Polar2Vector(400,angle),10,1001001);
                        // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 100), QString("velocity: %1").arg(vel.mod()).toLatin1());
                        // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 200), QString("distance: %1").arg(ball.Pos().dist(me.Pos())).toLatin1());
                    }
                    RUSH_DIR = angle;
                    setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, Utils::Normalize(angle), vel, 0, RUSH_ACC, RUSH_ROTATE_ACC, 400*10, 15,getballTask.player.flag));
                }


            }else{
                weakDribble = false;
                //frared > 3
                if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Rotate", COLOR_RED);
                //change temp
                TaskT newTask(getballTask);
                // PUSHTURN
                double radius = PARAM::Vehicle::V2::PLAYER_SIZE + PARAM::Field::BALL_SIZE;
                // double radius = me2Ball.mod();
                double vecDir = me.Dir();
                if(ball.Vel().mod() > 400){
                    vecDir = ball.Vel().dir();
                }
                CVector meVec = Utils::Polar2Vector(1, vecDir);
                double angleDiff = (targetPoint - me.RawPos()).theta(meVec);
                // double radius = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;   // aroundturnv2
                // double radius = 150;    //xaviturnv2
                CGeoPoint rot_center = ball.Valid() ? ball.Pos() : me.Pos()+Utils::Polar2Vector(radius, me.Dir())    /*+(me.Pos() - ball.Pos())*/  /*+ meVec*radius*/ /*+ meVec.rotate(rotdir*PARAM::Math::PI/2).unit()*radius*1.0*/;
                newTask.player.rotdir = 0;
                newTask.player.rotate_radius = radius;
                newTask.player.style = Cristiano_Ronaldo_dos_Santos_Aveiro_Turn;
                // newTask.player.style = AroundTurnV2;
                // newTask.player.style = XaviTurnV2;
                if(fraredOn < 25) {
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 100), QString("ROTATE SLOWDOWN!!!").toLatin1(), COLOR_YELLOW);
                    newTask.player.FORCE_ACC = true;
                    newTask.player.force_acc = 30;
                }
                else newTask.player.FORCE_ACC = false;
                newTask.player.pos = rot_center;
                newTask.player.angle = Utils::Normalize((TEST_REGULATION ? me.Dir()+PARAM::Math::PI/2 : Utils::Normalize((targetPoint - me.RawPos()).dir()) + KickRegulation::instance()->getRegulateAngle(robotNum)));
                // newTask.player.angle = Utils::Normalize((targetPoint - me.RawPos()).dir());
                GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(-500, -500), QString("rotate angle:%1").arg(newTask.player.angle).toLatin1());
                GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(50000, newTask.player.angle), COLOR_WHITE);
                // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + Utils::Polar2Vector(1000, newTask.player.angle), QString("angle: %1").arg(KickRegulation::instance()->getRegulateAngle(robotNum)).toLatin1(), 10, COLOR_YELLOW);
                newTask.player.dribble_power = DRIBBLE_POWER;
                newTask.player.dribble_power = (newTask.player.style == XaviTurnV2 && !IS_SIMULATION && fabs(angleDiff) > PARAM::Math::PI / 4)? 0 : DRIBBLE_POWER;
                newTask.player.max_speed = RONALDO_TURN_MAX_SPEED;
                newTask.player.max_rot_speed = RONALDO_TURN_MAX_ROT_SPEED;
                GDebugEngine::Instance()->gui_debug_line(targetPoint, me.RawPos(), 4);
                newTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
                setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(newTask));

                if(newTask.player.style == XaviTurnV2 && !IS_SIMULATION && fabs(angleDiff) > PARAM::Math::PI / 4) needdribble = false;


//                //aroundballturn
//                double radius = 200;
//                newTask.player.pos = ball.Pos();
//                newTask.player.rotate_radius = radius;
//                newTask.player.style = 2; //ronaldo turn
//                newTask.player.dribble_power = DRIBBLE_POWER;
//                newTask.player.angle = (targetPoint-me.RawPos()).dir(); //circle_out_angle
//                newTask.player.max_rot_speed = 6; //wmax

//                newTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
//                setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(newTask));


//                CVector vel = (getballTask.player.pos - me.Pos()).unit()*100;
//                angle = getballTask.player.angle;
//                auto&& angle_diff = fabs(Utils::Normalize(me.Dir() - angle));
//                double limit_angle_diff = Utils::limitRange(angle_diff,0.0,PARAM::Math::PI/4);
//    //            auto&& bias_dir = Utils::Normalize(me.Dir()+limit_angle_diff+PARAM::Math::PI/3);

//                CVector meme = Utils::Polar2Vector(1, me.Dir());
//                CVector meme2target = Utils::Polar2Vector(1, angle);
//                double me_angle_diff = meme2target.theta(meme);
//                int isAntiCircle = me_angle_diff > 0 ? 1 : -1;
//                double bias_dir = meme.rotate(-isAntiCircle*PARAM::Math::PI/2).dir();

//                auto&& p = PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER;
//                auto&& limit_dist = (180+p)*angle_diff*1.0-p;
//                getballTask.player.pos = ball.Pos();//+Utils::Polar2Vector(limit_dist, bias_dir);

//                //红外触发达到一定程度时，原地持球
//                if(angle_diff<PARAM::Math::PI/8)
//                    //chh changed
//                    getballTask.player.pos = me.Pos();
//    //                getballTask.player.pos = me.Pos()+(targetPoint-me.Pos()).unit()*50;
//                if(fraredOn>20) vel = CVector(0,0);
//                if(IF_DEBUG) {
//                    GDebugEngine::Instance()->gui_debug_line(getballTask.player.pos,getballTask.player.pos+Utils::Polar2Vector(400,angle),10,255255255);
//                    GDebugEngine::Instance()->gui_debug_msg(getballTask.player.pos+Utils::Polar2Vector(400,angle),QString("d:%1 %2 %3").arg(angle_diff).arg(limit_angle_diff).arg(limit_dist).toLatin1(),10,255255255);
//                }

//                setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, angle,
//                                                  vel,0,
//                                                  450*10, RUSH_ROTATE_ACC / 2.0,
//                                                  450*10, 10,
//                                                  getballTask.player.flag));

            }
        }

    /***************** inter touch *****************/
    if(getBallMode == GetBallModes::INTER_TOUCH) {


        // const double INTERPOINT_BACKJUMP_THRESHOLD = 800.0;
        // const double INTERPOINT_BACKJUMP_RATIO = 5.0;
        // const double NEAR_LAST_INTERPOINT_THRESHOLD = 300.0;

        // if(hasLastInterTouchPoint){
        //     // GDebugEngine::Instance()->gui_debug_msg(interPoint+CVector(-300, -500), "hasLastInterPoint!!!", COLOR_RED);

        //     double ball2meDist = ball.RawPos().dist(me.RawPos());
        //     double ball2interDist = ball.RawPos().dist(interPoint);
        //     double me2interDist = me.RawPos().dist(interPoint);
        //     double me2lastInterDist = me.RawPos().dist(lastInterTouchPoint);

        //     bool meNearThanInter = ball2meDist + INTERPOINT_BACKJUMP_THRESHOLD < ball2interDist;
        //     bool lastNearThanNow = me2lastInterDist * INTERPOINT_BACKJUMP_RATIO < me2interDist;
        //     bool meNearLastInter = me2lastInterDist < NEAR_LAST_INTERPOINT_THRESHOLD;

        //     if((meNearThanInter && lastNearThanNow && meNearLastInter)){
        //         interPoint = lastInterTouchPoint;
        //         GDebugEngine::Instance()->gui_debug_msg(interPoint+CVector(-300, -300), "BackJump Use Last!!!", COLOR_RED);
        //     }else{
        //         lastInterTouchPoint = interPoint;
        //     }


        // }else{
        //     lastInterTouchPoint = interPoint;
        //     hasLastInterTouchPoint = true;
        // }


        //        getballTask.player.angle = (targetPoint - me.RawPos()).dir() * 0.75 + (ball.RawPos() - me.RawPos()).dir() * 0.25;
        //        GDebugEngine::Instance()->gui_debug_line(me.RawPos(), me.RawPos()+Utils::Polar2Vector(99999, getballTask.player.angle), COLOR_RED);
        //        double beta = Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - (targetPoint - me.RawPos()).dir());
        //        double alpha = atan2(power * sin(beta) / 0.7 + 1e-5, ball.Vel().mod() + power * cos(beta) / 0.7 + 1e-5);
        //        getballTask.player.angle = (targetPoint - me.RawPos()).dir() + beta - alpha;
        double inVel;
        if(ball.Vel().mod2() > FRICTION * ball2Me.mod())
            inVel = sqrt(ball.Vel().mod2() - FRICTION * ball2Me.mod());
        else
            inVel = ball.Vel().mod();
        double beta = Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - (targetPoint - me.RawPos()).dir()); // bugs here:me.RawPos() should be interpoint when far
        if(Utils::InTheirPenaltyArea(targetPoint,0))  power *= 1;   //射门球速限制

        // double alpha = atan2(power * sin(beta) / 0.88 + 1e-5, inVel + power * cos(beta) / 0.88 + 1e-5);
        // //        if(abs(beta) > PARAM::Math::PI / 6) alpha = atan2(power * sin(beta) / 0.3 + 1e-5, inVel + power * cos(beta) / 0.3 + 1e-5);
        // getballTask.player.angle = (targetPoint - me.RawPos()).dir() + beta - alpha;

        // new version, have kn, kt two factors, kn, kt = 1,1 means perfact reflaction, -1, 1 means no reflaction, just vel add
        // find alpha, kp*sin(alpha) + kn*v0*sin(alpha)*cos(beta-alpha) - kt*v0*cos(alpha)sin(beta-alpha) = 0
        // calc with newton method
        // added by chh

        /* version 3.0, have a decay factor e.
         * e means the ball vel decay on the vertical direction(vertical to the ball line)
         * fomula:kp*sin(alpha) = e*v0*sin(beta-alpha)
         * find alpha, kp*sin(alpha) - e*v0*sin(beta)*cos(alpha) + e*v0*cos(beta)*sin(alpha) = 0
         * calc with newton method
         * added by wzf
         * theory:
         * consider two directions of the whole reflection process: parallel and vertical to the ball line.
         * 1. parallel direction: 
         *   - power refers to the expected vel after reflection
         *   - we have: parallel ball inVel, expected output ball vel.
         *   - consider as situation that ball is almost static in the mouth of robot before kicked out, so all the parallel kinetic energy is given by the robot
         *   - model flaw here: ignore the velocity addition of the inVel and the power
         * 2. vertical direction:
         *   - take friction into account: a decay factor e
         *   - e increase: the angle for compensation decrease
         *   - e decrease: the angle for compensation increase
        */

        double alpha = beta/2;
        double e = 0.5;//e增大touch角度逆时针偏      
        // if(chip) e = 0.45;            
        if(Utils::InTheirPenaltyArea(targetPoint,0)) e = 0.5;        
        // for (int j = 0; j < 5; j++) {
        //     // alpha = alpha - ( power*sin(alpha) + kn*inVel*sin(alpha)*cos(beta-alpha) - kt*inVel*cos(alpha)*sin(beta-alpha) ) / ( power*cos(alpha) + (kn+kt)*inVel*cos(2*alpha-beta) + 1e-5 );
        //     alpha = alpha - ( power*sin(alpha) - e*inVel*sin(beta)*cos(alpha) + e*inVel*cos(beta)*sin(alpha) ) / ( power*cos(alpha) + e*inVel*sin(beta)*sin(alpha) + e*inVel*cos(beta)*cos(alpha) + 1e-5 );

        // }

        // 在version 3.0的基础上考虑touch的距离L，通过求解非线性方程组f1,f2得出alpha
        double gamma = alpha;
        double L = (targetPoint - me.RawPos()).mod();
        double l = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
        double f1 = 0, f2 = 0, j11 = 0, j12 = 0, j21 = 0, j22 = 0;
        for (int j = 0; j < 5; j++) {
            f1 = e * inVel * sin(beta - alpha) - power * sin(gamma);
            f2 = L * sin(gamma - alpha) - l * sin(gamma);
            j11 = -e * inVel * cos(beta - alpha);
            j12 = -power * cos(gamma);
            j21 = -L * cos(gamma - alpha);
            j22 = L * cos(gamma - alpha) - l * cos(gamma);
            alpha -= (j22 * f1 -j12 * f2) / (j11 * j22 - j12 * j21);
            gamma -= (j11 * f2 -j21 * f1) / (j11 * j22 - j12 * j21);
        }

        getballTask.player.angle = (targetPoint - me.RawPos()).dir() + alpha;
        
        double alpha_ang = alpha * 180/PARAM::Math::PI;
        // alpha_ang = 0;                                                  
        // alpha = alpha_ang *PARAM::Math::PI/180;
        // getballTask.player.angle = (targetPoint - me.RawPos()).dir() + alpha;

        if(touch_debug) {   
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-0*index), QString("E: %1").arg(e).toLatin1(), COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-8*index), QString("IN_VEL: %1").arg(inVel).toLatin1(), COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-9*index), QString("x: %1").arg(ball2Me.mod()).toLatin1(), COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-10*index), QString("POWER: %1").arg(power).toLatin1(), COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-11*index), QString("TARGET_RAWANGLE: %1").arg((targetPoint - me.RawPos()).dir()).toLatin1(), COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-12*index), QString("TARGET_ANGLE: %1").arg((targetPoint - me.Pos()).dir()).toLatin1(), COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-13*index), QString("TOUCH_ANGLE: %1").arg(getballTask.player.angle).toLatin1(), COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500, 4300-14*index), QString("ALPHA: %1").arg(alpha_ang).toLatin1(), COLOR_WHITE);

        }
        
        CVector projection2Me = me.RawPos() - ballLineProjection;

        // double interTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
        double me2ProT = predictedTime(me, ballLineProjection + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, getballTask.player.angle));
        // double ball2proT = (ball.Vel().mod() - std::sqrt(ball.Vel().mod()*ball.Vel().mod() - 2 * FRICTION * (ball.RawPos() - ballLineProjection).mod())) / FRICTION;
        if(IF_DEBUG) {
            // intertouch debug
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*0.7, -PARAM::Math::PI/1.5), QString("tc:%1 %2").arg(me2ProT,3,'f',2).arg(alpha,3,'f',2).toLatin1(), COLOR_YELLOW);
            GDebugEngine::Instance()->gui_debug_line(me.RawPos(), CGeoPoint(me.RawPos().x() + 600*cos(getballTask.player.angle), me.RawPos().y() + 600*sin(getballTask.player.angle)), COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_line(me.RawPos(), CGeoPoint(me.RawPos().x() + 600*cos((targetPoint - me.RawPos()).dir()), me.RawPos().y() + 600*sin((targetPoint - me.RawPos()).dir())), 10, 255255255);
        }

        bool FORCE_PROJ_INTER = false;

        // wzf modified: add a static point to avoid fluctuation
        // double stableDist = 50*10 + ball.Vel().mod() * (2000 - ballLineProjection.dist(me.RawPos())) / 2000 * 0.73;
        double stableDist = 31*10 + ball.Vel().mod() * 0.25;
        bool interBehindProjection = (ball.RawPos() - interPoint).mod() > (ball.RawPos() - ballLineProjection).mod();
        // GDebugEngine::Instance()->gui_debug_arc(me.Pos(), stableDist, 0.0f, 360.0f, COLOR_YELLOW);
        if (FORCE_PROJ_INTER || (shootGoal && fabs(Utils::Normalize(ball2Me.dir() -  ball.Vel().dir())) < 15 * PARAM::Math::PI / 180) ||
            (fabs(Utils::Normalize(ball2Me.dir() -  ball.Vel().dir())) < 30 * PARAM::Math::PI / 180 && 
            (ball.RawPos() - me.RawPos()).mod() < stableDist  && 
            interBehindProjection &&
            // me2ProT - ball2proT < 0.22 && ball2proT > 0.3 &&
            fabs(Utils::Normalize(ball2Projection.dir() - ball.Vel().dir())) < 0.1)) {   //比预测的截球点近且离车比较近，不太会变了，去垂点
            // if ((ball.RawPos() - me.RawPos()).mod() >= 20*10) {
            //     getballTask.player.pos = ballLineProjection + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, getballTask.player.angle);
            //     lastBallLineProjection = ballLineProjection;
            //     if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Inter Touch", COLOR_GREEN);
            // }
            // else {
            //     getballTask.player.pos = lastBallLineProjection + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, getballTask.player.angle);
            //     if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Inter Touch", COLOR_YELLOW);//离车很近了，垂点视为不变
            // }
            getballTask.player.pos = ballLineProjection + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER-5, getballTask.player.angle);
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*1.5, -PARAM::Math::PI/1.5), QString("in:%1 ").arg(fabs(Utils::Normalize(beta-alpha))).toLatin1(), COLOR_YELLOW);
            if (fabs(Utils::Normalize(beta-alpha)) > 50*PARAM::Math::PI/180){
                if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*2, -PARAM::Math::PI/1.5), "avoid collision", COLOR_GREEN);
                getballTask.player.pos = ballLineProjection + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, getballTask.player.angle);
            }
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Inter Touch", COLOR_GREEN);
            lastBallLineProjection = ballLineProjection;
        }
        else {
            // wzf modified: normal intertouch
            getballTask.player.pos = interPoint + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, getballTask.player.angle);
            if (fabs(Utils::Normalize(beta-alpha)) > 50*PARAM::Math::PI/180){
                // if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*2, -PARAM::Math::PI/1.5), "avoid collision", COLOR_GREEN);
                // getballTask.player.pos = interPoint + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER-20, getballTask.player.angle);
            }
            lastBallLineProjection = ballLineProjection;
            // if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Inter Touch", COLOR_RED); //比较远，去预测的截球点
        }
        getballTask.player.pos = interPoint + Utils::Polar2Vector(-(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER), getballTask.player.angle); // 2026 shengsai

        GDebugEngine::Instance()->gui_debug_msg(me.RawPos()+CVector(200, -300), QString("GTA: %1").arg(fabs(Utils::Normalize(me.Dir() - ball.Vel().dir())) / PARAM::Math::PI * 180.0).toLatin1(), COLOR_GREEN);

        if (fabs(Utils::Normalize(beta-alpha)) > 50*PARAM::Math::PI/180){
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*2, -PARAM::Math::PI/1.5), "avoid collision", COLOR_GREEN);
            getballTask.player.pos = interPoint + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER/*-20*/, getballTask.player.angle);
        }
        if ((fabs(Utils::Normalize(me2Ball.dir() - ball.Vel().dir())) < PARAM::Math::PI / 4) ||
                (fabs(Utils::Normalize(me2Ball.dir() - ball.Vel().dir())) < PARAM::Math::PI / 2 && me2Ball.mod() <= 40*10)){//追在球屁股后面，且可能撞上球
            getballTask.player.pos = getballTask.player.pos + (projection2Me / projection2Me.mod() * 40*10);//跑到球的侧面
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Inter Touch", COLOR_RED);
        }
        if (Utils::InTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY)){
            getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY,ball.Vel().dir());
        }
        if (robotNum != goalieNumber && Utils::InOurPenaltyArea(getballTask.player.pos,2*PARAM::Vehicle::V2::PLAYER_SIZE)){
            getballTask.player.pos = Utils::MakeOutOfOurPenaltyArea(getballTask.player.pos,2*PARAM::Vehicle::V2::PLAYER_SIZE,ball.Vel().dir());
        }
        getballTask.player.flag |= PlayerStatus::MIN_DSS;
        if(me2Ball.mod() < 100*10){
            setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,
                                              CVector(0,0),0,
                                              /*450*10*/500*10, 30,
                                              400*10, 15,
                                              getballTask.player.flag));
        }
        else{
            setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,getballTask.player.flag));
        }
        // GDebugEngine::Instance()->gui_debug_arc(interPoint, 100, 0.0f, 360.0f, COLOR_WHITE);
        power = KickRegulation::instance()->getRegulateTouchPower(power, alpha, beta, inVel, e, chip);
        GDebugEngine::Instance()->gui_debug_msg(ball.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*1.5, -PARAM::Math::PI/1.5), QString("ITpower: %1").arg(power).toLatin1(), COLOR_YELLOW);
    }
    /*************** chase kick **************/
    if (getBallMode == GetBallModes::CHASE) {  
        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Chase Kick", COLOR_RED);
        const double ballSpeed = ball.Vel().mod();
        const CVector ballDir = ballSpeed > 1e-6 ? ball.Vel().unit() : Utils::Polar2Vector(1.0, (targetPoint - ball.RawPos()).dir());

        // Use interPoint only as a bounded point on the ball line to avoid prediction jumps.
        double leadDist = std::clamp(ballSpeed * 0.25, 100.0, 800.0);
        if (Utils::IsInField(interPoint)) {
            const double interLeadDist = (interPoint - ball.RawPos()) * ballDir;
            if (interLeadDist > 0.0) leadDist = std::clamp(interLeadDist, 100.0, 1200.0);
        }
        CGeoPoint chaseTouchPoint = ball.RawPos() + ballDir * leadDist;

        // Predict the ball velocity at the contact point.
        const double touchBallSpeed = sqrt(std::max(0.0, ballSpeed * ballSpeed - FRICTION * leadDist));
        const CVector touchBallVel = ballDir * touchBallSpeed;

        // Cancel the relative lateral velocity with a bounded angled impulse.
        CVector touchPoint2Target = targetPoint - chaseTouchPoint;
        const double desiredBallDir = touchPoint2Target.mod() > 1e-6 ? touchPoint2Target.dir() : ballDir.dir();
        const CVector desiredDir = Utils::Polar2Vector(1.0, desiredBallDir);
        const CVector normalDir = desiredDir.rotate(PARAM::Math::PI / 2.0);
        const CVector relativeInVel = touchBallVel - me.Vel();
        const double lateralRemainFactor = 0.5;
        const double lateralRelativeSpeed = std::clamp(relativeInVel * normalDir, -800.0, 800.0);
        const CVector lateralResidual = normalDir * (lateralRemainFactor * lateralRelativeSpeed);
        const CVector desiredBallVel = Utils::Polar2Vector(std::max(power, 1.0), desiredBallDir);
        const CVector kickImpulse = desiredBallVel - lateralResidual;
        const double rawTouchDir = power > 1e-6 && kickImpulse.mod() > 1e-6 ? kickImpulse.dir() : desiredBallDir;
        const double maxImpulseCompensation = 25.0 * PARAM::Math::PI / 180.0;
        const double impulseCompensation = std::clamp(Utils::Normalize(rawTouchDir - desiredBallDir), -maxImpulseCompensation, maxImpulseCompensation);
        double touchDir = Utils::Normalize(desiredBallDir + impulseCompensation);

        // Keep the ball in the front control cone while approaching the contact point.
        const double faceBallDir = me2Ball.mod() > 1e-6 ? me2Ball.dir() : touchDir;
        const double maxBallFrontOffset = 24.0 * PARAM::Math::PI / 180.0;
        touchDir = Utils::Normalize(faceBallDir + std::clamp(Utils::Normalize(touchDir - faceBallDir), -maxBallFrontOffset, maxBallFrontOffset));
        getballTask.player.angle = touchDir;
        getballTask.player.pos = chaseTouchPoint + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, touchDir);

        getballTask.player.pos = Utils::MakeInField(getballTask.player.pos, PARAM::Vehicle::V2::PLAYER_SIZE);
        if (Utils::InTheirPenaltyArea(getballTask.player.pos, AVOID_PENALTY)) {
            getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos, AVOID_PENALTY, ball.Vel().dir());
        }
        if (robotNum != goalieNumber && Utils::InOurPenaltyArea(getballTask.player.pos, 2 * PARAM::Vehicle::V2::PLAYER_SIZE)) {
            getballTask.player.pos = Utils::MakeOutOfOurPenaltyArea(getballTask.player.pos, 2 * PARAM::Vehicle::V2::PLAYER_SIZE, ball.Vel().dir());
        }

        // Reach the contact point with a non-zero closing velocity instead of stopping behind the ball.
        const double contactGap = std::max(0.0, me2Ball.mod() - PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER);
        const double closingVel = std::clamp(300.0 + contactGap * 0.8, 300.0, 900.0);
        CVector chaseVel = touchBallVel + Utils::Polar2Vector(closingVel, touchDir);
        if (chaseVel.mod() > RUSH_MAX_SPEED) chaseVel = chaseVel.unit() * RUSH_MAX_SPEED;

        getballTask.player.flag |= PlayerStatus::MIN_DSS;
        setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle, chaseVel, 0, getballTask.player.flag));

        if (IF_DEBUG) {
            GDebugEngine::Instance()->gui_debug_arc(chaseTouchPoint, 100, 0, 360, COLOR_RED);
            GDebugEngine::Instance()->gui_debug_line(ball.RawPos(), chaseTouchPoint, COLOR_RED);
            GDebugEngine::Instance()->gui_debug_line(chaseTouchPoint, chaseTouchPoint + Utils::Polar2Vector(600, desiredBallDir), COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_line(chaseTouchPoint, chaseTouchPoint + Utils::Polar2Vector(600, getballTask.player.angle), COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_msg(me.Pos() + Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI / 1.5), QString("CHASE lead:%1 comp:%2 close:%3").arg(leadDist, 0, 'f', 0).arg(impulseCompensation * 180.0 / PARAM::Math::PI, 0, 'f', 1).arg(closingVel, 0, 'f', 0).toLatin1(), COLOR_YELLOW);
        }
    }

    /************inter get ball************/
    if (getBallMode == GetBallModes::INTER) {
        CVector projection2Me = me.RawPos() - ballLine.projection(me.RawPos());
        CVector interPoint2Ball = ball.RawPos() - interPoint;
        CVector interPoint2Me = me.RawPos() - interPoint;
        // getballTask.player.angle = (me.Pos() - ball.RawPos()).dir();//面向球截球
        // getballTask.player.angle = me2Ball.dir();//面向球截球
        getballTask.player.angle = ball.Vel().dir() + PARAM::Math::PI; //面向球速截球
        // getballTask.player.angle = Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI);
        getballTask.player.flag |= PlayerStatus::MIN_DSS; ///这种情况把dss开到最小，否则容易因为避障请不到球 by jsh 2019/6/27
        bool interBehindProjection = (ball.RawPos() - interPoint).mod() > (ball.RawPos() - ballLine.projection(me.RawPos())).mod();
        double inVel;
        if(ball.Vel().mod2() > FRICTION * ball2Me.mod())
            inVel = sqrt(ball.Vel().mod2() - FRICTION * ball2Me.mod());
        else
            inVel = ball.Vel().mod();
        int regulation = (int)(inVel/300);
        CGeoPoint new_interPoint = ballLine.projection(me.RawPos())+ Utils::Polar2Vector(-25*regulation, getballTask.player.angle);
        bool interBehindnewinter = (ball.RawPos() - interPoint).mod() > (ball.RawPos() - new_interPoint).mod();

        bool useFacingBallSpecialInter = false; // originally true before 5.12, 2026

        if (useFacingBallSpecialInter &&( 
            me.RawPos().dist(ballLine.projection(me.RawPos())) < 500/*old 500*/ && 
            me2Ball.mod()<200*10/* old 100*10 */ && 
            fabs(Utils::Normalize(ball2Projection.dir() - ball.Vel().dir()))<0.1 && 
            fabs(Utils::Normalize(me.Dir() - ball.Vel().dir() - PARAM::Math::PI))<PARAM::Math::PI/6 && 
            interBehindProjection &&
            fabs(Utils::Normalize(ball2Me.dir() - ball.Vel().dir())) < PARAM::Math::PI / 5 ||
            me.RawPos().dist(ballLine.projection(me.RawPos())) < 140 && interPoint2Me.mod() <1500 && interBehindProjection)) {
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Intercept", COLOR_WHITE);
            getballTask.player.pos = ballLine.projection(me.RawPos());

            if(USE_NEW_INTER && interBehindnewinter){
                // getballTask.player.angle = ball.Vel().dir()+ M_PI;           //面向球速截球           
                getballTask.player.pos = new_interPoint;
                if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Intercept with new!", COLOR_WHITE);

            }
        }
        //普通情况，计算接球点
        else {
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Intercept", COLOR_RED);
            double dirDiff = Utils::Normalize(abs(me2Ball.dir() - interPoint2Ball.dir()));
            double interDiff = abs(Utils::Normalize(interPoint2Me.dir() - interPoint2Ball.dir()));
            if(USE_RUSH) getballTask.player.pos = interPoint;
            else if ((fabs(Utils::Normalize(me2Ball.dir() - ball.Vel().dir())) < PARAM::Math::PI / 4) ||
                    (fabs(Utils::Normalize(me2Ball.dir() - ball.Vel().dir())) < PARAM::Math::PI / 2 && me2Ball.mod() <= 40*10))//追在球屁股后面，且可能撞上球
                {
                    getballTask.player.pos = interPoint + (projection2Me / projection2Me.mod() * 40*10);//跑到球的侧面
                    if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Intercept case 1", COLOR_RED);
                }

            else{
                getballTask.player.pos = interPoint;
                if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Intercept case 2", COLOR_RED);
            }
            // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(-200, 400), QString("INT_A %1, %2").arg(getballTask.player.pos.x()).arg(getballTask.player.pos.y()).toLatin1(), COLOR_GREEN);
        }

        if(USE_RUSH) getballTask.player.pos = interPoint;// + projection2Me.unit() * 15;
        // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(-200, 200), QString("INT_B %1, %2").arg(getballTask.player.pos.x()).arg(getballTask.player.pos.y()).toLatin1(), COLOR_GREEN);}
        else if ((fabs(Utils::Normalize(me2Ball.dir() - ball.Vel().dir())) < PARAM::Math::PI / 4) ||
                (fabs(Utils::Normalize(me2Ball.dir() - ball.Vel().dir())) < PARAM::Math::PI / 2 && me2Ball.mod() <= 40*10))//追在球屁股后面，且可能撞上球
            getballTask.player.pos = interPoint + (projection2Me / projection2Me.mod() * 40*10);//跑到球的侧面
        else
            getballTask.player.pos = interPoint;// + projection2Me.unit() * 15;



        CGeoPoint projectionPoint = ballLine.projection(me.RawPos());
        bool useShortInter = false; // 2026.4.15, mly, 如果小车距离垂足很近，但interPoint后移严重，强行沿着垂线截球
        if(USE_NEW_INTERPREDICT) useShortInter = false;
        if(/*!USE_RUSH || */fabs(Utils::Normalize(ball.Vel().dir() - (ball.Pos() - me.Pos()).dir())) < PARAM::Math::PI / 4) useShortInter = false;
        double shortInterExtra = 1000;
        if (useShortInter && !useInterLock && (((ball.RawPos() - projectionPoint).mod() < (ball.RawPos() - interPoint).mod() - shortInterExtra) || fabs(ball.Vel().dir() - (interPoint - me.RawPos()).dir()) < PARAM::Math::PI / 6)) {
            double shortInterBias = pow((interPoint - projectionPoint).mod(), 0.5); // 指数越接近1，越靠近预测点
            getballTask.player.pos = projectionPoint + (projectionPoint - ball.RawPos()).unit() * shortInterBias;
            GDebugEngine::Instance()->gui_debug_msg(projectionPoint+CVector(-200, 200), "shortinter!!!", COLOR_RED);
            GDebugEngine::Instance()->gui_debug_msg(projectionPoint+CVector(-200, 500), QString("%1, %2").arg((interPoint - projectionPoint).mod()).arg(shortInterBias).toLatin1(), COLOR_RED);
        }

        CVector preDir = ball.Vel().mod() > 200? ball.Vel().unit():CVector(-1, 0);
        if (Utils::InTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY)){
            getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY,preDir.dir());
        }
        if (robotNum != goalieNumber && Utils::InOurPenaltyArea(getballTask.player.pos,2*PARAM::Vehicle::V2::PLAYER_SIZE))
            getballTask.player.pos = Utils::MakeOutOfOurPenaltyArea(getballTask.player.pos,2*PARAM::Vehicle::V2::PLAYER_SIZE,preDir.dir());

        // if((me.RawPos().dist(ballLineProjection) < 50) && USE_NEW_INTER) getballTask.player.angle = ball.Vel().dir()+ M_PI;  
        // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(-200, -200), QString("INT_C %1, %2").arg(getballTask.player.pos.x()).arg(getballTask.player.pos.y()).toLatin1(), COLOR_GREEN);



        // CGeoPoint projectionPoint = ballLine.projection(me.RawPos());
        if(IF_DEBUG) {
            GDebugEngine::Instance()->gui_debug_x(projectionPoint, COLOR_RED, 0);  // 绘制X标记
            GDebugEngine::Instance()->gui_debug_line(me.RawPos(), projectionPoint, COLOR_GREEN);  // 绘制连接线
            GDebugEngine::Instance()->gui_debug_x(interPoint, COLOR_CYAN, 0);  // 绘制X标记
            GDebugEngine::Instance()->gui_debug_line(me.RawPos(), interPoint, COLOR_YELLOW);  // 绘制连接线
            GDebugEngine::Instance()->gui_debug_x(getballTask.player.pos, COLOR_ORANGE, 0);  // 绘制X标记
            GDebugEngine::Instance()->gui_debug_line(getballTask.player.pos, interPoint, COLOR_BLUE);  // 绘制连接线
        }

        if(useInterLock) {
            if (!isInterPointLocked) {
                if (lastGetBallMode == GetBallModes::INTER) {
                    interLockCounter++;
                } else {
                    interLockCounter = 0;
                    isInterPointLocked = false;
                    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6500, 500), "INTERCNT RESET2!!!!!!!!!!!!!!!!!", COLOR_WHITE);

                }
                
                GDebugEngine::Instance()->gui_debug_msg(
                    CGeoPoint(interPoint) + Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5),
                    QString("INTER UPDATING! Counter: %1/%2").arg(interLockCounter).arg(INTER_LOCK_FRAME).toLatin1(), 
                    COLOR_WHITE
                );
                
                if (interLockCounter >= INTER_LOCK_FRAME) {
                    isInterPointLocked = true;
                    lockedInterPoint = getballTask.player.pos;
                    GDebugEngine::Instance()->gui_debug_msg(
                        CGeoPoint(interPoint) + Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5),
                        QString("InterPoint LOCKED at counter %1!").arg(interLockCounter).toLatin1(),
                        COLOR_GREEN
                    );
                }
            } else {
                getballTask.player.pos = lockedInterPoint;
                GDebugEngine::Instance()->gui_debug_msg(
                    CGeoPoint(interPoint) + Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5),
                    QString("USING LOCKED Point! Counter: %1").arg(interLockCounter).toLatin1(),
                    COLOR_YELLOW
                );
            }
        }
        // if( // !IS_SIMULATION &&
        //     fabs(Utils::Normalize(me.Dir() - (ball.Vel().dir() + PARAM::Math::PI))) < 45 * PARAM::Math::PI / 180 // facing the ball
        //     && me.Pos().dist(ballLine.projection(me.Pos())) < ball.Pos().dist(ballLine.projection(me.Pos())) / 2 // near ballLine 
        //     && me.Pos().dist(ballLine.projection(me.Pos())) < 500
        //     && ball.Vel().mod() < 1500 // ball moving slowly
        //     && fabs(Utils::Normalize(me.Vel().mod() < 1000 || me.Vel().dir() - ball.Vel().dir() < 60 * PARAM::Math::PI / 180))) // robot moving slowly or backing
        // {
        //     getballTask.player.pos = ball.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, ball.Vel().dir());// + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, ball.Vel().dir());
        //     setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle, getballTask.player.flag));
        //     GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5), "Direct Chase for Inter!", COLOR_RED);
        // }
        // // getballTask.player.dribble_power = 3; // 2026 national
        // else setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle, getballTask.player.flag));
        setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle, getballTask.player.flag));
    }
    /*******************get ball out of their mouth!!!******************/
    if (getBallMode == GetBallModes::ROBBERY) {
        // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend", COLOR_YELLOW);
        const PlayerVisionT& theirHoldingPlayer = pVision->theirPlayer(ZSkillUtils::instance()->getTheirHoldingPlayer());
        CGeoPoint ballPos = ball.Valid() ? ball.Pos() : theirHoldingPlayer.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, theirHoldingPlayer.Dir());
        // double dir = theirHoldingPlayer.Dir();
        double dir = (ballPos - theirHoldingPlayer.Pos()).dir();
        GDebugEngine::Instance()->gui_debug_line(theirHoldingPlayer.Pos(), theirHoldingPlayer.Pos() + Utils::Polar2Vector(99999, dir),  COLOR_YELLOW);
        CVector offset = Utils::Polar2Vector(100, dir);
        double mydir = me.Dir();
        double targetDir = Utils::Normalize(PARAM::Math::PI + dir);
        CVector me2enemy = theirHoldingPlayer.Pos() - me.Pos();
        double scrapeBallLimit = 80;
        double scrapeAng = fmax(0, fmin(scrapeBallLimit, fraredOn-10)) * PARAM::Math::PI / (3*scrapeBallLimit);
        // if(fabs(Utils::Normalize(targetDir - mydir)) > PARAM::Math::PI / 6 || fabs(Utils::Normalize(me2Ball.dir() - targetDir)) > PARAM::Math::PI / 6){
        //     getballTask.player.pos = ballPos + offset;
        //     getballTask.player.angle = Utils::Normalize(me2Ball.dir());
        //     GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend-1", COLOR_YELLOW);
        // }
        // else if(fraredOn > 10) {
        //     getballTask.player.pos = ballPos + offset * 4;
        //     getballTask.player.angle = Utils::Normalize((targetPoint-me.Pos()).dir());
        //     GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend-2", COLOR_YELLOW);
        // }
        // else{
        //     getballTask.player.pos = ballPos;
        //     getballTask.player.angle = Utils::Normalize(targetDir /* + scrapeAng */);
        //     GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend-3", COLOR_YELLOW);
        // }
        double dAngle = fabs(Utils::Normalize((me.Pos() - ballPos).dir() - (theirHoldingPlayer.Pos() - ballPos).dir()));
        bool Def1 = false;
        if(dAngle < PARAM::Math::PI / 3 && fraredOn <= 10){ // 2026.5.31, mly
            Def1 = true;
            const CGeoPoint enemyPos = theirHoldingPlayer.Pos();
            const double safeRadius = 250; // can tune here!!!

            CVector ball2MeForRob = me.Pos() - ballPos;
            double side = Utils::Normalize(ball2MeForRob.dir() - dir) >= 0 ? 1.0 : -1.0;
            double robDir = Utils::Normalize(dir + side * PARAM::Math::PI / 4);

            CGeoPoint fallbackPos = ballPos + Utils::Polar2Vector(150, robDir);
            CGeoPoint robTarget = fallbackPos;

            CVector enemy2Me = me.Pos() - enemyPos;
            double dist = enemy2Me.mod();

            if(dist > safeRadius + 1.0) {
                CVector u = enemy2Me / dist;
                CVector perp(-u.y(), u.x());

                double baseLen = safeRadius * safeRadius / dist;
                double sideLen = safeRadius * sqrt(dist * dist - safeRadius * safeRadius) / dist;

                CGeoPoint tanP1 = enemyPos + u * baseLen + perp * sideLen;
                CGeoPoint tanP2 = enemyPos + u * baseLen + perp * (-1 * sideLen);

                CGeoLine tangent1(me.Pos(), tanP1);
                CGeoLine tangent2(me.Pos(), tanP2);
                CGeoLine robRay(ballPos, robDir);

                CGeoPoint inter1 = robRay.Intersection(tangent1);
                CGeoPoint inter2 = robRay.Intersection(tangent2);

                CVector rayUnit = Utils::Polar2Vector(1.0, robDir);

                bool valid1 = inter1.x() > -9000 &&
                            ((inter1 - ballPos) * rayUnit) > 0 &&
                            inter1.dist(enemyPos) > safeRadius - 5;

                bool valid2 = inter2.x() > -9000 &&
                            ((inter2 - ballPos) * rayUnit) > 0 &&
                            inter2.dist(enemyPos) > safeRadius - 5;

                if(valid1 && valid2) {
                    robTarget = inter1.dist(fallbackPos) < inter2.dist(fallbackPos) ? inter1 : inter2;
                } else if(valid1) {
                    robTarget = inter1;
                } else if(valid2) {
                    robTarget = inter2;
                }
            }

            getballTask.player.pos = robTarget;
            getballTask.player.angle = Utils::Normalize(me2Ball.dir());

            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend-1", COLOR_YELLOW);
        }
        else if(dAngle >= PARAM::Math::PI / 3 && fraredOn <= 10){
            getballTask.player.pos = ballPos + offset;
            getballTask.player.angle = Utils::Normalize(me2Ball.dir());
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend-1.5", COLOR_YELLOW);
        }
        else if(fraredOn > 10) {
            getballTask.player.pos = ballPos + offset * 4;
            getballTask.player.angle = Utils::Normalize((targetPoint-me.Pos()).dir());
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend-2", COLOR_YELLOW);
        }
        else{
            getballTask.player.pos = ballPos;
            getballTask.player.angle = Utils::Normalize(targetDir /* + scrapeAng */);
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend-3", COLOR_YELLOW);
        }
        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.8, -PARAM::Math::PI/1.5), QString("ScrapeAng:%1").arg(scrapeAng).toLatin1(), COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_arc(ballPos, 300, 0, 360, COLOR_YELLOW);
        bool USE_TIGERS_ROB = false;
        if(!USE_TIGERS_ROB) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend", COLOR_YELLOW);
            if(!Def1 || ((ballPos - me.Pos()).mod() < 300 && me.Vel().mod() < 1300 && 
                fabs(Utils::Normalize(ball2Me.dir() - theirHoldingPlayer.Dir())) < PARAM::Math::PI / 2)) // decrease chance to crash on other bot, but may rob ball reluctantly
                {
                    setSubTask(PlayerRole::makeItSimpleGoto(robotNum, getballTask.player.pos, getballTask.player.angle, 0));
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2.5, PARAM::Math::PI/1.5), "Rob send 1", COLOR_YELLOW);
                }
            else if(Def1){
                if((ballPos - me.Pos()).mod() < 1000 && me.Vel().mod() < 1300) {
                    setSubTask(PlayerRole::makeItSimpleGoto(robotNum, getballTask.player.pos, getballTask.player.angle, 0));
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2.5, PARAM::Math::PI/1.5), "Rob send 2.1", COLOR_YELLOW);
                }else{
                    setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,
                                                        CVector(0,0),0,
                                                        400*10, 30,
                                                        400*10, 60, //max speed
                                                        getballTask.player.flag));
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2.5, PARAM::Math::PI/1.5), "Rob send 2.2", COLOR_YELLOW);
                }
            }
            else
                { setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,
                                                    CVector(0,0),0,
                                                    400*10, 30,
                                                    400*10, 60, //max speed
                                                    getballTask.player.flag));
                GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2.5, PARAM::Math::PI/1.5), "Rob send 3", COLOR_YELLOW);
                }

        }
        else {
            // if((ballPos - me.Pos()).mod() < 600 && me.Vel().mod() < 1300) {
            //     tigersRotCnt += theirHoldingPlayer.RotVel() > 0 ? 1 : -1;
                
            //     if(fabs(Utils::Normalize(ball2Me.dir() - theirHoldingPlayer.Dir())) >= PARAM::Math::PI / 2 && fabs(tigersRotCnt) > 14) {
            //         double rot_r = 200;
            //         double ball2TouchPosDir = theirHoldingPlayer.Dir();
            //         double ball2MeDir = ball2Me.dir();
            //         double rotDiff = ball2TouchPosDir - ball2MeDir;
            //         if(rotDiff > PARAM::Math::PI) rotDiff -= 2 * PARAM::Math::PI;
            //         if(rotDiff < -PARAM::Math::PI) rotDiff += 2 * PARAM::Math::PI;
            //         double rotdir = (rotDiff > 0) ? 1 : -1;
            //         getballTask.player.pos = theirHoldingPlayer.Pos();
            //         getballTask.player.angle = Utils::Normalize(theirHoldingPlayer.Dir()+M_PI);
            //         getballTask.player.rotate_radius = rot_r;
            //         getballTask.player.style = AroundTurnV2;
            //         getballTask.player.dribble_power = DRIBBLE_POWER;
            //         getballTask.player.max_rot_speed = IS_SIMULATION ? 30 : 30;
            //         getballTask.player.max_speed = IS_SIMULATION ? 4000 : 4000;
            //         // getballTask.player.rotdir = rotdir;
            //         getballTask.player.rotdir = tigersRotCnt > 0 ? -1 : 1;
            //         getballTask.player.flag = PlayerStatus::NOT_AVOID_THEIR_VEHICLE | PlayerStatus::MIN_DSS;
            //         getballTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;

            //         setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(getballTask));

            //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), QString("RobTigers:%1").arg(tigersRotCnt).toLatin1(), COLOR_ORANGE);
            //     }
            //     else { // decrease chance to crash on other bot, but may rob ball reluctantly
            //         setSubTask(PlayerRole::makeItSimpleGoto(robotNum, getballTask.player.pos, getballTask.player.angle, 0));
            //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "SimpleRob", COLOR_YELLOW);
            //     }
            // }
            // else {
            //     setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,
            //                                         CVector(0,0),0,
            //                                         400*10, 30,
            //                                         400*10, 60, //max speed
            //                                         getballTask.player.flag));
            //     GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "SmartRob", COLOR_YELLOW);
            // }
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend", COLOR_PURPLE);
            getballTask.player.angle = Utils::Normalize(me2enemy.dir());
            double shootdir = (CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, 0)- theirHoldingPlayer.Pos()).dir();
            if(fabs(dir) > M_PI_2){
                getballTask.player.pos = theirHoldingPlayer.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER + PARAM::Vehicle::V2::PLAYER_SIZE, shootdir);
                // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 1.5, -PARAM::Math::PI/1.5), "Defend-4", COLOR_PURPLE);
            }
            else if((ballPos - me.Pos()).mod() < 300 && me.Vel().mod() < 1300 && 
                fabs(Utils::Normalize(ball2Me.dir() - theirHoldingPlayer.Dir())) < PARAM::Math::PI / 2)
            { // decrease chance to crash on other bot, but may rob ball reluctantly
                setSubTask(PlayerRole::makeItSimpleGoto(robotNum, getballTask.player.pos, getballTask.player.angle, 0));
                // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2.5, PARAM::Math::PI/1.5), "Defend send1", COLOR_PURPLE);
            }
            else {
                setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,
                                                    CVector(0,0),0,
                                                    400*10, 30,
                                                    400*10, 60, //max speed
                                                    getballTask.player.flag));
                // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2.5, PARAM::Math::PI/1.5), "Defend send2", COLOR_PURPLE);
        }
    }
}

    /******************static get ball**************/
    if (getBallMode == GetBallModes::STATIC) {
        bool goalieKickBall = Utils::InOurPenaltyArea(ball.Pos(), PARAM::Field::BALL_SIZE) && TaskMediator::Instance()->isGoalie(robotNum);
        bool staticFlag = ((ballplacement && !WEAK_DRIBBLE_FETCH) || goalieKickBall || (!ballplacement && !USE_NEW_STATIC));    
        if(staticFlag == true) {
        // if(!ballplacement && !USE_NEW_STATIC) {  // for weak dribble fetchball
            //        GDebugEngine::Instance()->gui_debug_line(me.RawPos(), me.RawPos()+Utils::Polar2Vector(99999, getballTask.player.angle), COLOR_YELLOW);
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Static", COLOR_WHITE);
            getballTask.player.flag |= PlayerStatus::MIN_DSS; ///这种情况把dss开到最小，否则容易因为避障请不到球 by jsh 2019/6/27

            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6500, 0), QString("GOALIE: %1").arg(goalieNumber).toLatin1(), COLOR_WHITE);

            if(!ballplacement && (Utils::InOurPenaltyArea(ball.RawPos(), 0) || (me2Ball.mod() < 50*10 && fabs(Utils::Normalize(me.RawDir() - me2Ball.dir())) > PARAM::Math::PI/8))) {
                CVector ball2target = targetPoint-ball.RawPos();
                double me2BallDirDiff = Utils::Normalize(me2Ball.dir() - ball2target.dir());
                double meDirDiff = Utils::Normalize(me.Dir()-ball2target.dir());
                bool isInDirectGetBallCircle = me.RawPos().dist(ball.RawPos()) < directGetBallDist && me.RawPos().dist(ball.RawPos()) > PARAM::Vehicle::V2::PLAYER_SIZE + 5 * 10;    //是否在直接冲上去拿球距离之内
                bool isGetBallDirReached = fabs(me2BallDirDiff) < directGetBallDirLimit && fabs(meDirDiff) < directGetBallDirLimit;
                canGetBall = isInDirectGetBallCircle && isGetBallDirReached;     //重要布尔量:是否能直接上前拿球
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6500, -400), QString("canGetBall: %1").arg(canGetBall).toLatin1(), COLOR_WHITE);
                bool fraredGetball = fraredOn > 10;
                if ((!canGetBall && me2Ball.mod() < 500 && !fraredGetball) || me2Ball.mod() > 600) needAvoidBall = true; // old < 300, 26.4.23
                else needAvoidBall = false;
                // if(TaskMediator::Instance()->isGoalie(robotNum))needAvoidBall = true;
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6500, -400), QString("canGetBall: %1").arg(canGetBall).toLatin1(), COLOR_WHITE);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6500, -600), QString("needAvoidBall: %1").arg(needAvoidBall).toLatin1(), COLOR_WHITE);

                staticDir = getStaticDir(pVision, staticDir);

                if (needAvoidBall) {
                    getballTask.player.angle = me2Ball.dir();
                    if (fabs(me2BallDirDiff) > PARAM::Math::PI / 3) {
                        double avoidDir = Utils::Normalize(ball2Me.dir() + staticDir * PARAM::Math::PI / 4);
                        getballTask.player.pos = ball.RawPos() + Utils::Polar2Vector(30*10, avoidDir);
                        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5), "clear case11", COLOR_WHITE); 
                    } else {
                        double directDist = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER*2 + PARAM::Field::BALL_SIZE + 1;
                        if (fabs(me2BallDirDiff) < 0.2) { // old, 26.4.27
                        // if (fabs(me2BallDirDiff) < 0.2 && meDirDiff < 0.2) { // 26.4.27
                            getballTask.player.pos = ball.RawPos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, Utils::Normalize(finalDir - PARAM::Math::PI));
                            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5)+CVector(0, -40), "clear case12", COLOR_WHITE); 
                        } else {
                            getballTask.player.pos = ball.RawPos() + Utils::Polar2Vector(directDist, Utils::Normalize(finalDir - PARAM::Math::PI));
                            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5)+CVector(0, -80), "clear case13", COLOR_WHITE); 
                        }
                    }
                    if (!(getballTask.player.flag&PlayerStatus::NOT_AVOID_PENALTY) && Utils::InTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY)){
                        //getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY);
                        getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY, ball.Vel().dir()); //changed by chh 2023/4/23
                        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5)+CVector(0, -120), "clear case14", COLOR_WHITE); 
                    }
                    if (robotNum != goalieNumber && !ballplacement &&Utils::InOurPenaltyArea(getballTask.player.pos,AVOID_PENALTY)) {
                        getballTask.player.pos = Utils::MakeOutOfOurPenaltyArea(ball.RawPos(),AVOID_PENALTY);
                        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5)+CVector(0, -160), "clear case15", COLOR_WHITE); 
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5)+CVector(0, -200), QString("GOALIE: %1 / CURR: %2").arg(goalieNumber).arg(robotNum).toLatin1(), COLOR_WHITE);
                    }
                    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-2000), QString("x %1 y %2").arg(getballTask.player.pos.x()).arg(getballTask.player.pos.y()).toLatin1(), COLOR_GREEN); 
                    
                    setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,
                                                    CVector(0,0),0,
                                                    400*10, 20,
                                                    300*10, 15, //max speed
                                                    getballTask.player.flag));
                } else {
                    // if (fabs(me.Dir()-me2Ball.dir()) > PARAM::Math::PI / 2) {
                    //     double gotoDir = Utils::Normalize(finalDir + staticDir * PARAM::Math::PI * 3.5 / 5);
                    //     getballTask.player.pos = ball.RawPos() + Utils::Polar2Vector(40*10, gotoDir); 
                    //     if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5), "clear case1", COLOR_WHITE);                       
                    // } else if(fabs(me.Dir()-me2Ball.dir()) <  15 * PARAM::Math::PI / 180) {
                    //     getballTask.player.pos = ball.RawPos();  
                    //     if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5), "clear case2", COLOR_WHITE);                        
                    // } else {
                    //     // double directDist = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
                    //     double directDist = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
                    //     getballTask.player.pos = ball.RawPos() + Utils::Polar2Vector(directDist, Utils::Normalize(finalDir - PARAM::Math::PI));  
                    //     if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5), "clear case3", COLOR_WHITE);                  
                    // }
                    getballTask.player.pos = ball.RawPos();  
                    if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH * 2, -PARAM::Math::PI/1.5), "clear case2", COLOR_WHITE);                      

                    if (!(getballTask.player.flag&PlayerStatus::NOT_AVOID_PENALTY) && Utils::InTheirPenaltyArea(getballTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)){
                        getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE);
                    }
                    if (robotNum != goalieNumber &&  !ballplacement &&Utils::InOurPenaltyArea(getballTask.player.pos,AVOID_PENALTY))
                        getballTask.player.pos = Utils::MakeOutOfOurPenaltyArea(ball.RawPos(),AVOID_PENALTY);
                    double gotoDir = Utils::Normalize(finalDir + staticDir * PARAM::Math::PI * 3.5 / 5);
                    // setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos+ Utils::Polar2Vector(20, gotoDir), getballTask.player.angle, getballTask.player.flag));
                    setSubTask(PlayerRole::makeItGoto(
                        robotNum, 
                        getballTask.player.pos, 
                        getballTask.player.angle, 
                        CVector(0,0),0,
                        400*10, 20, // max acc & rot acc
                        1200, 15, //max speed & rot speed
                        getballTask.player.flag
                    ));
                }
            }
            else{
                double angle = me2Ball.dir();
                CVector ball2target = targetPoint - ball.RawPos();
                if (ballplacement || !Utils::InTheirPenaltyArea(targetPoint, PARAM::Vehicle::V2::PLAYER_SIZE)) {
                    getballTask.player.angle = ball2target.dir();//me2target.dir();
                }
                getballTask.player.flag |= PlayerStatus::DRIBBLING;
                if(fraredOn < FraredBuffer){
                    getballTask.player.pos = ball.RawPos()+Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER+80, me2Ball.dir());  // have a 60 buffer here: vision distortion
                    angle = fraredOn < 1 ? me2Ball.dir(): getballTask.player.angle;
                }else{
                    angle = getballTask.player.angle;
                    double bias_dir = Utils::Normalize(me2Ball.dir()+PARAM::Math::PI/3);
                    if(fabs(Utils::Normalize(me.RawDir() - angle)) < PARAM::Math::PI/6) bias_dir = angle;//Utils::Normalize(me2Ball.dir()+PARAM::Math::PI/6);//angle;
                    //                getballTask.player.pos = ball.RawPos() + Utils::Polar2Vector(20, bias_dir);
                    //红外触发达到一定程度时，原地持球
                    getballTask.player.pos = me.Pos();
                }

                if (!ballplacement && Utils::InTheirPenaltyArea(getballTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)){
                    // if (ball.Vel().mod() > 100*10)
                    if (ball.Vel().mod() > 200) //changed by chh 2023/4/23
                        getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE,ball.Vel().dir());
                    else
                        getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE);
                }
                // int goalieNumber = TaskMediator::Instance()->goalie();
                if (!ballplacement && robotNum != goalieNumber && Utils::InOurPenaltyArea(getballTask.player.pos,AVOID_PENALTY))
                    getballTask.player.pos = Utils::MakeOutOfOurPenaltyArea(ball.RawPos(),AVOID_PENALTY);
                setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, angle,
                                                CVector(0,0),0,            // final speed
                                                400*10, STATIC_ROTATE_ACC,    // max acc
                                                400*10, 200,    // max speed
                                                getballTask.player.flag));
            }
        }
        else {
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "New Static", COLOR_ORANGE);

            double ballTowardsDir = (targetPoint - ball.RawPos()).dir();
            double meTowardsDir = (targetPoint - me.RawPos()).dir();
            double angleDiff = fabs(Utils::Normalize(ballTowardsDir - me2Ball.dir()));
            double actualRadius = AROUNDBALLTURN_RADIUS + aroundTurnBuffer;
            CGeoPoint staticTouchPos = ball.Pos() + Utils::Polar2Vector(-actualRadius, ballTowardsDir);
            getballTask.player.angle = (targetPoint - me.RawPos()).dir(); // face to target

            if(IF_DEBUG) {
                GDebugEngine::Instance()->gui_debug_x(staticTouchPos, COLOR_ORANGE);
            }

            // not avoid penalty area if ballplacement
            if(ballplacement) {
                getballTask.player.flag |= PlayerStatus::NOT_AVOID_PENALTY;
            }

            // check if need avoid ball
            double touchPos2BallDir = (ball.Pos() - staticTouchPos).dir();
            double touchPos2MeDir = (me.Pos() - staticTouchPos).dir();
            bool needAvoidBall = fabs(Utils::Normalize(touchPos2BallDir - touchPos2MeDir)) < PARAM::Math::PI / 1.7;
            CGeoPoint detourPos_1 = ball.Pos() + Utils::Polar2Vector(actualRadius*1.5, touchPos2BallDir + PARAM::Math::PI / 2.0);
            CGeoPoint detourPos_2 = ball.Pos() + Utils::Polar2Vector(actualRadius*1.5, touchPos2BallDir - PARAM::Math::PI / 2.0);
            CGeoPoint avoidPos = (detourPos_1.dist(me.Pos()) < detourPos_2.dist(me.Pos())) ? detourPos_1 : detourPos_2;
            CGeoPoint getBallPos = needAvoidBall ? avoidPos : staticTouchPos;

            // have ball
            bool HOLD_BALL_ROTATE = false;
            if(fraredOn > 10 && HOLD_BALL_ROTATE) {
                if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Static Rotate", COLOR_ORANGE);
                TaskT newTask(getballTask);
                double radius = PARAM::Vehicle::V2::PLAYER_SIZE + PARAM::Field::BALL_SIZE;
                double vecDir = me.Dir();
                if(ball.Vel().mod() > 400){
                    vecDir = ball.Vel().dir();
                }
                CVector meVec = Utils::Polar2Vector(1, vecDir);
                double angleDiff = (targetPoint - me.RawPos()).theta(meVec);
                int rotdir = angleDiff > 0 ? 1 : -1;
                CGeoPoint rot_center = ball.Pos();
                newTask.player.rotdir = 0;
                newTask.player.rotate_radius = radius;
                newTask.player.style = Cristiano_Ronaldo_dos_Santos_Aveiro_Turn;
                newTask.player.pos = rot_center;
                newTask.player.angle = (targetPoint - me.RawPos()).dir();
                newTask.player.dribble_power = DRIBBLE_POWER;
                newTask.player.max_speed = RONALDO_TURN_MAX_SPEED;
                newTask.player.max_rot_speed = RONALDO_TURN_MAX_ROT_SPEED;
                GDebugEngine::Instance()->gui_debug_line(targetPoint, me.RawPos(), 4);
                newTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
                setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(newTask));
            }
            else {
                // go to ball 
                if((ball.Valid() && me2Ball.mod() > 500) ||      // far from ball
                    pVision->getCycle() - _lastCycle > 50 ||    
                    fabs(Utils::Normalize(me2Ball.dir() - me.Dir()) > PARAM::Math::PI / 2) ||   // close to ball but not face to ball
                    (Utils::InTheirPenaltyArea(getBallPos, PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER) && !ballplacement) ||   // in their penalty area
                    Utils::InOurPenaltyArea(getBallPos, PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER) && TaskMediator::Instance()->goalie() != robotNum && !ballplacement  // in our penalty area
                    ) {
                    if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Static Get", COLOR_ORANGE);
                    staticMode = STATIC_GET;

                    double getBallDir = me2Ball.mod() > 2000 ? (getBallPos - me.RawPos()).dir() : me2Ball.dir();

                    getballTask.player.pos = getBallPos;
                    // getballTask.player.flag |= PlayerStatus::DODGE_BALL;    // dodge ball
                

                    setSubTask(PlayerRole::makeItGoto(robotNum, getBallPos, getBallDir, getballTask.player.flag));
                }
                else {
                    // already close to ball, touch ball
                    double accuracy = HOLD_BALL_ROTATE ? PARAM::Math::PI/8 : STATIC_TOUCH_ACCURACY / 180.0 * M_PI;
                    if(((angleDiff < accuracy && needkick) || needforcekick)) {
                        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Static Touch", COLOR_ORANGE);
                        double ball_run_dist = ball.Vel().mod() * 0.4+20;
                        double ball_run_dir = ball.Vel().mod() > 20 ? ball.Vel().dir() : me2Ball.dir();
                        CGeoPoint ball_run_pos = ball.RawPos() + Utils::Polar2Vector(ball_run_dist, ball_run_dir);
                        CGeoPoint touchPos = ball.RawPos() + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER+ball_run_dist, ball_run_dir);
                        
                        double touchAngleDiff = Utils::Normalize(ball_run_dir - me2Ball.dir());

                        double touchAngle = me2Ball.dir();

                        getballTask.player.dribble_power = DRIBBLE_POWER;
                        setSubTask(PlayerRole::makeItGoto(robotNum, touchPos, touchAngle,
                                                            Utils::Polar2Vector(ball.Vel().mod(), ball_run_dir),0, // speed at target
                                                            300*10, 30, //max acc
                                                            300*10, 30, //max speed
                                                            getballTask.player.flag));

                        if(IF_DEBUG) {
                            GDebugEngine::Instance()->gui_debug_x(ball_run_pos, COLOR_GREEN);
                            GDebugEngine::Instance()->gui_debug_x(touchPos, COLOR_CYAN);
                        }
                        // double touchAngleDiff = Utils::Normalize(me2Ball.dir() - me.Dir());
                        // if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Static Rotate", COLOR_ORANGE);
                        // TaskT newTask(getballTask);
                        // double radius = PARAM::Vehicle::V2::PLAYER_SIZE + PARAM::Field::BALL_SIZE;
                        // double vecDir = me.Dir();
                        // if(ball.Vel().mod() > 400){
                        //     vecDir = ball.Vel().dir();
                        // }
                        // CVector meVec = Utils::Polar2Vector(1, vecDir);
                        // double angleDiff = (targetPoint - me.RawPos()).theta(meVec);
                        // int rotdir = angleDiff > 0 ? 1 : -1;
                        // CGeoPoint rot_center = ball.Pos();
                        // newTask.player.rotdir = 0;
                        // newTask.player.rotate_radius = radius;
                        // newTask.player.style = 2;
                        // newTask.player.pos = rot_center;
                        // newTask.player.vel = Utils::Polar2Vector(500, me.Dir()) * (M_PI / 4 - std::min(angleDiff, M_PI/4)) / (M_PI / 4);
                        // newTask.player.angle = me2Ball.dir();
                        // newTask.player.dribble_power = DRIBBLE_POWER;
                        // newTask.player.max_speed = 760;         // 700
                        // newTask.player.max_rot_speed = 10;      // 15
                        // newTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
                        // setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(newTask));

                        // if(IF_DEBUG) {
                        //     GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.8*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), QString("vel: %1").arg(newTask.player.vel.mod()).toLatin1(), COLOR_ORANGE);
                        // }
                    }
                    // close to ball but wrong direction
                    else {
                        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Static Turn", COLOR_ORANGE);
                        double ball2TouchPosDir = (staticTouchPos - ball.Pos()).dir();
                        double ball2MeDir = ball2Me.dir();
                        double rotDiff = ball2TouchPosDir - ball2MeDir;
                        needdribble = false;
                        if(rotDiff > PARAM::Math::PI) rotDiff -= 2 * PARAM::Math::PI;
                        if(rotDiff < -PARAM::Math::PI) rotDiff += 2 * PARAM::Math::PI;
                        double rotdir = (rotDiff > 0) ? 1 : -1;
                        if(lastGetBallMode != GetBallModes::STATIC) staticTurnDir = 0;
                        if(staticTurnDir == 0) staticTurnDir = rotdir;

                        if(angleDiff < PARAM::Math::PI/8) {
                            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "            Fix", COLOR_ORANGE);
                            double ball_run_dir = ball.Vel().mod() > 20 ? ball.Vel().dir() : me2Ball.dir();
                            setSubTask(PlayerRole::makeItGoto(robotNum, staticTouchPos, ballTowardsDir,
                                                            Utils::Polar2Vector(ball.Vel().mod(), ball_run_dir),0, // speed at target
                                                            300*10, 30, //max acc
                                                            300*10, 30, //max speed
                                                            getballTask.player.flag));
                        }
                        else {
                            staticMode = STATIC_TURN;
                            getballTask.player.pos = ball.Pos();
                            getballTask.player.rotate_radius = actualRadius;
                            getballTask.player.style = AroundTurnV2;
                            getballTask.player.dribble_power = DRIBBLE_POWER;
                            getballTask.player.max_rot_speed = IS_SIMULATION ? 20 : 30;
                            getballTask.player.max_speed = IS_SIMULATION ? 3500 : 4000;
                            getballTask.player.rotdir = fabs(rotDiff) > PARAM::Math::PI / 2 ? staticTurnDir : rotdir;
                            getballTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;

                            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(getballTask));
                        }

                        if(IF_DEBUG) {
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2.2*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), QString("rotdir: %1").arg(rotdir).toLatin1(), COLOR_ORANGE);
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), QString("radius: %1").arg(aroundTurnBuffer).toLatin1(), COLOR_ORANGE);
                        GDebugEngine::Instance()->gui_debug_line(me.Pos()+ Utils::Polar2Vector(3*DEBUG_TEXT_HIGH, PARAM::Math::PI/2), me.Pos()+ Utils::Polar2Vector(3*DEBUG_TEXT_HIGH, PARAM::Math::PI/2) + Utils::Polar2Vector(100, ball2Me.dir()), COLOR_ORANGE);
                        GDebugEngine::Instance()->gui_debug_line(me.Pos()+ Utils::Polar2Vector(3*DEBUG_TEXT_HIGH, PARAM::Math::PI/2), me.Pos()+ Utils::Polar2Vector(3*DEBUG_TEXT_HIGH, PARAM::Math::PI/2) + Utils::Polar2Vector(100, ball2TouchPosDir), COLOR_ORANGE);
                        }
                    }
                    // if(((isTowards && inPosition && ball.Vel().mod() < 200) || (lastStaticMode == STATIC_TOUCH)) && (needkick || needforcekick)) {
                    // if(((isTowards && inPosition) || (lastStaticMode == STATIC_TOUCH && isTowards)) /* && ball.Vel().mod() < 100 */ && (needkick || needforcekick || ballplacement)) {
                    //     if(IF_DEBUG) {
                    //         if (angleDiff >= STATIC_TOUCH_ACCURACY / 180.0 * PARAM::Math::PI)
                    //             GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/2), "Static Touch Fix", COLOR_ORANGE);    
                    //         else GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/2), "Static Touch", COLOR_ORANGE);
                    //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.8*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), QString("ball vel: %1").arg(ball.Vel().mod()).toLatin1(), COLOR_ORANGE);
                    //     }
                    //     staticMode = STATIC_TOUCH;
                    //     getballTask.player.pos = angleDiff < STATIC_TOUCH_ACCURACY / 180.0 * PARAM::Math::PI ? ball.Pos() + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER+60, me2Ball.dir()) : staticTouchPos;   // leave some time to fix angle
                    //     getballTask.player.angle = me2Ball.dir();

                    //     // if(ball.Vel().mod() < 150) {
                    //     //     setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,
                    //     //                                         ball.Vel(),0,
                    //     //                                         2500, 20,
                    //     //                                         2500, 15, //max speed
                    //     //                                         getballTask.player.flag));
                    //     // }
                    //     // else {
                    //     //     setSubTask(PlayerRole::makeItChaseKickV3(robotNum, kick_flag, targetPoint, waitPoint, power, precision));
                    //     // }
                    //     setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,
                    //                                             ball.Vel(),0,
                    //                                             2500, 30,
                    //                                             2500, 30, //max speed
                    //                                             getballTask.player.flag));
                    // }
                    // else {
                        
                    //     if(IF_DEBUG) {
                    //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/2), "Static Turn", COLOR_ORANGE);
                    //     }

                    //     if(angleDiff < STATIC_TOUCH_ACCURACY / 180.0 * PARAM::Math::PI * 4.2) {
                    //         getballTask.player.pos = staticTouchPos;
                    //         getballTask.player.angle = ballTowardsDir;
                    //         getballTask.player.flag |= PlayerStatus::DODGE_BALL;
                    //         setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle,
                    //                                             CVector(0,0),0,
                    //                                             400*10, 20,
                    //                                             300*10, 20, //max speed
                    //                                             getballTask.player.flag));
                    //     }
                    //     else {
                    //         double ball2TouchPosDir = (staticTouchPos - ball.Pos()).dir();
                    //         double ball2MeDir = ball2Me.dir();
                    //         double rotDiff = ball2TouchPosDir - ball2MeDir;
                    //         if(rotDiff > PARAM::Math::PI) rotDiff -= 2 * PARAM::Math::PI;
                    //         if(rotDiff < -PARAM::Math::PI) rotDiff += 2 * PARAM::Math::PI;
                    //         double rotdir = (rotDiff > 0) ? 1 : -1;

                    //         staticMode = STATIC_TURN;
                    //         getballTask.player.pos = ball.Pos();
                    //         getballTask.player.rotate_radius = actualRadius;
                    //         getballTask.player.style = 4; // around turn
                    //         getballTask.player.dribble_power = DRIBBLE_POWER;
                    //         getballTask.player.angle = ballTowardsDir; //circle_out_angle
                    //         getballTask.player.max_rot_speed = 20; //wmax
                    //         getballTask.player.max_speed = 2000; //vmax
                    //         getballTask.player.rotdir = rotdir;
                    //         getballTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;

                    //         setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(getballTask));

                    //         if(IF_DEBUG) {
                    //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2.2*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), QString("rotdir: %1").arg(rotdir).toLatin1(), COLOR_ORANGE);
                    //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), QString("radius: %1").arg(getballTask.player.rotate_radius).toLatin1(), COLOR_ORANGE);
                    //         GDebugEngine::Instance()->gui_debug_line(me.Pos()+ Utils::Polar2Vector(3*DEBUG_TEXT_HIGH, PARAM::Math::PI/2), me.Pos()+ Utils::Polar2Vector(3*DEBUG_TEXT_HIGH, PARAM::Math::PI/2) + Utils::Polar2Vector(100, ball2Me.dir()), COLOR_ORANGE);
                    //         GDebugEngine::Instance()->gui_debug_line(me.Pos()+ Utils::Polar2Vector(3*DEBUG_TEXT_HIGH, PARAM::Math::PI/2), me.Pos()+ Utils::Polar2Vector(3*DEBUG_TEXT_HIGH, PARAM::Math::PI/2) + Utils::Polar2Vector(100, ball2TouchPosDir), COLOR_ORANGE);
                    //     }
                    //     }
                    // }
                }

                lastStaticMode = staticMode;
            }
        }
    }
    /******************chip get ball**************/
    if(getBallMode == GetBallModes::CHIP && USE_CHIPSOLVER){
        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Chip", COLOR_ORANGE);
        CVector me2ball = ball.Pos() - me.RawPos();
        if(ZSkillUtils::instance()->canGetChipResult()){
            CVector second2first = ball.BestChipPredictPos() - ball.SecondChipPos();
            getballTask.player.angle = second2first.dir();
            getballTask.player.pos = ZSkillUtils::instance()->getChipInterPoint(robotNum);
        }
        else {
            getballTask.player.angle = me2ball.dir();
            getballTask.player.pos = ZSkillUtils::instance()->getChipInterPoint(robotNum);
        }
        CGeoPoint tempInterPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);

        if(CHIP_GETBALL_DEBUG){
            GDebugEngine::Instance()->gui_debug_arc( tempInterPoint,150,0,360,COLOR_CYAN);
            GDebugEngine::Instance()->gui_debug_arc( tempInterPoint,100,0,360,COLOR_CYAN);
            GDebugEngine::Instance()->gui_debug_msg( tempInterPoint, "inter pos!");
            GDebugEngine::Instance()->gui_debug_arc( getballTask.player.pos,150,0,360,COLOR_ORANGE);
            GDebugEngine::Instance()->gui_debug_arc( getballTask.player.pos,100,0,360,COLOR_ORANGE);
        }
        if (Utils::InTheirPenaltyArea(getballTask.player.pos, AVOID_PENALTY)){
            double tmpdir;
            if(ZSkillUtils::instance()->canGetChipResult()){
                CVector rollvel(ball.chipKickVel().x()*secpos_coef,ball.chipKickVel().y()*secpos_coef);
                tmpdir = rollvel.dir();
            }
            else
                tmpdir = me2ball.dir();
            getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos,AVOID_PENALTY,tmpdir);
        }
        if (Utils::InOurPenaltyArea(getballTask.player.pos, AVOID_PENALTY)){
            getballTask.player.pos = Utils::MakeOutOfOurPenaltyArea(getballTask.player.pos,AVOID_PENALTY);
        }
        getballTask.player.flag |= PlayerStatus::RUSH;
        if(IF_DEBUG) {
            GDebugEngine::Instance()->gui_debug_line(getballTask.player.pos,me.RawPos(),COLOR_ORANGE);
        }
        setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle, getballTask.player.flag));
    }

    /******************nonzero get ball**************/
    if(getBallMode == GetBallModes::DANGER && tackle){
        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Nonzero Inter", COLOR_YELLOW);
        getballTask.player.kickpower = resetflag;
        setSubTask(PlayerRole::makeItNonzeroInter(robotNum, getballTask.player.pos, getballTask.player.kickpower, getballTask.player.flag));  
        resetflag++;
    } 
    if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(1000, 1000), QString("mod: %1").arg((interPoint-ballLineProjection).mod()).toLatin1());

    if(getBallMode == GetBallModes::RETREAT){
        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Retreat Inter", COLOR_BLUE);

        double retreatLeadDist = std::min(1800.0, std::max(500.0, ball.Vel().mod() * 0.5));
        double toTargetAngle = Utils::Normalize((targetPoint - me.RawPos()).dir());
        double ball2targetAngle = Utils::Normalize((targetPoint - ball.RawPos()).dir());
        double targetAngle = ball.Vel().mod() >= 800 ? Utils::Normalize(ball.Vel().mod() + PARAM::Math::PI) : toTargetAngle;
        double retreatDir = ball.Vel().mod() >= 800 ? ball.Vel().dir() : (ball2targetAngle + PARAM::Math::PI);
        CGeoPoint retreatInterPoint = ball.RawPos() + Utils::Polar2Vector(retreatLeadDist, retreatDir);

        getballTask.player.angle = ball.Vel().mod() >= 800 ? Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI) : toTargetAngle;
        // getballTask.player.pos = retreatInterPoint + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, getballTask.player.angle);
        CVector lateralDir = ball.Vel().mod() >= 800 ? me.RawPos() - ballLine.projection(me.RawPos()) : me.RawPos() - CGeoLine(ball.RawPos(), (targetPoint - ball.RawPos()).dir()).projection(me.RawPos());

        if (lateralDir.mod() < 1e-6) {
            lateralDir = Utils::Polar2Vector(1.0, ball.Vel().dir() + PARAM::Math::PI / 2);
        }

        const double lateralDist = 2.0 * PARAM::Vehicle::V2::PLAYER_SIZE;
        getballTask.player.pos = retreatInterPoint + lateralDir.unit() * lateralDist;
        getballTask.player.pos = Utils::MakeInField(getballTask.player.pos, PARAM::Vehicle::V2::PLAYER_SIZE);

        if (Utils::InTheirPenaltyArea(getballTask.player.pos, AVOID_PENALTY)){
            getballTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(getballTask.player.pos, AVOID_PENALTY, ball.Vel().dir());
        }
        if (robotNum != goalieNumber && Utils::InOurPenaltyArea(getballTask.player.pos, 2*PARAM::Vehicle::V2::PLAYER_SIZE)){
            getballTask.player.pos = Utils::MakeOutOfOurPenaltyArea(getballTask.player.pos, 2*PARAM::Vehicle::V2::PLAYER_SIZE, ball.Vel().dir());
        }

        getballTask.player.flag |= PlayerStatus::MIN_DSS;
        if(IF_DEBUG) {
            GDebugEngine::Instance()->gui_debug_arc(retreatInterPoint, 100, 0, 360, COLOR_BLUE);
            GDebugEngine::Instance()->gui_debug_line(ball.RawPos(), retreatInterPoint, COLOR_BLUE);
        }
        setSubTask(PlayerRole::makeItGoto(robotNum, getballTask.player.pos, getballTask.player.angle, getballTask.player.flag));
    }


    //是否吸球
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 500), QString("%1 %2 %3").arg(needdribble).arg(me2Ball.mod()).arg(frared).toLatin1(), COLOR_YELLOW);
    if (needdribble && (me2Ball.mod() < 100*10 || frared)) { //球在我前方则吸球
        if((getBallMode == GetBallModes::RUSH && weakDribble) || getBallMode == GetBallModes::INTER) 
            DribbleStatus::Instance()->setDribbleCommand(robotNum, 1);
        else DribbleStatus::Instance()->setDribbleCommand(robotNum, 3);  //3 before japan
    }
    //    GDebugEngine::Instance()->gui_debug_line(me.RawPos(), me.RawPos()+Utils::Polar2Vector(99999, getballTask.player.angle), COLOR_BLACK);
    //是否射门
    //    GDebugEngine::Instance()->gui_debug_line(me.RawPos(), me.RawPos()+Utils::Polar2Vector(1000, getballTask.player.angle), COLOR_PURPLE);
    //    GDebugEngine::Instance()->gui_debug_line(me.RawPos(), me.RawPos()+Utils::Polar2Vector(1000, me.RawDir()), COLOR_GREEN);
    //    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.5*DEBUG_TEXT_HIGH, -PARAM::Math::PI/2), QString("KP: %1").arg(power).toLatin1(), COLOR_ORANGE);
    //    if(power > 500*10) power = power - 0.8 * std::max(0.0, me.RawVel().mod()*cos(fabs(Utils::Normalize(me.RawDir() - me.RawVel().dir()))));
    //    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_HIGH, -PARAM::Math::PI/2), QString("new KP: %1").arg(power).toLatin1(), COLOR_ORANGE);
    //    GDebugEngine::Instance()->gui_debug_line(me.RawPos(), me.RawPos()+Utils::Polar2Vector(99999, getballTask.player.angle), COLOR_RED);
    if(needforcekick) KickStatus::Instance()->setKick(robotNum, power);
    //    qDebug()<<"fuck"<<power<<needkick<<fabs((me.ImuDir() - getballTask.player.angle))<<fabs(Utils::Normalize(me.ImuDir() - getballTask.player.angle))<<precision<<"frared: "<<fraredOn;
    bool isParamTest = FlatParamTest || ChipParamTest;
    //    if (needkick && isParamTest && getBallMode != INTER && getBallMode != WAIT_TOUCH && getBallMode != INTER_TOUCH && fabs(Utils::Normalize(me.Dir() - getballTask.player.angle)) < PASS_ACCURACY*PARAM::Math::PI/180.0) {
    //        KickStatus::Instance()->setKick(robotNum, power);
    //    }
    //    else {

    if (needkick && getBallMode != GetBallModes::INTER && getBallMode != GetBallModes::WAIT_TOUCH && getBallMode != INTER_TOUCH && getBallMode != ROBBERY) {
        GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(-200, -900), QString("precision: %1").arg(precision).toLatin1(), COLOR_YELLOW);
        // if(!isParamTest) power = KickRegulation::instance()->regulateCheck(
        //     robotNum, 
        //     power, 
        //     getballTask.player.angle, 
        //     chip, 
        //     precision*PARAM::Math::PI/180.0, 
        //     false, 
        //     true
        // );
        static int nowkick = 0;
        static double nowpower = 0;


        bool emergencyKick = false; // 有人来抢，紧急出球 mly 6.11
        double sectorHalfAng = 45.0 * PARAM::Math::PI / 180.0;
        double sectorDist = 800.0;
        for (int i = 0; i < PARAM::Vehicle::V2::PLAYER_SIZE; ++i) {
            const PlayerVisionT &enemy = pVision->theirPlayer(i);
            if (!enemy.Valid()) continue;
            double enemyPredictDist = enemy.Vel().mod() * PARAM::Vision::FRAME_RATE * 5;
            CGeoPoint enemyFuturePos = enemy.Pos() + Utils::Polar2Vector(enemyPredictDist, enemy.Vel().dir());
            CVector rel = enemyFuturePos - me.RawPos();
            if (rel.mod() > sectorDist) continue;
            double angDiff = fabs(Utils::Normalize(rel.dir() - me.Dir()));
            if (angDiff <= sectorHalfAng) { emergencyKick = true; break; }
            if (rel.mod() < PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER + PARAM::Field::BALL_SIZE + 50) { emergencyKick = true; break; }
        }
        if(!isParamTest)
        { 
            if(!emergencyKick) power = KickRegulation::instance()->regulateCheck(robotNum, power, getballTask.player.angle, chip, precision*PARAM::Math::PI/180.0, false, true);
            else{
                power = KickRegulation::instance()->regulateCheck(robotNum, power, getballTask.player.angle, chip, 30 / 180 * PARAM::Math::PI, true, true);
            //     if(me.Dir() < PARAM::Math::PI / 3 && me.Dir() > -PARAM::Math::PI / 3) {}
            //     else power*=0;
            }
            // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(-200, -1000), QString("regulate power: %1").arg(power).toLatin1(), COLOR_YELLOW);
        }
        // if(!isParamTest)
        // { power = KickRegulation::instance()->regulateCheck(robotNum, power, getballTask.player.angle, chip, precision*PARAM::Math::PI/180.0, false, true);

        //     // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(-200, -1000), QString("regulate power: %1").arg(power).toLatin1(), COLOR_YELLOW);
        // }
        
        // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(-200, -1200), QString("get power: %1").arg(power).toLatin1(), COLOR_YELLOW);
        // if(power > 0.1 || nowkick>0)
        // {
        //     if(nowkick == 0)nowpower = power;
        //     power = nowpower;
        //     if(nowkick < 3)nowkick++;
        //     else{
        //     if(!chip) {
        //         KickStatus::Instance()->setKick(robotNum, power);
        //     }
        //     else if(fraredOn >= 10 || (staticFlag == false && getBallMode == GetBallModes::STATIC)) {
        //         KickStatus::Instance()->setChipKick(robotNum, power);
        //     }
        //     nowkick = 0;
        //     }
        // }
        if(power > 0.1)
        {
            if(!chip) {
                KickStatus::Instance()->setKick(robotNum, power);
            }
            else if(fraredOn >= 10 || (staticFlag == false && getBallMode == GetBallModes::STATIC)) {
                KickStatus::Instance()->setChipKick(robotNum, power);
            }
        }

    }
    else if (needkick && (getBallMode == GetBallModes::WAIT_TOUCH || getBallMode == GetBallModes::INTER_TOUCH /*|| lastGetBallMode == INTER_TOUCH*/) && fabs(Utils::Normalize(me.Dir() - getballTask.player.angle)) < TOUCH_ACCURACY*PARAM::Math::PI/180.0) {
        if(power > 0.1){
            if(!chip) KickStatus::Instance()->setKick(robotNum, power);                                              
            // else if(fraredOn >= 10) KickStatus::Instance()->setChipKick(robotNum, power);     
            else KickStatus::Instance()->setChipKick(robotNum, power);                            

        }
    }

    // kick condition
    if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos() + Utils::Polar2Vector(DEBUG_TEXT_HIGH*1.3, -PARAM::Math::PI/1.5),QString("kc:%1 %2 %3 %4 %5 %6").arg(needkick).arg(needforcekick).arg(power).arg(orig_power).arg(fabs(Utils::Normalize(me.Dir() - getballTask.player.angle)) < TOUCH_ACCURACY*PARAM::Math::PI/180.0).arg(chip).toLatin1(),COLOR_YELLOW);

    //    }
    if(lastGetBallMode != getBallMode){
        resetflag = 0;
    }

    _lastCycle = pVision->getCycle();
    lastGetBallMode = getBallMode;
    lastBallPos = ball.Pos();
    CStatedTask::plan(pVision);
}

CPlayerCommand* CGetBallV4::execute(const CVisionModule* pVision) {
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}

int CGetBallV4::getStaticDir(const CVisionModule* pVision, int staticDir) {
    const MobileVisionT& ball = pVision->ball();
    const int robotNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    double ball2MeDir = (me.RawPos() - ball.RawPos()).dir();
    const CVector me2Target = targetPoint - me.RawPos();
    double finalDir = me2Target.dir();
    double tmp2FinalDirDiff = Utils::Normalize(ball2MeDir - finalDir);
    if (!staticDir) staticDir = tmp2FinalDirDiff > 0 ? 1 : -1;
    else {
        if (staticDir == 1) {
            if (tmp2FinalDirDiff < -0.5) staticDir = -1;
        } else if (tmp2FinalDirDiff > 0.5) staticDir = 1;
    }
    return staticDir;
}

bool CGetBallV4::judgeShootMode(const CVisionModule * pVision) {
    const MobileVisionT& ball = pVision->ball();
    const int robotNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    const CVector me2Target = targetPoint - me.RawPos();
    double finalDir = me2Target.dir();
    double ballVel2FinalDiff = Utils::Normalize(ball.Vel().dir() - finalDir);

    bool shootMode = fabs(ballVel2FinalDiff) < 0.5;
    return shootMode;
}

//void CGetBallV4::meanFilter(int robotNum, double &interTime, CGeoPoint &interPoint){
//    for(int i=0; i < FILTER_NUM - 1; i++){
//        interTimes[i] = interTimes[i+1];
//        interPointXs[i] = interPointXs[i+1];
//        interPointYs[i] = interPointYs[i+1];
//    }

//    interTimes[FILTER_NUM-1] =interTime;
//    interPointXs[FILTER_NUM-1] = interPoint.x();
//    interPointYs[FILTER_NUM-1] = interPoint.y();

//    if(!inters.empty() && inters.size() >= FILTER_NUM) {
//        inters.pop_front();
//    }
//    interInfo inter;
//    inter.interTimes = interTime;
//    inter.interPointXs = interPoint.x();
//    inter.interPointYs = interPoint.y();
//    inters.push_back(inter);
//    inters.sort();
//    if(inters.size() > 5) {
//        inters.pop_back();
//        inters.pop_back();
//        inters.pop_front();
//        inters.pop_front();
//    } else if(inters.size() > 3) {
//        inters.pop_back();
//        inters.pop_front();
//    }

//    interTime = 0.0;
//    double x = 0.0, y = 0.0;
//    for(auto itor : inters) {
//        interTime += itor.interTimes;
//        x += itor.interPointXs;
//        y += itor.interPointYs;
//    }
//    interTime /= inters.size();
//    interPoint.setX(x / inters.size());
//    interPoint.setY(y / inters.size());
//}

//bool CGetBallV4::hysteresisPredict(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime, double buffer) {
//    const MobileVisionT ball = pVision->ball();//获得球
//    const PlayerVisionT me = pVision->ourPlayer(robotNum);//获得车
//    if (!me.Valid()) {//车不存在
//        interTime = 99999;
//        interceptPoint = CGeoPoint(9999, 9999);
////        lastInterState[robotNum] = false;// not change state
//        return false;
//    }
//    if(ball.Vel().mod() < 40*10) {
//        interceptPoint = ball.Pos();//截球点
//        interTime = predictedTime(me, interceptPoint);//截球时间
//        //lastInterState[robotNum] = true;
//        return true;
//    }
//    double ballAcc = FRICTION / 2;//球减速度
//    double ballArriveTime = 0;
//    double meArriveTime = 9999;
//    double testBallLength = 0;//球移动距离
//    CGeoPoint testPoint = ball.Pos();
//    double testVel = ball.Vel().mod();
//    double max_time = ball.Vel().mod() / ballAcc;
//    CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
//    CGeoPoint ballLineProjection = ballLine.projection(me.Pos());
//    CVector projection2me = me.Pos() - ballLineProjection;
////    double width = projection2me.mod() < PARAM::Vehicle::V2::PLAYER_SIZE ? projection2me.mod() : PARAM::Vehicle::V2::PLAYER_SIZE;
//    for (ballArriveTime = 0; ballArriveTime < max_time; ballArriveTime += 1.0 / (PARAM::Vision::FRAME_RATE * 2) ) {
//        testVel = ball.Vel().mod() - ballAcc * ballArriveTime; //v_0-at
//        testBallLength = (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法计算球移动距离
//        testPoint = ball.Pos() + Utils::Polar2Vector(testBallLength, ball.Vel().dir());
//        CVector me2testPoint = testPoint - me.RawPos();
//        meArriveTime = predictedTime(me, testPoint);//我到截球点的时间
//        if(meArriveTime < 0.3) meArriveTime = 0;
//        if(me.Vel().mod() < 100*10 && projection2me.mod() < 15*10 && me2testPoint.mod() < 15*10) meArriveTime = 0;
////        if(isBall2Me && projection2me.mod() < 10) meArriveTime = 0;
//        if (!Utils::IsInField(testPoint)){// ball out of field
//            //lastInterState[robotNum] = false;
//            break;
//        }
//        if (meArriveTime + buffer + responseTime< ballArriveTime){
//            //lastInterState[robotNum] = true;
//            break;
//        }
//        if (meArriveTime + buffer + responseTime> ballArriveTime && meArriveTime + responseTime< ballArriveTime){
//            if(lastInterState == true){
//                //lastInterState[robotNum] = true;
//                break;
//            }
//        }
//    }
//    interceptPoint = testPoint;//截球点
//    interTime = predictedTime(me, interceptPoint);//截球时间
//    return true;
//}
