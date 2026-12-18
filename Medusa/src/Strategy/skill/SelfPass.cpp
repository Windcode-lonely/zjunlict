#include "SelfPass.h"
#include "CommandFactory.h"
#include "VisionModule.h"
#include "WorldDefine.h"
#include "Factory.h"
#include "utils.h"
#include "GDebugEngine.h"
#include <math.h>
#include "Global.h"
#include "CircleMotionV2.h"
#include "RobotSensor.h"
#include "staticparams.h"
#include "ChaseBall.h"
#include "ballmodel.h"
#include <ctime>
#include "CUDAModule/CUDAModule.h"
#include "WorldModel.h"
#include "SkillUtils.h"

namespace  {
    const double close_thread = 200;
    double RUSH_BALL_DIR = 30;
    const bool selfpass_verbose = true;
    const int upgrade_cycle = 20;  //!!!
    // bool sim_game;
    bool is_yellow;
    int selfpass_dt;
    // taskMode
    enum selfPassMode {
        CHASEBALL,
        INTERCEPT,
        RAINBOWKICK,
        SIDEMOVE,
    };
    double selfpassAvoidDist = 1400;
    double selfpassAvoidAngle = PARAM::Math::PI/3;
    bool verbose = true;
    const int maxFrared = 100;

    // rainbow kick param
    bool USE_RAINBOW_KICK = false;   //switch for rainbow kick
    const double rainbowRadius = 500;
    const int candiPosNum = 6;
    const double candiPosDist = 300;
    const double sideMoveDist = 700;

    bool IS_SIMULATION = false;
}

CSelfPass::CSelfPass()
{
    replan_flag = true;
    testMode = false; // 3.26, mly
    next_pos = ZCUDAModule::instance()->getBestSelfPass();
    next_q = ZCUDAModule::instance()->getBestSelfPassQ();
    next_angle = task().player.angle;
    last_cycle = 0;
    lastFraredCycle = 0;
    isRainbowKick = false;
    taskMode = CHASEBALL;
    lastTaskMode = CHASEBALL;
    hasGotBall = false;
    sideMovePos = CGeoPoint(-9999, -9999);
    // ZSS::ZParamManager::instance()->loadParam(sim_game,"Alert/SIM_GAME",false);
    ZSS::ZParamManager::instance()->loadParam(is_yellow, "ZAlert/IsYellow", false);
    ZSS::ZParamManager::instance()->loadParam(selfpass_dt, "Messi/selfpass_dt", 1);
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    ZSS::ZParamManager::instance()->loadParam(testMode, "SelfPass/testMode", false);

    rainbowDist = IS_SIMULATION ? 1100 : 2000;
}

CGeoPoint CSelfPass::generateRandomPos(const CVisionModule* pVision)
{
    const int robotNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    double step = 1000;
    srand((unsigned)time(NULL));
    double angle =  double(2*PARAM::Math::PI*rand()/double(RAND_MAX));
    CVector me2next = Utils::Polar2Vector(step, angle);
    return CGeoPoint(me.RawPos() + me2next);
}


// void::CSelfPass::plan(const CVisionModule* pVision)
// {
//     /* --------------------------------- process basic information --------------------------------- */
//     if (pVision->getCycle() - last_cycle > selfpass_dt)
//     {
//         replan_flag = true;
//     }
//     last_cycle = pVision->getCycle();
// //    if (pVision->getCycle()-first_cycle < 5) replan_flag = true;
// //    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1800),QString("first_cycle: %1").arg(first_cycle).toLatin1());
// //    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2000),QString("pVision->getCycle(): %1").arg(pVision->getCycle()).toLatin1());
//     const int robotNum = task().executor;
//     ZCUDAModule::instance()->setNeymar(robotNum);
//     if (final_pos.dist(task().player.pos) > 1e-4) {
//         ZCUDAModule::instance()->setNeymarPos(task().player.pos);
//     }
//     final_pos = task().player.pos;
//     final_angle = task().player.angle;
//     TaskT myTask(task());

//     myTask.executor = robotNum;
//     const PlayerVisionT& me = pVision->ourPlayer(robotNum);
//     bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
//     int fraredon = RobotSensor::Instance()->fraredOn(robotNum);
//     if (!frared || fraredon % upgrade_cycle == 3 || next_pos.dist(final_pos)<1e-4 || ZCUDAModule::instance()->getBestSelfPassQ() < -9000) replan_flag = true;
//     if (selfpass_verbose){
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-400),QString("replan_flag: %1").arg(replan_flag).toLatin1());
//     }

//     if (replan_flag)
//     {
//         next_pos = ZCUDAModule::instance()->getBestSelfPass();
//         next_q = ZCUDAModule::instance()->getBestSelfPassQ();
//         replan_flag = false;
//     }
//     next_angle = (final_pos-next_pos).dir();

//     /* --------------------------------- set subtask --------------------------------- */

//     //sendtask
// //    next_pos = final_pos;
//     myTask.player.style = task().player.style;  //preciseMode
//     myTask.player.flag = task().player.flag; 
// //    myTask.player.flag |= PlayerStatus::NOT_AVOID_OUR_VEHICLE;
// ////    myTask.player.flag |= PlayerStatus::NOT_AVOID_THEIR_VEHICLE;
// //    myTask.player.flag |= PlayerStatus::ALLOW_DSS;
// //    myTask.player.flag |= PlayerStatus::MIN_DSS;

//     myTask.player.pos = next_pos;
//     myTask.player.angle = next_angle;
//     myTask.player.kickpower = task().player.kickpower;

//     setSubTask(TaskFactoryV2::Instance()->ChaseBall(myTask));
//     CStatedTask::plan(pVision);

//     //debug
//     if (selfpass_verbose){
//         static const double minBreakDist = 1000;
//         std::vector<int> enemyNumVec;
//         if (WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), minBreakDist, enemyNumVec, 0))
//         {
//             for (auto enemyNum : enemyNumVec)
//             {
//                 auto & enemy = pVision->theirPlayer(enemyNum);
//                 GDebugEngine::Instance()->gui_debug_line(enemy.RawPos(), enemy.RawPos()+enemy.Vel());
//             }
//         }
//         GDebugEngine::Instance()->gui_debug_line(me.RawPos(), next_pos);
//         GDebugEngine::Instance()->gui_debug_x(next_pos,2);
//         GDebugEngine::Instance()->gui_debug_x(final_pos,1);
//     }
//     if (selfpass_verbose){
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-600),QString("next_pos(%1, %2)").arg(next_pos.x()).arg(next_pos.y()).toLatin1());
//         CGeoPoint bestSelfPassPos = ZCUDAModule::instance()->getBestSelfPass();
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-800),QString("bestSelfPassPos(%1, %2)").arg(bestSelfPassPos.x()).arg(bestSelfPassPos.y()).toLatin1());
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-1000), QString("bestSelfPassQ: %1").arg(ZCUDAModule::instance()->getBestSelfPassQ()).toLatin1());
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-1200), QString("fraredon % upgrade_cycle: %1").arg(fraredon % upgrade_cycle).toLatin1());
//     }
// }

void rainbowDebugMsg(const CGeoPoint& p, std::string msg) {
    // iterate in each letter in msg
    for (int i = 0; i < msg.size(); i++) {
        GDebugEngine::Instance()->gui_debug_msg(p + CVector(i*60,0), msg.substr(i, 1).c_str(), i % COLOR_BLACK);
    }
}


void::CSelfPass::plan(const CVisionModule* pVision) {
    /* --------------------------------- process basic information --------------------------------- */
    if (pVision->getCycle() - last_cycle > selfpass_dt)
    {
        replan_flag = true;
    }
    last_cycle = pVision->getCycle();
    const int robotNum = task().executor;
    ZCUDAModule::instance()->setNeymar(robotNum);
    // static int change_cnt = 0;
    // CGeoPoint prev_finals[5]; // 用于debug
    if (final_pos.dist(task().player.pos) > 1e-4) {
        ZCUDAModule::instance()->setNeymarPos(task().player.pos);
        // prev_finals[change_cnt % 5] = task().player.pos;
        // change_cnt++;
    }

    // int records_to_show = (change_cnt < 5) ? change_cnt : 5;
    // for (int i = 0; i < records_to_show; i++) {
    //     int idx = (change_cnt - records_to_show + i) % 5;  // 从最早到最新排列
    //     GDebugEngine::Instance()->gui_debug_msg(
    //         CGeoPoint(-6000 + i*2000, -4700 ),
    //         QString("Neymar[%1]: (%2, %3)")
    //             .arg(i)
    //             .arg(prev_finals[idx].x())
    //             .arg(prev_finals[idx].y())
    //             .toLatin1()
    //     );
    // }

    final_pos = task().player.pos;
    final_angle = task().player.angle;

    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1600),QString("(SP): final_pos(%1, %2)").arg(final_pos.x()).arg(final_pos.y()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1800),QString("final_angle: %1").arg(final_angle).toLatin1());
    if(testMode){rainbowDebugMsg(CGeoPoint(4000,-2000), "SELFPASS IN TESTMODE NOW!!!!!");}

    TaskT myTask(task());

    myTask.executor = robotNum;
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    const MobileVisionT& ball = pVision->ball();
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    int fraredon = RobotSensor::Instance()->fraredOn(robotNum);
    if (!frared || fraredon % upgrade_cycle == 3 || next_pos.dist(final_pos)<1e-4 || ZCUDAModule::instance()->getBestSelfPassQ() < -9000) replan_flag = true;
    if (selfpass_verbose){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-400),QString("replan_flag: %1").arg(replan_flag).toLatin1());
    }

    if (replan_flag)
    {
        // next_pos = ZCUDAModule::instance()->getBestSelfPass();
        next_pos = MessiDecisionNew::Instance()->getDribbleTarget();
        next_q = ZCUDAModule::instance()->getBestSelfPassQ();
        replan_flag = false;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-200),QString("NEXTPOS: %1, %2").arg(next_pos.x()).arg(next_pos.y()).toLatin1());
    }

    // if (testMode) {
    //     next_pos = task().player.pos;
    // }

    next_angle = (final_pos-next_pos).dir();

    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -2000), QString("next_pos(%1, %2)").arg(next_pos.x()).arg(next_pos.y()).toLatin1());
    GDebugEngine::Instance()->gui_debug_x(next_pos, 2, COLOR_CYAN);


    // process frared
    if(frared) {
        fraredOn = fraredOn > maxFrared ? maxFrared : fraredOn + 1;
        fraredOff = 0;
    }
    else {
        fraredOff = fraredOff > maxFrared ? maxFrared : fraredOff + 1;
        fraredOn = 0;
    }
    int currentCycle = pVision->getCycle();
    if(fraredOn > 10) lastFraredCycle = currentCycle;

    /* --------------------------------- judge taskMode --------------------------------- */

    // enemy detect: whether need avoid enemy
    bool needAvoidEnemy = false;
    int enemyCnt = 0;
    std::vector<int> enemyNumVec;
    const double enemyCloseThres = fmin(2*me.Pos().dist(next_pos), selfpassAvoidDist);
    if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), enemyCloseThres, enemyNumVec, 0)) {
        for (auto enemyNum : enemyNumVec) {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
            bool enemyInFront = fabs(Utils::Normalize((pVision->theirPlayer(enemyNum).Pos() - me.Pos()).dir() - (final_pos - me.Pos()).dir())) < selfpassAvoidAngle;
            bool enemyTooClose = pVision->theirPlayer(enemyNum).Pos().dist(me.Pos()) <= 350;    // too close to rainbow kick
            needAvoidEnemy = enemyInFront && !enemyTooClose;
            if (needAvoidEnemy) {
                enemyCnt++;
                avoidEnemyNum = enemyNum;
            }
            if(enemyCnt > 1) {
                needAvoidEnemy = false;
                break;
            }
        }
    }
    PlayerVisionT avoidEnemy = pVision->theirPlayer(avoidEnemyNum);

    // dir judge: towards final_pos
    double meDir = me.Dir();
    double me2FinalDir = (final_pos - me.Pos()).dir();
    bool towardsFinal = fabs(Utils::Normalize(me2FinalDir - meDir)) < PARAM::Math::PI/2.5;
    const auto diffAngle = fabs(Utils::Normalize(ball.Vel().dir() - (ball.RawPos() - me.RawPos()).dir()));

    // geometry value
    CVector me2ball = ball.RawPos() - me.Pos();
    CVector enemy2ball = ball.RawPos() - avoidEnemy.Pos();
    rainbowEnd = me.Pos() + Utils::Polar2Vector(rainbowDist, me2FinalDir);
    
    CVector updateVec = avoidEnemy.Pos() - startCenter;


    if (USE_RAINBOW_KICK && 
        needAvoidEnemy && 
        // towardsFinal && 
        !Utils::InTheirPenaltyArea(rainbowEnd, 100) && 
        !Utils::InOurPenaltyArea(rainbowEnd, 100) &&
        ball.Pos().dist(final_pos) > 2500) {
        if(isRainbowKick && // has kicked
            currentCycle - lastFraredCycle < 300     // avoid timeout
            ) {
            
            taskMode = SIDEMOVE;

            if (verbose) {
                GDebugEngine::Instance()->gui_debug_msg(sideMovePosRealTime, "sideMovePos", COLOR_CYAN);
                GDebugEngine::Instance()->gui_debug_arc(me.Pos(), sideMoveDist, 0, 360, COLOR_CYAN);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,2000), QString("enemyNum: %1").arg(avoidEnemyNum).toLatin1());
            }
        }
        else if(lastTaskMode != SIDEMOVE) {
            if(fraredOn > 10) hasGotBall = true; // got ball, haven't kicked
            bool ballKicked = ((ball.Valid() && me2ball.mod() >= PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER+40) || WorldModel::Instance()->IsBallKicked(robotNum));
            if(hasGotBall && ballKicked) isRainbowKick = true; // have kicked, ready to enter sidemove
            taskMode = RAINBOWKICK;
        }
        else {
            taskMode = lastTaskMode;
        }
    }
    else {
        taskMode = CHASEBALL;
    }


    /* --------------------------------- taskMode maintain --------------------------------- */

    if(lastTaskMode==SIDEMOVE && 
        (currentCycle - lastFraredCycle < 60 || me2ball.mod() >= 0.8 * enemy2ball.mod()) &&
        ball.Vel().mod() > 400  ){
        // after rainbowkick, keep sidemove for a while
        taskMode = SIDEMOVE;
    }
    if(lastTaskMode==SIDEMOVE &&
        abs(Utils::Normalize(ball.Vel().dir() - (final_pos - ball.Pos()).dir())) > PARAM::Math::PI/3){
        // rainbow kick failed, turn to chaseball
        taskMode = CHASEBALL;

        if(verbose) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 2000), "rainbow kick failed");
        }
    }


    if(verbose) {
        // enemyInFront detect area
        GDebugEngine::Instance()->gui_debug_arc(me.Pos(), selfpassAvoidDist, Utils::Normalize((final_pos - me.Pos()).dir() - selfpassAvoidAngle) / PARAM::Math::PI * 180, 2*selfpassAvoidAngle / PARAM::Math::PI * 180, COLOR_ORANGE);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(selfpassAvoidDist, (final_pos - me.Pos()).dir() - selfpassAvoidAngle), COLOR_ORANGE);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(selfpassAvoidDist, (final_pos - me.Pos()).dir() + selfpassAvoidAngle), COLOR_ORANGE); 
        // enemyTooClose detect area
//        GDebugEngine::Instance()->gui_debug_arc(me.Pos(), IGNORE_CLOSE_ENEMY_DIST, 0, 360, COLOR_ORANGE);

        // draw bool
        GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 200), QString("hasGotBall: %1").arg(hasGotBall).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 400), QString("isRainbowKick: %1").arg(isRainbowKick).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 600), QString("needAvoidEnemy: %1").arg(needAvoidEnemy).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 800), QString("towardsFinal: %1").arg(towardsFinal).toLatin1());

        // GDebugEngine::Instance()->gui_debug_msg(rainbowEnd, "rainbowEnd", COLOR_CYAN);
        // rainbowDebugMsg(rainbowEnd, "rainbowEnd");

    }

    /* --------------------------------- set subtask --------------------------------- */
    if(taskMode == CHASEBALL) {
        // reset
        isRainbowKick = false;
        hasGotBall = false;
        sideMovePos = CGeoPoint(-9999, -9999);
        selfpassAvoidDist = 1400;
        selfpassAvoidAngle = PARAM::Math::PI/3;

        myTask.player.pos = next_pos;
        myTask.player.angle = next_angle;
        myTask.player.kickpower = task().player.kickpower;

        if (testMode) {
            myTask.player.flag |= PlayerStatus::NOT_AVOID_PENALTY;
        }

        setSubTask(TaskFactoryV2::Instance()->ChaseBall(myTask));
        if(verbose) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 100), "CHASEBALL");
            GDebugEngine::Instance()->gui_debug_msg(next_pos, "next_pos", COLOR_CYAN);
            GDebugEngine::Instance()->gui_debug_msg(next_pos+CVector(0,200), QString("power: %1").arg(task().player.kickpower).toLatin1(), COLOR_CYAN);
        }
    }
    else if(taskMode == INTERCEPT) {
        double power = (me.Pos() - ball.RawPos()).mod();
        setSubTask(PlayerRole::makeItGetBallV4(robotNum, PlayerStatus::KICK, next_pos, CGeoPoint(9999,9999), power, -1));
        if(verbose) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 100), "INTERCEPT");
        }
    }
    else if(taskMode == RAINBOWKICK) {
        startCenter = avoidEnemy.Pos();
        double power = abs((me.Pos() - rainbowEnd).mod());
        setSubTask(PlayerRole::makeItGetBallV4(robotNum, PlayerStatus::CHIP + PlayerStatus::KICK, rainbowEnd, CGeoPoint(0,0), power, -1));
        if(verbose) {
            // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 100), "RAINBOWKICK");
            rainbowDebugMsg(me.Pos() + CVector(0, 100), "RAINBOWKICK");
        }
    }
    else if(taskMode == SIDEMOVE) {
        // calculate sidemove pos
        CGeoPoint sideMovePoint1 = avoidEnemy.Pos() + Utils::Polar2Vector(1300, (final_pos - avoidEnemy.Pos()).dir() - PARAM::Math::PI / 7);
        CGeoPoint sideMovePoint2 = avoidEnemy.Pos() + Utils::Polar2Vector(1300, (final_pos - avoidEnemy.Pos()).dir() + PARAM::Math::PI / 7);

        sideMovePosRealTime = (me.Pos() - sideMovePoint1).mod() < (me.Pos() - sideMovePoint2).mod() ? sideMovePoint1 : sideMovePoint2;
        
        if((me.Pos() - sideMovePosRealTime).mod() < sideMoveDist || me2ball.mod() < enemy2ball.mod()) {
            // update next target pos
            sideMovePosRealTime = ball.RawPos();
        }

        selfpassAvoidDist = 500;
        selfpassAvoidAngle = PARAM::Math::PI/1.5;


        const double targetDir = me2ball.dir();
        CGeoPoint center;
        double radius = 0.0;
        bool useBackCenterRound = ZSkillUtils::instance()->solveBackCenterArcByBackwardRays(
            me.RawPos(), me.RawDir(), sideMovePosRealTime, targetDir, center, radius);
        useBackCenterRound = false;  // 写崩了 先不用
        if(useBackCenterRound) {
            myTask.player.pos = center;
            myTask.player.rotate_radius = radius;
            myTask.player.angle = (sideMovePosRealTime - center).dir();
            myTask.player.style = BackCenterRound;
            myTask.player.dribble_power = 0;
            myTask.player.max_speed = 3500;
            myTask.player.max_rot_speed = 10;
            setSubTask(TaskFactoryV2::Instance()->CircleMoveV2(myTask));

            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5), "Side Move for Weakdribble!", COLOR_CYAN);
            GDebugEngine::Instance()->gui_debug_x(center, COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_arc(center, radius,
                                                    (me.RawPos() - center).dir() / PARAM::Math::PI * 180.0,
                                                    Utils::Normalize((sideMovePosRealTime - center).dir() - (me.RawPos() - center).dir()) / PARAM::Math::PI * 180.0,
                                                    COLOR_GREEN);
        }
        else {
            CVector vel = (sideMovePosRealTime - me.Pos()).unit() * 200;
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5), "Side Move WD failed!!", COLOR_CYAN);
            // setSubTask(PlayerRole::makeItSimpleGoto(robotNum, sideMovePos, me2ball.dir(), 0));
            setSubTask(PlayerRole::makeItSimpleGoto(robotNum, sideMovePosRealTime,
                                                    targetDir, vel, 0, 4000, 100, 3500, 0));
        }
        if(verbose) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 100), "SIDEMOVE");
            GDebugEngine::Instance()->gui_debug_msg(sideMovePoint1, "sideMovePoint1", COLOR_CYAN);
            GDebugEngine::Instance()->gui_debug_msg(sideMovePoint2, "sideMovePoint2", COLOR_CYAN);

            GDebugEngine::Instance()->gui_debug_line(avoidEnemy.Pos(), sideMovePoint1, COLOR_CYAN);
            GDebugEngine::Instance()->gui_debug_line(avoidEnemy.Pos(), sideMovePoint2, COLOR_CYAN);
            if(useBackCenterRound) {
                GDebugEngine::Instance()->gui_debug_msg(center, "backCenterRound", COLOR_GREEN);
            }
        }
    }

    lastTaskMode = taskMode;

    CStatedTask::plan(pVision);
}

CPlayerCommand* CSelfPass::execute(const CVisionModule *pVision){
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}
