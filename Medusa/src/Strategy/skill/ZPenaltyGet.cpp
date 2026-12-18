#include "ZPenaltyGet.h"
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
CVector last_ball_vel;

}

CZPenaltyGet::CZPenaltyGet() {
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
    //    inters.clear();
}
void CZPenaltyGet::reset(const TaskT& task){
    CPlayerTask::reset(task);
    setState(BEGINNING);
    needAvoidBall = false;
    canGetBall = false;

    lastInterState = false;
    //        hysteresisPredict(pVision, robotNum, interPoint, interTime, 0.1);
    interPoint = ZSkillUtils::instance()->getOurInterPoint(task.executor);
    interTime = ZSkillUtils::instance()->getOurInterTime(task.executor);
    chipInterPoint = CGeoPoint(99999,99999);
}
void CZPenaltyGet::plan(const CVisionModule* pVision) {
    const int robotNum = task().executor;
    TaskMediator::Instance()->setRoleInLua(robotNum, "ZPenaltyGet");
    // new call
    if (pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1) {
        setState(BEGINNING);
        needAvoidBall = false;
        canGetBall = false;

        lastInterState = false;
        //        hysteresisPredict(pVision, robotNum, interPoint, interTime, 0.1);
        interPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);
        interTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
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
    
    // qDebug()<<"czkdebug::ZPenaltyGet flag: "<<kick_flag;
    /*****************拿球Task初始化***************/
    TaskT getballTask(task());
    if(ballplacement){
        getballTask.player.flag |= PlayerStatus::NOT_AVOID_PENALTY;
    }

    bool shootGoal = Utils::InTheirPenaltyArea(targetPoint, 0);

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



    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    fraredOn = RobotSensor::Instance()->fraredOn(robotNum);
    fraredOff = RobotSensor::Instance()->fraredOff(robotNum);
    /********* 判断方式 **********/
    // judgeMode(pVision);
    getBallMode = ZSkillUtils::instance()->judgeOurGetBallMode(pVision, robotNum, targetPoint, lastGetBallMode, chip, needkick, isTouch, rushMode, safeMode);

    /*****************决策执行********************/

    /***************** rush *****************/
    if(true) {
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
                        
            if(fraredOn < 15){  // 10
            // if(true){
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
                        GDebugEngine::Instance()->gui_debug_msg(meproPoint,"mepro", COLOR_CYAN);
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos(),"me", COLOR_CYAN);
                        GDebugEngine::Instance()->gui_debug_msg(ball.Pos(),"ball", COLOR_CYAN);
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
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2300),QString("uselastangle: %1 angleInit:%2 firstNear:%3 lastAng:%4 errorAngle:%5").arg(use_last_angle).arg(angleInit).arg(firstNear).arg(last_target_angle).arg(errorAngle/PARAM::Math::PI*180).toLatin1());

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
                        if((me.Pos().dist(ball.Pos()) < 200) || (me.Pos().dist(ball.Pos()) < 300 && fabs(errorAngle) > (20.0/180.0*PARAM::Math::PI))) {
                            run_dist = 20.0;
                        }
                        if(fraredOn>5)run_dist = 20;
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

                        double vclose = fmin(ball.Vel().mod()+me.Pos().dist(ball.Pos())*2.0, ((fraredOn>5) || (me.Pos().dist(ball.Pos()) < 300 && fabs(errorAngle) > (20.0/180.0*PARAM::Math::PI))) ? 1000 : 2000.0);
                        if( (fabs(errorAngle)<10.0/180.0*PARAM::Math::PI && (me.Pos().dist(ball.Pos())>300 || me.Pos().dist(ball.Pos())>100&&ball.Vel().mod()>1000)) )vclose = fmin(ball.Vel().mod()+500, RUSH_SPEED);
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-3300),QString("vclose: %1").arg(vclose).toLatin1(),COLOR_GREEN);
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-3500),QString("run_dist: %1").arg(run_dist).toLatin1(),COLOR_GREEN);
                        newTask.player.pos = ball.RawPos() + Utils::Polar2Vector(run_dist, target_angle);
                        newTask.player.angle = Utils::Normalize(target_angle);
                        newTask.player.style = OnlyTrackLine;
                        newTask.player.vel = CVector(vclose, 0).rotate(me.Dir());
                        newTask.player.max_speed = RUSH_MAX_SPEED;
                        newTask.player.dribble_power = DRIBBLE_POWER;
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
                        if(!Utils::IsInFieldV2(ball.Pos(),PARAM::Vehicle::V2::PLAYER_SIZE)){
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
                    newTask.player.FORCE_ACC = true;
                    newTask.player.force_acc = 30;
                }
                else newTask.player.FORCE_ACC = false;
                newTask.player.pos = rot_center;
                newTask.player.angle = Utils::Normalize((TEST_REGULATION ? me.Dir()+PARAM::Math::PI/2 : Utils::Normalize((targetPoint - me.RawPos()).dir()) + KickRegulation::instance()->getRegulateAngle(robotNum)));
                GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(1000, newTask.player.angle), COLOR_GREEN);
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


    //是否吸球
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 500), QString("%1 %2 %3").arg(needdribble).arg(me2Ball.mod()).arg(frared).toLatin1(), COLOR_YELLOW);
    if (needdribble && (me2Ball.mod() < 100*10 || frared)) { //球在我前方则吸球
        DribbleStatus::Instance()->setDribbleCommand(robotNum, DRIBBLE_POWER);  //3 before japan
    }

    if(needforcekick) KickStatus::Instance()->setKick(robotNum, power);
    bool isParamTest = FlatParamTest || ChipParamTest;


    if (needkick) {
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
        if(!isParamTest) power = KickRegulation::instance()->regulateCheck(
            robotNum, 
            power, 
            getballTask.player.angle, 
            chip, 
            precision*PARAM::Math::PI/180.0, 
            false,
            true
        );
        
        GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(-200, -1200), QString("get power: %1").arg(power).toLatin1(), COLOR_YELLOW);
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

CPlayerCommand* CZPenaltyGet::execute(const CVisionModule* pVision) {
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}

int CZPenaltyGet::getStaticDir(const CVisionModule* pVision, int staticDir) {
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

bool CZPenaltyGet::judgeShootMode(const CVisionModule * pVision) {
    const MobileVisionT& ball = pVision->ball();
    const int robotNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    const CVector me2Target = targetPoint - me.RawPos();
    double finalDir = me2Target.dir();
    double ballVel2FinalDiff = Utils::Normalize(ball.Vel().dir() - finalDir);

    bool shootMode = fabs(ballVel2FinalDiff) < 0.5;
    return shootMode;
}




