#include "ZAttackNew.h"
#include "GDebugEngine.h"
#include <VisionModule.h>
#include "RobotSensor.h"
#include "skill/Factory.h"
#include "ControlModel.h"
#include <utils.h>
#include <DribbleStatus.h>
#include <ControlModel.h>
#include "TaskMediator.h"
#include "SkillUtils.h"
#include "WorldModel.h"
#include "ShootModule.h"
#include "CUDAModule/CUDAModule.h"
#include "kickregulation.h"
#include "messidecisionnew.h"


// switches for zattacknew
namespace {
    const int verbose = true;
    double deltaTime = -1.0;//0.0;
    enum class TaskMode{
        ZGET,
        ZPASS,
        ZBREAK,
        ZBREAK_FOR_SHOOT,
        ZBREAK_FOR_PASS,
        ZBREAK_FOR_SELFPASS,
        ZCIRCLE_PASS,
        ZBLOCKING,
        ZMARKING,
        ZSELFPASS,
        ZCLEAR,
        ZCHASE,
        ZSTEP,
        NO_TASK
    };
    auto currentTaskMode = TaskMode::NO_TASK;
    auto lastTaskMode = TaskMode::NO_TASK;
    auto nextTaskMode = TaskMode::NO_TASK;
    const double DEBUG_TEXT_MOD = -50*10;
    const double DEBUG_TEXT_STEP = 200;
    const double DEBUG_TEXT_DIR = -PARAM::Math::PI/2.5;
    double FRICTION = 135;
    const int maxFrared = 100;
    double IGNORE_CLOSE_ENEMY_DIST = 300;
    double shoot_limit = 0;
    double DRIBBLE_DIST;
    double RUSH_BALL_ANGLE = 40;
    const double passAvoidDist = 2000;
    const double passAvoidAngle = PARAM::Math::PI/12.0;
    const double selfpassAvoidDist = 1000;
    const double selfpassAvoidAngle = PARAM::Math::PI/3.8;

    // step touch
    bool USE_STEP = true;
    const double NORMAL_TOUCH_DIR = 70.0;   //根据球踢出后偏移的角度判断是否要touch
    const int STEP_POS_NUM = 7;
    const double STEP_DIST = 600;

    // clearance
    bool USE_CLEARANCE = true;

    // chase
    double CHASE_DIR = 45;
    bool USE_CHASE = true;
    //pass
    double theirInterThres = 0.5;

    //marking
    bool USE_MARKING = true;
    double MARKING_DIST = 800;
    double MARKING_ANGLE = PARAM::Math::PI/2.2;

    // only use zget
    bool USE_ZGET = false;
}

CZAttackNew::CZAttackNew() : fraredOn(0) {

    bool isYellow = false;

    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    if (IS_SIMULATION)
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);

    ZSS::ZParamManager::instance()->loadParam(IGNORE_CLOSE_ENEMY_DIST,"Messi/IGNORE_CLOSE_ENEMY_DIST",700);
    keep_theirBall = 0;
    miniSelfPassPos.fill(9999, 9999);
    haveStepped = false;
    lastRobotNum = -1;
    markingCnt = 0;
    CrossOverPos = CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-500, 0);
    ZSS::ZParamManager::instance()->loadParam(shoot_limit, "Shoot/FlatKickMax", 6300);
    ZSS::ZParamManager::instance()->loadParam(CHASE_DIR, "Messi/CHASE_DIR", 45);
    ZSS::ZParamManager::instance()->loadParam(DRIBBLE_DIST,"ZBreak/DRIBBLE_DIST",70*10);
    ZSS::ZParamManager::instance()->loadParam(isYellow,"ZAlert/IsYellow",false);
    ZSS::ZParamManager::instance()->loadParam(USE_STEP,"ZAttackNew/USE_STEP",true);
    ZSS::ZParamManager::instance()->loadParam(USE_CLEARANCE,"ZAttackNew/USE_CLEARANCE",true);
    ZSS::ZParamManager::instance()->loadParam(USE_CHASE,"ZAttackNew/USE_CHASE",true);
    ZSS::ZParamManager::instance()->loadParam(USE_MARKING,"ZAttackNew/USE_MARKING",true);
    ZSS::ZParamManager::instance()->loadParam(theirInterThres, "ZAttackNew/theirInterThres", 0.5);
    ZSS::ZParamManager::instance()->loadParam(RUSH_BALL_ANGLE, "GetBall/RushBallAngle", 40);
    ZSS::ZParamManager::instance()->loadParam(MARKING_DIST, "ZAttackNew/MARKING_DIST", 800);
    ZSS::ZParamManager::instance()->loadParam(MARKING_ANGLE, "ZAttackNew/MARKING_ANGLE", 80);
    ZSS::ZParamManager::instance()->loadParam(USE_ZGET,"MessiNew/USE_ZGET", false);

    // USE_STEP = isYellow ? false : true;
}


void CZAttackNew::plan(const CVisionModule* pVision) {
    /* ---------------------------------- Step 1. preprocess vision and lua information ----------------------------------*/
    const auto& ball = pVision->ball();
    const CGeoPoint passTarget = MessiDecisionNew::Instance()->getTarget();
    const CGeoPoint waitPos(task().player.kickpower, task().player.chipkickpower);  // 这里的kickpower和chipkickpower为复用的老接口，实际上是用来存放waitPos的x和y坐标的
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
    const auto& enemy = pVision->theirPlayer(bestEnemyNum);
    double power = task().player.rotdir;    // 同理复用老接口
    const int kick_flag = task().player.kick_flag;
    const int flag = PlayerStatus::ALLOW_DSS;
    double precision = task().player.kickprecision > 0 ? task().player.kickprecision : -1; //传球精度控制,-1表示使用默认精度
    // initialize goal
    CGeoPoint ourGoal = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, 0);
    CGeoPoint theirGoal = CGeoPoint(PARAM::Field::PITCH_LENGTH/2, 0);   //temp note:这个变量的原名是GoalPos，注意代码迁移时的变量名修改

    // preprocess important vectors
    CVector me2ball = ball.Pos() - me.Pos();
    CVector me2enemy = enemy.Pos() - me.Pos();
    CVector me2target = passTarget - me.Pos();
    CVector enemy2ball = ball.Pos() - enemy.Pos();
    CVector enemy2ourGoal = ourGoal - enemy.Pos();

    // preprocess frared counter
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    if(frared) fraredOn = fraredOn > maxFrared ? maxFrared : fraredOn + 1;
    else fraredOn = 0;
    // preprocess flag
    // bool needkick = kick_flag & PlayerStatus::KICK;
    // bool needchip = kick_flag & PlayerStatus::CHIP;
    // bool forcekick = kick_flag & PlayerStatus::FORCE_KICK;
    bool needkick = MessiDecisionNew::Instance()->getCanKick();
    bool needchip = !MessiDecisionNew::Instance()->getIsFlat(); // 4.21, 原来没有取反
    bool forcekick = MessiDecisionNew::Instance()->getCanKickNow();
    bool meShoot = MessiDecisionNew::Instance()->getMeShoot();
    // get inter time
    auto ourInterTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
    auto ourChaseTime = ZSkillUtils::instance()->getOurChaseTime(robotNum);
    CGeoPoint ourInterPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);
    auto theirInterTime = ZSkillUtils::instance()->getTheirInterTime(bestEnemyNum);
    CGeoPoint theirInterPoint = ZSkillUtils::instance()->getTheirInterPoint(bestEnemyNum);

    // preprocess ball status
    string ballStatus = ZSkillUtils::instance()->getBallStatus();
    // string ballStatus = ZSkillUtils::instance()->getFilteredBallStatus();
    bool _ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");
    bool _theirBall = (ballStatus == "Their" || ballStatus == "TheirHolding");

    // preprocess other important variables
    bool enemyDribble = enemy2ball.mod() < PARAM::Vehicle::V2::PLAYER_SIZE * 2; // 对方在带球
    bool blocked = teammateBlock(pVision, me.Pos(), passTarget, 300);   // 是否有队友挡住了传球路线
    bool needClearance = Utils::InOurPenaltyArea(me.Pos(), 5 * PARAM::Vehicle::V2::PLAYER_SIZE) && fraredOn > 5 && blocked;
    bool ZSelfPass_ZBreak = false;
    bool MINI_SELFPASS = false;
    double dirDiff = fabs(Utils::Normalize(me.Dir() - (passTarget - me.Pos()).dir()));
    const auto ballBias = fabs(Utils::Normalize(ball.Vel().dir() - (ball.RawPos() - me.RawPos()).dir())) / PARAM::Math::PI * 180;
    bool debugSelfPass = false;
    static bool selfpassState = false;  // 能否保持在selfpass
    static CGeoPoint clearStartPos = me.Pos();
    if(fraredOn == 0) clearStartPos = me.Pos();
    nextTaskMode = TaskMode::NO_TASK;
    currentTaskMode = TaskMode::NO_TASK;

    // messi interface
    CMessiDecisionNew::LeaderState leaderState = MessiDecisionNew::Instance()->getLeaderState();
    CGeoPoint selfpass_NextPos = CGeoPoint(9999,9999);  // 下一次自传的位置
    selfpass_NextPos = MessiDecisionNew::Instance()->getDribbleTarget();

    CGeoPoint bestStepPos;

    //wanglijie add not necessary
    CrossOverPos = MessiDecisionNew::Instance()->getFinalSelfPassPos();
    CVector me2CrossOverPos = CrossOverPos - me.Pos();
    CVector me2SelfpassNextPos = selfpass_NextPos - me.Pos();
    ZCUDAModule::instance()->setNeymar(robotNum);
    ZCUDAModule::instance()->setNeymarPos(CrossOverPos);

    /* ---------------------------------- Step 2. judge next task mode ----------------------------------*/
    /* 
     * basic task mode judgement: shoot goal, pass to teammate or dribble to target point
     * decision tree:
        * layer 1: ball belongs
        * layer 2: messinew leaderstate
     */


    // ourball
    if (!_theirBall || fraredOn > 10) {
        switch (leaderState) {
            // decide to shoot goal
            case CMessiDecisionNew::LeaderStates::Shoot: {
                // can shoot goal
                if ((needkick || forcekick) && !meShoot) {
                    bool needLargeRotate;
                    if( fabs(me2ball.theta(me2target)) > 60.0 * PARAM::Math::PI / 180.0) {
                        needLargeRotate = true;
                    } else {
                        needLargeRotate = false;
                    }
                    if( !needLargeRotate && me.Pos().x() > (PARAM::Field::PITCH_LENGTH/2.0 - PARAM::Field::PENALTY_AREA_DEPTH - 1400) && me.Pos().x() < (PARAM::Field::PITCH_LENGTH/2.0 - PARAM::Field::PENALTY_AREA_DEPTH + 700) && fabs(me.Pos().y()) < (PARAM::Field::PENALTY_AREA_WIDTH/2.0 + 800)){
                        nextTaskMode = TaskMode::ZBREAK;
                    }
                    else nextTaskMode = TaskMode::ZGET;
                    if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), "Shoot", COLOR_ORANGE);
                }
                // cannot shoot goal
                else {
                    nextTaskMode = TaskMode::ZBREAK;
                    if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), "Prepare for Shoot", COLOR_PURPLE);
                }
                power = shoot_limit;
            } break;

            // decide to pass to teammate
            case CMessiDecisionNew::LeaderStates::Pass: {
                // nextTaskMode = TaskMode::ZBREAK;
                if (theirInterTime < theirInterThres || (!needkick && (fraredOn > 7)))      //wang lijie note, can be loaded to data board
                    nextTaskMode = TaskMode::ZBREAK;
                else
                    nextTaskMode = TaskMode::ZGET;

                if(verbose) {
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Pass", COLOR_ORANGE);
                }
            } break;

            // deceide to dribble to target point
            case CMessiDecisionNew::LeaderStates::Dribble: {
                debugSelfPass = true;
                nextTaskMode = TaskMode::ZSELFPASS;
                if(verbose) {
                    // enemyInFront detect area
                    GDebugEngine::Instance()->gui_debug_arc(me.Pos(), selfpassAvoidDist, Utils::Normalize(me.Dir() - selfpassAvoidAngle) / PARAM::Math::PI * 180, 2*selfpassAvoidAngle / PARAM::Math::PI * 180, COLOR_ORANGE);
                    GDebugEngine::Instance()->gui_debug_line(me.Pos()+Utils::Polar2Vector(IGNORE_CLOSE_ENEMY_DIST, me.Dir() - selfpassAvoidAngle), me.Pos()+Utils::Polar2Vector(selfpassAvoidDist, me.Dir() - selfpassAvoidAngle), COLOR_ORANGE);
                    GDebugEngine::Instance()->gui_debug_line(me.Pos()+Utils::Polar2Vector(IGNORE_CLOSE_ENEMY_DIST, me.Dir() + selfpassAvoidAngle), me.Pos()+Utils::Polar2Vector(selfpassAvoidDist, me.Dir() + selfpassAvoidAngle), COLOR_ORANGE);
                    // enemyTooClose detect area
                    GDebugEngine::Instance()->gui_debug_arc(me.Pos(), IGNORE_CLOSE_ENEMY_DIST, Utils::Normalize(me.Dir() + selfpassAvoidAngle) / PARAM::Math::PI * 180, 360-2*selfpassAvoidAngle / PARAM::Math::PI * 180, COLOR_ORANGE);
                }
            } break;

            default:
                break;
        }
        // debug
        if(verbose) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "OurBall", COLOR_ORANGE);
        }
    }

    // theirball
    else {
        keep_theirBall++;
        bool enemyHoldBall = enemy2ball.mod() < 20*10 && fabs(Utils::Normalize(enemy.Dir() - enemy2ball.dir())) < PARAM::Math::PI/4;
        bool enemyFaceGoal = fabs(Utils::Normalize(enemy2ourGoal.dir() - enemy.Dir())) < PARAM::Math::PI/2;
        nextTaskMode = TaskMode::ZGET;

        //debug
        if(verbose) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "TheirBall", COLOR_ORANGE);
        }
    }

    /* ---------------------------------- Step 3. judge current task mode ----------------------------------*/
    /* 
     * advanced task mode judgement: clearance, step touch, etc.
     * default: if no advanced task is needed, directly execute next task mode
     */

    // judge enemy around
    bool needAvoidEnemy = false;
    std::vector<int> enemyNumVec;
    const double enemyCloseThres = fmin(2*me.Pos().dist(selfpass_NextPos), selfpassAvoidDist);
    if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), enemyCloseThres, enemyNumVec, 0)) {
        for (auto enemyNum : enemyNumVec) {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
            bool enemyInFront = fabs(Utils::Normalize((pVision->theirPlayer(enemyNum).Pos() - me.Pos()).dir() - me2SelfpassNextPos.dir())) < selfpassAvoidAngle;
            // bool enemyTooClose = pVision->theirPlayer(enemyNum).Pos().dist(me.Pos()) <= IGNORE_CLOSE_ENEMY_DIST;
            bool enemyTooClose = false;
            needAvoidEnemy = enemyInFront || enemyTooClose;
            if (needAvoidEnemy) break;
        }
    }

    // judge anglediff to selfpass next pos
    if (needAvoidEnemy && nextTaskMode == TaskMode::ZSELFPASS) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), "ZBreak For Selfpass", COLOR_ORANGE);
        debugSelfPass = false;
        currentTaskMode = TaskMode::ZBREAK;
    }
    if(leaderState != CMessiDecisionNew::LeaderStates::Dribble) {
        selfpassState = false;
    }

    // holding ball
    if(fraredOn > 10) {
        // judge clearance
        if (leaderState != CMessiDecisionNew::LeaderStates::Shoot && needClearance) {
            // needclearance
            currentTaskMode = TaskMode::ZCLEAR;
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), "Clearance", COLOR_ORANGE);
        }
        else if (lastTaskMode == TaskMode::ZCLEAR) {
            // just get rid of clearance
            if(precision == -1 ? dirDiff < PARAM::Math::PI/30 : dirDiff < precision){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(5500, -4500), "ZCLEAR HERE!!!", COLOR_ORANGE);
                if(needchip) KickStatus::Instance()->setChipKick(robotNum, power);
                else if(needkick) KickStatus::Instance()->setKick(robotNum, power);
            }
            else{
                currentTaskMode = TaskMode::ZBREAK;
            }
        }

        // judge zmarking
        double markingAng = MARKING_ANGLE / 180 * PARAM::Math::PI;
        bool enemyTooClose = false;
        if(needkick && needchip) enemyTooClose = me2enemy.mod() < MARKING_DIST;
        else enemyTooClose = me2enemy.mod() < MARKING_DIST;
        bool enemyBlockTarget = enemyTooClose && fabs(Utils::Normalize(me2enemy.dir() - (nextTaskMode == TaskMode::ZSELFPASS ? me2SelfpassNextPos.dir() : me2target.dir()))) < markingAng;
        bool cannotKickInstantly = fabs(Utils::Normalize(me.Dir() - me2target.dir())) > PARAM::Math::PI/6 && (needkick || forcekick);
        // std::vector<int> enemyVec;
        // WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), MARKING_DIST*1.5, enemyVec, 0);
        if (USE_MARKING &&
            markingCnt < 260 &&
            !Utils::InOurPenaltyArea(me.Pos(), 1000) && // do not mark near our penalty area
            ZSkillUtils::instance()->getTheirHoldingPlayer() == -1 &&
            leaderState != CMessiDecisionNew::LeaderStates::Shoot &&
            Utils::IsInField(me.Pos(), PARAM::Vehicle::V2::PLAYER_SIZE*2) &&
            enemyBlockTarget/*  && cannotKickInstantly */) {
            currentTaskMode = TaskMode::ZMARKING;
            markingCnt++;
            if(verbose) {
                double debug_radius = needchip ? MARKING_DIST * 0.6 : MARKING_DIST;
                GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), "Marking", COLOR_ORANGE);
                GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 2*DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), QString("MarkingCnt:%1").arg(markingCnt).toLatin1(), COLOR_ORANGE);
                GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(debug_radius, Utils::Normalize(me2target.dir() + markingAng)), COLOR_ORANGE);
                GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(debug_radius, Utils::Normalize(me2target.dir() - markingAng)), COLOR_ORANGE);
                GDebugEngine::Instance()->gui_debug_arc(me.Pos(), debug_radius, Utils::Normalize(me2target.dir() - markingAng)/M_PI*180, 2*markingAng/M_PI*180, COLOR_ORANGE);
            }
        }

        if(leaderState == CMessiDecisionNew::LeaderStates::Dribble) {
            selfpassState = true;
        }
    }

    // not holding ball
    else {

        // judge step
        CVector interPoint2target = passTarget - ourInterPoint;
        double touchDiff = fabs(Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - interPoint2target.dir()));
        std::vector<int> enemyNumVec500;
        std::vector<int> enemyNumVec700;
        WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), 500, enemyNumVec500, 0);
        WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), 700, enemyNumVec700, 0);
        if(USE_STEP &&
            leaderState != CMessiDecisionNew::LeaderStates::Shoot &&   // do not use step touch when shooting
            // touchDiff > 45.0 / 180.0 * PARAM::Math::PI &&  // do not use step touch when can inter touch directly to target
            enemyNumVec500.size() == 0 &&  // do not use step touch when enemy too close
            enemyNumVec700.size() <= 1 &&  // do not use step touch when too many enemy around
            ball.X() > -1000     // do not use step touch when ball is near our goal
        ) {
            double bestScore = -9999;
            bestScore = generateStepPos(pVision, bestStepPos, passTarget, ourInterPoint);
        

            if(bestScore > -8888) {
                    currentTaskMode = TaskMode::ZSTEP;
            }
        }

        // judge chase
        if(USE_CHASE &&
            leaderState == CMessiDecisionNew::LeaderStates::Shoot 
        ) {
            const double chaseDir = me2ball.dir();
            const double ballVelDir = ball.Vel().dir();
            const double targetDir = (ShootModule::Instance()->getBestTarget() - ball.Pos()).dir();
            const double chaseAngle = lastTaskMode == TaskMode::ZCHASE ? (CHASE_DIR + 5) * PARAM::Math::PI / 180 : CHASE_DIR * PARAM::Math::PI / 180; 
            if(fabs(Utils::Normalize(ballVelDir - targetDir)) < chaseAngle && fabs(Utils::Normalize(chaseDir - ballVelDir)) < chaseAngle
                        && fabs(Utils::Normalize(chaseDir - targetDir)) < chaseAngle && (lastTaskMode == TaskMode::ZCHASE || ball.Pos().dist(me.Pos()) > 1000)) {
                currentTaskMode = TaskMode::ZCHASE;
            }
        }

        // judge touch for selfpass
        bool rightBehindBall = false;

        if(!ball.Valid()) rightBehindBall = true;
        else if(ball.Vel().mod() > 500 && ball.Pos().dist(me.Pos()) > 200){
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 8*DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), ("ballbias"), COLOR_GREEN);
            if(ballBias < RUSH_BALL_ANGLE*1.2) rightBehindBall = true;
        }
        else{
            double ballDir = fabs((ball.Pos() - me.Pos()).theta(Utils::Polar2Vector(1,me.Dir())));
            if(ball.Pos().dist(me.Pos()) > 200){
                GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 8*DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), ("balldir30"), COLOR_GREEN);
                if(ballDir < 30 / 180.0 * PARAM::Math::PI) {
                    rightBehindBall = true;
                }
            }
            else if(ball.Pos().dist(me.Pos()) > 150){
                GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 8*DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), ("balldir60"), COLOR_GREEN);
                if(ballDir < 60 / 180.0 * PARAM::Math::PI) {
                    rightBehindBall = true;
                }
            }
            else /*if(RobotSensor::Instance()->fraredOff(robotNum)<20)*/ rightBehindBall = true;
        }

        if((!rightBehindBall || !selfpassState) && nextTaskMode == TaskMode::ZSELFPASS) {
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), "ZGET to Selfpass", COLOR_ORANGE);
            debugSelfPass = false;
            selfpassState = false;
            currentTaskMode = TaskMode::ZGET;
        }
        if(debugSelfPass){
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 7*DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), QString("ballvel:%1 me2ball:%2").arg(ball.Vel().dir()).arg((ball.RawPos() - me.RawPos()).dir()).toLatin1(), COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 6*DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), QString("BallBias:%1 balldir:%2 bb:%3").arg(ballBias).arg(fabs((ball.Pos() - me.Pos()).theta(Utils::Polar2Vector(1,me.Dir())))).arg(rightBehindBall).toLatin1(), COLOR_GREEN);
        }
        markingCnt = 0;
    }

    // default current task mode
    if(currentTaskMode == TaskMode::NO_TASK) {
        currentTaskMode = nextTaskMode;
    }

    // special case: only use getball
    if(USE_ZGET && currentTaskMode != TaskMode::ZMARKING) {
        nextTaskMode = TaskMode::ZGET;
        currentTaskMode = nextTaskMode;
    }
    if(debugSelfPass){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - DEBUG_TEXT_STEP, DEBUG_TEXT_DIR), "Selfpass", COLOR_ORANGE);
    }

    /* ---------------------------------- Step 4. set subtask ----------------------------------*/


    switch (currentTaskMode)
    {
        case TaskMode::ZGET: {
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZGET", COLOR_RED);
            if(nextTaskMode == TaskMode::ZSELFPASS) {
                double selfpass_power = (me.Pos() - selfpass_NextPos).mod();
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, selfpass_NextPos, waitPos, selfpass_power, precision));
            }
            else {
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, passTarget, waitPos, power, precision));
            }
        }break;

        case TaskMode::ZBREAK: {
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZBREAK", COLOR_RED);
            if(nextTaskMode == TaskMode::ZGET) {
                setSubTask(PlayerRole::makeItZBreak(robotNum, passTarget, power, kick_flag, precision));
            }
            else if(nextTaskMode == TaskMode::ZSELFPASS) {
                double selfpass_power = (me.Pos() - selfpass_NextPos).mod();
                setSubTask(PlayerRole::makeItZBreak(robotNum, selfpass_NextPos, selfpass_power, 0, precision));
            }
            else if(nextTaskMode == TaskMode::ZBREAK) {
                setSubTask(PlayerRole::makeItZBreak(robotNum, passTarget, power, kick_flag, precision));
            }
        }break;

        case TaskMode::ZSELFPASS: {
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZSELFPASS", COLOR_RED);
            double selfpass_angle = (theirGoal-CrossOverPos).dir();
            setSubTask(PlayerRole::makeItSelfPass(robotNum, CrossOverPos, selfpass_angle, 0));
        }break;

        case TaskMode::ZSTEP: {
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZSTEP", COLOR_RED);
            double step_power = 1000;
            setSubTask(PlayerRole::makeItGetBallV4(robotNum, PlayerStatus::KICK, bestStepPos, waitPos, step_power, precision));
        }break;

        case TaskMode::ZCLEAR: {
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZCLEAR", COLOR_RED);
            CVector offset = me.Pos().x() > -PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH ? CVector(800,0) : me.Pos().y() > 0 ? CVector(0, 800) : CVector(0, -800);
            if((me.Pos() - clearStartPos).mod() > 800) offset = CVector(0,0);
            setSubTask(PlayerRole::makeItGoto(robotNum, me.RawPos()+offset, (passTarget - me.Pos()).dir()));
        }break;

        case TaskMode::ZCHASE: {
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZCHASE", COLOR_RED);
            TaskT chaseTask;
            chaseTask.executor = robotNum;
            chaseTask.player.pos = passTarget;
            chaseTask.player.kickpower = power;
            chaseTask.player.kick_flag = kick_flag;
            chaseTask.player.motion_mode = PlayerStatus::MotionMode::CHASE_BALL;
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(chaseTask));
        }break;

        case TaskMode::ZMARKING: {
            if(verbose)GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZMARKING", COLOR_RED);

            double marking_offset = PARAM::Math::PI / 9;
            double enemyMarkingDir = Utils::Normalize(ball.Valid() ? enemy2ball.dir() : Utils::Normalize(me2enemy.dir()+PARAM::Math::PI) + marking_offset);
            double markingAngDiff = fabs(Utils::Normalize(enemyMarkingDir - me2ball.dir()));
            int marking_flag = PlayerStatus::RUSH | PlayerStatus::SAFE;
            CGeoPoint faceTarget = me.Pos() + Utils::Polar2Vector(1000, enemyMarkingDir);
            if(markingAngDiff > PARAM::Math::PI/2.0) {
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, marking_flag, faceTarget, waitPos, 0, -1));
            }
            else {
                TaskT markingTask;
                markingTask.executor = robotNum;
                markingTask.player.pos = me.RawPos();
                markingTask.player.angle = enemyMarkingDir;
                markingTask.player.kick_flag = PlayerStatus::DRIBBLING;
                setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(markingTask));
            }
        }break;

    default:{
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "NO TASK", COLOR_RED);
    } break;
    }



    // process before return
    lastTaskMode = currentTaskMode;
    lastRobotNum = robotNum;
    lastBestStepPos = bestStepPos;
    DribbleStatus::Instance()->setDribbleCommand(robotNum, 3);
    _lastCycle = pVision->getCycle();


    return CStatedTask::plan(pVision);
}

CPlayerCommand* CZAttackNew::execute(const CVisionModule* pVision) {
    if (subTask()) {
        return subTask()->execute(pVision);
    }
    return nullptr;
}




bool CZAttackNew::teammateBlock(const CVisionModule* pVision, const CGeoPoint &start, const CGeoPoint &target, const float &threshold) const
{
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
    {
        if(i == task().executor) continue;
        if(!pVision->ourPlayer(i).Valid()) continue;
        double targetDir = (target - start).dir();
        double blockDir = (pVision->ourPlayer(i).Pos() - start).dir();
        if(pVision->ourPlayer(i).Pos().dist(start) < threshold && fabs(Utils::Normalize(blockDir - targetDir)) < PARAM::Math::PI / 4)
        {
            return true;
        }
    }
    return false;
}

int CZAttackNew::generateStepPos(const CVisionModule* pVision, CGeoPoint bestStepPos, const CGeoPoint passTarget, const CGeoPoint ourInterPoint) {
    const auto& ball = pVision->ball();
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    CVector me2target = passTarget - me.Pos();
    CVector me2ball = ball.Pos() - me.Pos();
    CVector interPoint2target = passTarget - ourInterPoint;
    CVector interPoint2ball = ball.Pos() - ourInterPoint;
    double ballAngleDiff = fabs(Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - me.Dir()));
    double touch_dir = NORMAL_TOUCH_DIR / 180.0 * PARAM::Math::PI;
    if (ballAngleDiff < touch_dir * 1.8 && ball.Vel().mod() > 800 &&
        me2target.mod() > STEP_DIST * 2.5
    ) { // May touch
        double bestScore = -9999;
        for(int i=0;i<STEP_POS_NUM;i++) {
            double step_dir = Utils::Normalize(/* me.Dir() */interPoint2ball.dir() + touch_dir / STEP_POS_NUM * i*2 - touch_dir );
            CGeoPoint step_pos = me.Pos() + Utils::Polar2Vector(STEP_DIST, step_dir);
            double score = 0;

            // for debug
            double enemy2projscore = 0;
            double enemy2stepscore = 0;
            double enemypredict2stepscore = 0;
            double target2stepscore = 0;
            double dirDiffScore = 0;

            // calculate score by enemy around
            /* 
                * step pos score components:
                * 1. calculate the avg distance between enemy and projection point
                * 2. calculate the avg distance between enemy and step pos
                * 3. calculate the bias between step pos and target pos
                * 4. calculate the damp to avoid fluctuation when ball is near
                */
            CGeoLine step_line(me.Pos(),me.Pos() + Utils::Polar2Vector(9999, step_dir));
            std::vector<int> enemyNumVec;
            if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), 3000, enemyNumVec, 0)) {
                for (auto enemyNum : enemyNumVec) {
                    CGeoPoint enemyPos = pVision->theirPlayer(enemyNum).Pos();
                    CGeoPoint proj = step_line.projection(enemyPos);

                    if(Utils::InTheirPenaltyArea(enemyPos, 0)) continue;

                    double enemy2proj = (enemyPos-proj).mod();
                    double enemy2step = (enemyPos-step_pos).mod();

                    if((enemyPos - me.Pos()).theta(Utils::Polar2Vector(100,me.Dir())) > PARAM::Math::PI / 2.0) {
                        // enemy behind me, then lower its weight
                        enemy2proj /= 6;
                        enemy2step /= 6;
                    }


                    // method 1: use maximum distance
                    // score = fmax(score, enemy2proj + enemy2step/*  + enemy2me + target2step */);

                    // method 2: use sum of distance
                    score += enemy2proj + enemy2step;

                    // for debug
                    enemy2projscore += enemy2proj;
                    enemy2stepscore += enemy2step;

                }
            }
            score /= (enemyNumVec.size() + 1);
            enemy2projscore /= (enemyNumVec.size() + 1);
            enemy2stepscore /= (enemyNumVec.size() + 1);

            // double target2step = (3000 - (passTarget-step_pos).mod()) * 0.15;
            double target2step = (-fabs(Utils::Normalize(me2target.dir() - step_dir))) * 700;
            double beta = Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - (step_pos - me.RawPos()).dir());
            double dirDiff = (-fabs(Utils::Normalize(step_dir - me.Dir()+beta/2))) * (3000 - me2ball.mod()) * 0.15;

            score += target2step + dirDiff;

            // out of legal area
            if(Utils::InTheirPenaltyArea(step_pos, 80) ||
                Utils::InOurPenaltyArea(step_pos, 80) ||
                !Utils::IsInField(step_pos, 80)
            ) {
                score = -9999;
            }

            // for debug
            target2stepscore = target2step;
            dirDiffScore = dirDiff;

            // select the pos with highest score
            if(score > bestScore) {
                bestStepPos = step_pos;
                bestScore = score;
            }


            if(verbose) {
                GDebugEngine::Instance()->gui_debug_x(step_pos, COLOR_WHITE);
                GDebugEngine::Instance()->gui_debug_msg(step_pos,QString("%1").arg(int(score)).toLatin1(), COLOR_WHITE, 0, 50);
                GDebugEngine::Instance()->gui_debug_msg(step_pos+Utils::Polar2Vector(200, step_dir),QString("%1").arg(int(enemy2projscore)).toLatin1(), COLOR_YELLOW, 0, 50);
                GDebugEngine::Instance()->gui_debug_msg(step_pos+Utils::Polar2Vector(400, step_dir),QString("%1").arg(int(enemy2stepscore)).toLatin1(), COLOR_CYAN, 0, 50);
                GDebugEngine::Instance()->gui_debug_msg(step_pos+Utils::Polar2Vector(600, step_dir),QString("%1").arg(int(target2stepscore)).toLatin1(), COLOR_GREEN, 0, 50);
                GDebugEngine::Instance()->gui_debug_msg(step_pos+Utils::Polar2Vector(800, step_dir),QString("%1").arg(int(dirDiffScore)).toLatin1(), COLOR_RED, 0, 50);
            }
        }

        return bestScore;
    }
    else return -9999;
}
