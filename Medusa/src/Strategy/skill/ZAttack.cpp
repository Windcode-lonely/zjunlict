#include "ZAttack.h"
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
namespace {
    const int verbose = true;
    double deltaTime = -1.0;//0.0;
    enum class TaskMode{
        ZGET,
        ZPASS,
        ZBREAK,
        ZCIRCLE_PASS,
        ZBLOCKING,
        ZMARKING,
        ZSELFPASS,
        ZCLEAR,
        ZCHASE,
        NO_TASK
    };
    auto taskMode = TaskMode::NO_TASK;
    auto lastTaskMode = TaskMode::NO_TASK;
    const double DEBUG_TEXT_MOD = -50*10;
    const double DEBUG_TEXT_DIR = -PARAM::Math::PI/2.5;
    double FRICTION = 135;
    const int maxFrared = 100;
    double IGNORE_CLOSE_ENEMY_DIST = 1000;
    bool ws_verbose = false;
    bool ws_debug = false;
    bool Aggressive_Mode = false;
    int SELFPASS_MODE;
    double SELFPASS_Q_THREAD = -2100;
    double shoot_limit = 0;
    double CHASE_DIR = 45;
    double DRIBBLE_DIST;
    int lastVec = -1;
    // bool selfPassTouch_debug = false;//wzf
    // bool ZSelfPass_ZGet = false;
    // const double SELFPASS_POS_LIMIT = 20000;
    // const double START_SP_LIMIT = 500;
}

CZAttack::CZAttack() : fraredOn(0) {
    bool IS_SIMULATION;
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    if (IS_SIMULATION)
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);

    ZSS::ZParamManager::instance()->loadParam(IGNORE_CLOSE_ENEMY_DIST,"Messi/IGNORE_CLOSE_ENEMY_DIST",700);
    keep_theirBall = 0;
    miniSelfPassPos.fill(9999, 9999);
    CrossOverPos = CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-500, 0);
    ZSS::ZParamManager::instance()->loadParam(SELFPASS_MODE, "Messi/SELFPASS_MODE", 0);
    ZSS::ZParamManager::instance()->loadParam(shoot_limit, "Shoot/FlatKickMax", 6300);
    ZSS::ZParamManager::instance()->loadParam(CHASE_DIR, "Messi/CHASE_DIR", 45);
    ZSS::ZParamManager::instance()->loadParam(DRIBBLE_DIST,"ZBreak/DRIBBLE_DIST",70*10);
}

void CZAttack::plan(const CVisionModule* pVision) {
    /******** get infomation for lua and vision *******/
    const auto& ball = pVision->ball();
    const CGeoPoint passTarget = task().player.pos;
    const CGeoPoint waitPos(task().player.kickpower, task().player.chipkickpower);
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
    const auto& enemy = pVision->theirPlayer(bestEnemyNum);
    double power = task().player.rotdir;
    const int kick_flag = task().player.kick_flag;
    const int flag = PlayerStatus::ALLOW_DSS;
    // 传球精度控制,-1表示使用默认精度
    double precision = task().player.kickprecision > 0 ? task().player.kickprecision : -1;
    /******** get important variable *******/
    CGeoPoint ourGoal = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, 0);
    CVector me2ball = ball.Pos() - me.Pos();
    CVector me2enemy = enemy.Pos() - me.Pos();
    CVector enemy2ball = ball.Pos() - enemy.Pos();
    CVector enemy2ourGoal = ourGoal - enemy.Pos();

    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    if(frared) fraredOn = fraredOn > maxFrared ? maxFrared : fraredOn + 1;
    else fraredOn = 0;

    // set selfpass message
    ZCUDAModule::instance()->setNeymar(robotNum);
    CrossOverPos = FinalSelfPassPos(pVision);
    ZCUDAModule::instance()->setNeymarPos(CrossOverPos);

    CGeoPoint GoalPos(PARAM::Field::PITCH_LENGTH/2.0,0);
    double maxPassQ = 0, maxShootQ = 0, maxQ = 0;

    // ZSelfPass_ZGet = false;//wzf    标志位，用于区分正常的zget
//    auto interPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);

    /*********** task *************/
//    TaskT getballTask(task());

    /********  judge task mode ************/
//    auto ourTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
    auto theirTime = ZSkillUtils::instance()->getTheirInterTime(bestEnemyNum);
    string ballStatus = ZSkillUtils::instance()->getBallStatus();
    bool _ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");
    bool _theirBall = (ballStatus == "Their" || ballStatus == "TheirHolding");
    bool shootGoal = Utils::InTheirPenaltyArea(passTarget, 0);
//    bool enemyDribble = enemy2ball.mod() < PARAM::Vehicle::V2::PLAYER_SIZE + 5.0;
    bool enemyDribble = enemy2ball.mod() < PARAM::Vehicle::V2::PLAYER_SIZE * 2;
    // CGeoPoint shoot_target(PARAM::Field::PITCH_LENGTH/2,0);
    // bool canShootGoal = ShootModule::Instance()->generateBestTarget(pVision,shoot_target,ball.Pos());
    // bool canShootGoal = ball.valid() ? ShootModule::Instance()->canShoot(pVision,ball.Pos());
//    bool canShootGoal = ball.Valid() ? ShootModule::Instance()->canShoot(pVision,ball.Pos()) : ShootModule::Instance()->canShoot(pVision,me.Pos());//zak change
    bool canShootGoal = ShootModule::Instance()->canShoot();
    bool needkick = kick_flag & PlayerStatus::KICK;
    bool needchip = kick_flag & PlayerStatus::CHIP;
    bool forcekick = kick_flag & PlayerStatus::FORCE_KICK;
    bool blocked = teammateBlock(pVision, me.Pos(), passTarget, 300);
    bool needClearance = Utils::InOurPenaltyArea(me.Pos(), 5 * PARAM::Vehicle::V2::PLAYER_SIZE) && fraredOn > 5 && blocked;
    bool ZSelfPass_ZBreak = false;
    bool MINI_SELFPASS = false;
    CGeoPoint selfPass_nextPos = ZCUDAModule::instance()->getBestSelfPass();
    double dirDiff = fabs(Utils::Normalize(me.Dir() - (passTarget - me.Pos()).dir())); 
    static CGeoPoint clearStartPos = me.Pos();
    if(fraredOn == 0) clearStartPos = me.Pos();
    // int threatEnemy = -1;
    // if(!frared) threatEnemy = needBlockEnemy(pVision, robotNum);
    // static CGeoPoint selfPass_startPos = selfPass_nextPos;//wzf
    // static bool SPPos_Stable = false;
    // static int state_cnt = 0;
    // if(selfPassTouch_debug) 
    // {
    //     GDebugEngine::Instance()->gui_debug_msg(selfPass_startPos,"selfPass_startPos");
    //     GDebugEngine::Instance()->gui_debug_x(selfPass_startPos);
    //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3000),QString("StateCnt:%1").arg(state_cnt).toLatin1());
    // }
    // if(me2ball.mod() >= START_SP_LIMIT)
    // {
    //     selfPass_startPos = selfPass_nextPos;//当球靠近到一定程度时，将selfPass_startPos锁住不再变更 wzf
    //     if(me2ball.mod() <= 2000)//当球靠近到一定程度时，开始判断selfPass_nextPos是否稳定
    //     {
    //         SPPos_Stable = SPPosStabilityCheck(selfPass_nextPos);
    //         if(selfPassTouch_debug)
    //         {
    //             if(SPPos_Stable == true) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3200),"SPPos_Stable");
    //             else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3200),"SPPos not Stable");
    //         }
    //     }
    // }
    // double me2BestPoint = (me.Pos() - selfPass_startPos).mod();//wzf
//    bool hasShoot = BallStatus::Instance()->IsBallKickedOut(robotNum);

    // our ball
//    bool use_zpass = (me.X() > 350*10 && fabs(me.Y()) < 220*10) && !canShootGoal;
    if (ws_debug)
    {
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6000,0),QString("selfpass_score:%1").arg(Q_decide()).toLatin1());
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,0),QString("ourtime:%1").arg(ourTime).toLatin1());
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,200),QString("theirTime:%1").arg(theirTime).toLatin1());
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,400),QString("closeOffsetTime:%1").arg(closeOffsetTime(pVision, robotNum, bestEnemyNum)).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,600),  QString("me2bestenemy_dist: %1").arg(me.RawPos().dist(enemy.Pos())).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,800),  QString("bestEnemyNum: %1").arg(bestEnemyNum).toLatin1());
    }
    if (/*ourTime + closeOffsetTime(pVision, robotNum, bestEnemyNum) < theirTime*/!_theirBall || fraredOn > 10){
        //ws
        keep_theirBall = 0;
        maxPassQ = max(ZCUDAModule::instance()->getBestFlatPassQ(), ZCUDAModule::instance()->getBestChipPassQ());
        maxShootQ = max(ZCUDAModule::instance()->getBestFlatShootQ(), ZCUDAModule::instance()->getBestChipShootQ());
        maxQ = max(maxPassQ, maxShootQ);
        double selfPass_nextQ = ZCUDAModule::instance()->getBestSelfPassQ();
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "OurBall", COLOR_ORANGE);
        if (ws_verbose)
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,2100), QString("selfpassBestPos(%1, %2)").arg(selfPass_nextPos.x()).arg(selfPass_nextPos.y()).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1900), QString("selfpassBestQ: %1").arg(selfPass_nextQ).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1700), QString("maxQ: %1").arg(maxQ).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1500), QString("maxPassQ: %1").arg(maxPassQ).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1300), QString("maxShootQ: %1").arg(maxShootQ).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1100), QString("shootGoal: %1").arg(shootGoal).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,900), QString("needkick: %1").arg(needkick).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,700), QString("canShootGoal: %1").arg(canShootGoal).toLatin1());
        }
        // shoot goal
        if (shootGoal && (needkick || forcekick) && frared){ //!!!
            power = shoot_limit;
            // can shoot goal
            bool inTheirPenalty = Utils::InTheirPenaltyArea(me.Pos(), 1000);
            if (canShootGoal || !inTheirPenalty){
                if (ws_verbose) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,1100), "shoooooooooooooot_zget");
                //zget
                taskMode = TaskMode::ZGET;
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Shoot", COLOR_ORANGE);
            }
            // cannot shoot goal
            else{
//                if((passTarget - me.Pos()).mod() < 900) taskMode = TaskMode::ZGET;
                //zpass new
//                if (use_zpass) {
//                    taskMode = TaskMode::ZPASS;
//                }
//                else {
                taskMode = TaskMode::ZBREAK;
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Prepare Shoot", COLOR_PURPLE);
//                }
            }
        }
        // pass ball
        else{        
            bool ForceSelfPass = pVision->getValidNum() <= 1 || SELFPASS_MODE == 1;
            StopSelfPass = false;
            static bool chooseSelfPass = false;
            if(selfPass_nextQ > maxQ + 5)
                chooseSelfPass = true;
            else if(selfPass_nextQ < maxQ - 5)
                chooseSelfPass = false;
            if(ForceSelfPass)
                chooseSelfPass = true;
            if(!SELFPASS_MODE)
                chooseSelfPass = false;
                
            //zak add: wait for shoot
            if(shootGoal && (needkick || forcekick)){
                power = shoot_limit*0.95;
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Wait for Shoot", COLOR_WHITE);
                const double chaseDir = me2ball.dir();
                const double ballVelDir = ball.Vel().dir();
                const double targetDir = (ShootModule::Instance()->getBestTarget() - ball.Pos()).dir();
                const double chaseAngle = lastTaskMode == TaskMode::ZCHASE ? (CHASE_DIR + 5) * PARAM::Math::PI / 180 : CHASE_DIR * PARAM::Math::PI / 180; 
                if(fabs(Utils::Normalize(ballVelDir - targetDir)) < chaseAngle && fabs(Utils::Normalize(chaseDir - ballVelDir)) < chaseAngle
                        && fabs(Utils::Normalize(chaseDir - targetDir)) < chaseAngle && (lastTaskMode == TaskMode::ZCHASE || ball.Pos().dist(me.Pos()) > 1000))
                    taskMode = TaskMode::ZCHASE;
                else
                    taskMode = theirTime < 0.50 ? TaskMode::ZBREAK : TaskMode::ZGET;
            }
            // zak add: clear
            else if(needClearance){
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Clearance", COLOR_GRAY);
                taskMode = TaskMode::ZCLEAR;
            }
            else if (!chooseSelfPass || MessiDecisionNew::Instance()->getLeaderPos().dist(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2,0)) < PARAM::Field::PITCH_WIDTH / 4 /* || SelfPass_score_check*/)
            {
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Pass", COLOR_CYAN);
                // flag_shift = theirTime < 0.50 ? true : false;
                ZSelfPass_ZBreak = false;
                // taskMode = theirTime < 0.50 ? TaskMode::ZBREAK : TaskMode::ZGET;
                taskMode = TaskMode::ZBREAK;
            }
            else
            {              
                // flag_shift = 1;
//                bool canSelfPass = canSelfPassCheck(pVision, selfPass_nextPos, selfPass_nextQ);
                bool canSelfPass = canSelfPassCheckV2(pVision);
                // if(me2ball.dir() >= START_SP_LIMIT) selfPass_startPos = selfPass_nextPos;
                // bool canInterTouch = canInterTouchCheck(pVision, selfPass_startPos);
                // if(selfPassTouch_debug)
                // {
                //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-2000),QString("canInterTouch:%1").arg(canInterTouch).toLatin1());
                //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-1000),QString("canSelfPass:%1").arg(canSelfPass).toLatin1());
                //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-3000),QString("me2ball:%1").arg(me2ball.mod()).toLatin1());
                //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-4000),QString("ball.Vel().mod():%1").arg(ball.Vel().mod()).toLatin1());
                // }

                if(canSelfPass && frared)
                {
                    if (verbose){
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100), QString("ZGET -> ZSELFPASS").toLatin1());
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "SELFPASS!!!", COLOR_BLUE);
                    }
                    ZSelfPass_ZBreak = true;
                    taskMode = TaskMode::ZSELFPASS;
                }
                // else if(canInterTouch && me2BestPoint < SELFPASS_POS_LIMIT && SPPos_Stable && !(lastTaskMode != TaskMode::ZGET && me2ball.mod() < 300))
                // {
                //     ZSelfPass_ZGet = true;
                //     taskMode = TaskMode::ZGET;
                // }
                else
                {
                    // if(selfPassTouch_debug)
                    // {
                    //     if(me2BestPoint < SELFPASS_POS_LIMIT) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3800),QString("SP too far not enter").toLatin1());
                    //     if(!SPPos_Stable) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3600),QString("SP not Stable not enter").toLatin1());
                    //     if(lastTaskMode != TaskMode::ZGET && me2ball.mod() < 300) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3600),QString("ball too close not enter").toLatin1());
                    // }
                    ZSelfPass_ZBreak = true;
                    if (verbose) {
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100), QString("ZGET -> ZSELFPASS -> ZBREAK").toLatin1());
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Prepare SelfPass", COLOR_YELLOW);
                    }
                    taskMode = TaskMode::ZBREAK;
                }
            }
            CGeoPoint mini_nextPos(9999,9999);
            if (judgeMiniSelfPass(pVision))
            {
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,-100), QString("MINI_SELFPASS").toLatin1());
                taskMode = TaskMode::ZSELFPASS;
                MINI_SELFPASS = true;
            }
        }
        if(taskMode == TaskMode::ZGET && !Utils::InTheirPenaltyArea(me.Pos(), 15*PARAM::Vehicle::V2::PLAYER_SIZE)){
            static const double minBreakDist = 1000;
            std::vector<int> enemyNumVec;
            if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), minBreakDist, enemyNumVec, 0)) {
                for (auto enemyNum : enemyNumVec) {
                    if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
                    bool enemyInFront = fabs(Utils::Normalize((pVision->theirPlayer(enemyNum).Pos() - me.Pos()).dir() - me.Dir())) < PARAM::Math::PI/3;
                    bool enemyTooClose = pVision->theirPlayer(enemyNum).Pos().dist(me.Pos()) <= IGNORE_CLOSE_ENEMY_DIST;
                    // if(selfPassTouch_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-2200), QString("enemyInFront:%1, enemyTooClose:%2").arg(enemyInFront).arg(enemyTooClose).toLatin1());
                    if (enemyInFront && enemyTooClose){
                        if (verbose) {
                            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100), QString("ZGET -> ZBREAK").toLatin1());
                            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 400, DEBUG_TEXT_DIR), "Avoid enemy", COLOR_WHITE);
                        }
                        taskMode = TaskMode::ZBREAK;
                        // if(selfPassTouch_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400),QString("enemy not enter").toLatin1());
                        break;
                    }
                }
            }
        }
//        CGeoPoint dribblePoint = RobotSensor::Instance()->dribblePoint(robotNum);
//        if (me.RawPos().dist(dribblePoint) > 900)
//        {
//            taskMode = TaskMode::ZBREAK;
//            if(ws_debug) GDebugEngine::Instance()->gui_debug_msg(dribblePoint, "Almost Out of Circle");
//        }
    }
    // their ball
    else{
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "TheirBall", COLOR_ORANGE);
        keep_theirBall ++;
        bool enemyHoldBall = enemy2ball.mod() < 20*10 && fabs(Utils::Normalize(enemy.Dir() - enemy2ball.dir())) < PARAM::Math::PI/4;
        bool enemyFaceGoal = fabs(Utils::Normalize(enemy2ourGoal.dir() - enemy.Dir())) < PARAM::Math::PI/2;
//        if(ourTime - theirTime > -0.2){
//            taskMode = TaskMode::ZBREAK;
//        }
//        else {
//            taskMode = TaskMode::ZMARKING;
//        }
//        if(enemyHoldBall && enemyFaceGoal && me2ball.mod() - enemy2ball.mod() > 2 * PARAM::Vehicle::V2::PLAYER_SIZE){
//            taskMode = TaskMode::ZBLOCKING;
//        }
//        else{
//            taskMode = TaskMode::ZBREAK;
//        }
//        }
        taskMode = TaskMode::ZGET;
    }
    if(ws_debug)
    {
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-200), QString("pVision->getCycle():%1").arg(pVision->getCycle()).toLatin1());
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-400), QString("SelfPass_firstCycle:%1").arg(SelfPass_firstCycle).toLatin1());
    }
    if(frared){
//        if (lastTaskMode == TaskMode::ZPASS && shootGoal) {
//            taskMode = TaskMode::ZPASS;
//        }
        if (lastTaskMode == TaskMode::ZCLEAR && !needClearance){
            if(precision == -1 ? dirDiff < PARAM::Math::PI/30 : dirDiff < precision){
                if(needchip) KickStatus::Instance()->setChipKick(robotNum, power);
                else if(needkick) KickStatus::Instance()->setKick(robotNum, power);
            }
            else{
                taskMode = TaskMode::ZBREAK;
            }
        }
        if (lastTaskMode == TaskMode::ZBREAK && !ZSelfPass_ZBreak && !MINI_SELFPASS && !needClearance) {
            if (verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 600, DEBUG_TEXT_DIR), "Keep Zbreak", COLOR_BLACK);
            taskMode = TaskMode::ZBREAK;
        }
        //!!!
        if (lastTaskMode == TaskMode::ZSELFPASS && pVision->getCycle()-SelfPass_firstCycle < 40 && !StopSelfPass){
            if (verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 600, DEBUG_TEXT_DIR), "Keep SelfPass", COLOR_BLACK);
            taskMode = TaskMode::ZSELFPASS;
        }
        else if(lastTaskMode == TaskMode::ZSELFPASS && StopSelfPass && verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 600, DEBUG_TEXT_DIR), "DANGER!!!");
        else if(StopSelfPass && ws_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3200),"tootootooDangerous");
        if(lastTaskMode == TaskMode::ZCHASE && shootGoal && needkick)
            taskMode = TaskMode::ZCHASE;
    }
    else //no frared
    {
        if(!canShootGoal){
            if (Aggressive_Mode)
            {
                if (lastTaskMode == TaskMode::ZSELFPASS && keep_theirBall <= 15 && robotNum == lastVec) taskMode = TaskMode::ZSELFPASS;
            }
            else if (lastTaskMode == TaskMode::ZSELFPASS && keep_theirBall <= 5 && robotNum == lastVec)
            {
                taskMode = TaskMode::ZSELFPASS;
            }
        }
        // if(threatEnemy != -1)
        //     taskMode = TaskMode::ZBLOCKING;
    }

//    if((passTarget - me.Pos()).mod() < 900) taskMode = TaskMode::ZGET;
    // lastTaskMode = taskMode;
//    taskMode = TaskMode::ZBLOCKING;
    /************ set sub-task *************/

    if (taskMode == TaskMode::ZGET){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZGET", COLOR_RED);
        // if(shootGoal) power = shoot_limit;
        // if(ZSelfPass_ZGet) //wzf
        // {
        //     // power = 630*10; // for test
        //     static bool hasEntered = false;
        //     if(hasEntered == false)
        //     {
        //         state_cnt++;
        //         hasEntered = true;
        //     }
        //     else if(lastTaskMode != TaskMode::ZGET) hasEntered = false;
        //     power = 255*10 + me2BestPoint * 150 / SELFPASS_POS_LIMIT; // me2BestPoint暂设封顶4000，映射到射球力度封顶2700
        //     if(selfPassTouch_debug)
        //     {
        //         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-2400),"The ZSelfPass_ZGet mode was entered.");
        //         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-2800),QString("power:%1").arg(power).toLatin1());
        //         // GDebugEngine::Instance()->gui_debug_msg(selfPass_startPos, "selfPass_startPos",COLOR_WHITE);
        //         GDebugEngine::Instance()->gui_debug_x(selfPass_startPos, COLOR_WHITE);
        //     }
        //     setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, selfPass_startPos, waitPos, power, precision));
        //     MessiDecision::Instance()->fixedReceiver(true);
        // }
        // else setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, passTarget, waitPos, power, precision));
        setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, passTarget, waitPos, power, precision));
    }
    // if (taskMode == TaskMode::ZPASS){
    //     if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZPASS", COLOR_RED);
    //     setSubTask(PlayerRole::makeItZPass(robotNum, passTarget, power, kick_flag, precision));
    // }
    if (taskMode == TaskMode::ZBREAK) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZBREAK", COLOR_RED);
        // ZSelfPass_ZBreak = flag_shift;
        if (!ZSelfPass_ZBreak) setSubTask(PlayerRole::makeItZBreak(robotNum, passTarget, power, kick_flag, precision));
        else
        {
            setSubTask(PlayerRole::makeItZBreak(robotNum, selfPass_nextPos, power, 0, precision));
            // MessiDecisionNew::Instance()->fixedReceiver(true);
        }
    }
    if (taskMode == TaskMode::ZSELFPASS) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZSELFPASS", COLOR_RED);
        if (SelfPass_firstCycle == 0) SelfPass_firstCycle = pVision->getCycle();
        if (MINI_SELFPASS) setSubTask(PlayerRole::makeItChaseBall(robotNum, miniSelfPassPos, me.Dir()));
        else
        {
            double selfpass_angle = (GoalPos-CrossOverPos).dir();
            setSubTask(PlayerRole::makeItSelfPass(robotNum, CrossOverPos, selfpass_angle, /*precision*/ 0));
        }
        // MessiDecisionNew::Instance()->fixedReceiver(true);
    }
    else SelfPass_firstCycle = 0;

    // if (taskMode != TaskMode::ZSELFPASS && !ZSelfPass_ZBreak && !ZSelfPass_ZGet)
    if (taskMode != TaskMode::ZSELFPASS && !ZSelfPass_ZBreak && !(RobotSensor::Instance()->IsKickerOn(MessiDecisionNew::Instance()->getLeaderNum()) > 0))
    {
        // MessiDecisionNew::Instance()->fixedReceiver(false);
    }

    // if (taskMode == TaskMode::ZBLOCKING){
    //     if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZBLOCKING", COLOR_RED);
    //     CGeoRectangle penalty(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2),
    //                           CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH, -PARAM::Field::PENALTY_AREA_WIDTH/2));
    //     CGeoLine me2target(me.Pos(), pVision->theirPlayer(threatEnemy).Pos());
    //     CGeoLineRectangleIntersection intersection(me2target, penalty);
    //     if(intersection.intersectant())
    //         setSubTask(PlayerRole::makeItGoto(robotNum, pVision->theirPlayer(threatEnemy).Pos(), me2ball.dir(), PlayerStatus::MIN_DSS));
    //     setSubTask(PlayerRole::makeItSimpleGoto(robotNum, pVision->theirPlayer(threatEnemy).Pos(), me2ball.dir(), 0));
    //     // double blockingDist = 20*10;//PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + PARAM::Vehicle::V2::PLAYER_SIZE;
    //     // double rotDir = enemy.RotVel() > 0 ? 1.0 : -1.0;
    //     // auto blockingPoint = enemy.Pos() + Utils::Polar2Vector(blockingDist, enemy2ourGoal.dir());
    //     // auto blockingVel = enemy.Vel() + Utils::Polar2Vector(enemy.RotVel()*blockingDist , enemy.Dir() + rotDir*PARAM::Math::PI/2);
    //     // if (me2enemy.mod() < 90*10)
    //     //     setSubTask(PlayerRole::makeItGoto(robotNum, blockingPoint, me2enemy.dir(), blockingVel, 0, flag));
    //     // else
    //     //     setSubTask(PlayerRole::makeItGoto(robotNum, blockingPoint, me2enemy.dir(), blockingVel, 0, flag));
    // }
    // if (taskMode == TaskMode::ZCIRCLE_PASS){
    //     if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZCIRCLE_PASS", COLOR_RED);
    //     setSubTask(PlayerRole::makeItZCirclePass(robotNum, passTarget, power, kick_flag));
    // }
    if (taskMode == TaskMode::ZMARKING){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZMARKING", COLOR_RED);

        CGeoSegment shootLine = CGeoSegment(enemy.Pos(), enemy.Pos()+Utils::Polar2Vector(1500*10, enemy.Dir()));
        CGeoPoint foot = shootLine.projection(me.Pos());
        bool intersectant = shootLine.IsPointOnLineOnSegment(foot);

        CGeoPoint gotoPoint = ball.Pos();
        if(intersectant){
            CGeoPoint interPoint = CGeoPoint(-9999*10, -999*10);
            double interceptTime = 9999;
            ZSkillUtils::instance()->predictedInterTimeV2(Utils::Polar2Vector(500*10, enemy.Dir()), enemy.Pos(), me, interPoint, interceptTime, 0);
            auto enemy2interPoint = interPoint - enemy.Pos();
            gotoPoint = interPoint;
            if((enemy.Pos()-foot).mod() < enemy2interPoint.mod()) gotoPoint = foot;
            if((foot-me.Pos()).mod() < 30*10) gotoPoint = ball.Pos();
            if(!Utils::IsInField(gotoPoint, 9*10)) gotoPoint = ball.Pos();
            if(Utils::InTheirPenaltyArea(gotoPoint, 32*10)) gotoPoint = Utils::MakeOutOfTheirPenaltyArea(gotoPoint, 32*10);
//            GDebugEngine::Instance()->gui_debug_arc(interPoint, 10, 0.0f, 360.0f, COLOR_ORANGE);
//            GDebugEngine::Instance()->gui_debug_line(me.Pos(), foot, COLOR_YELLOW);
//            GDebugEngine::Instance()->gui_debug_line(enemy.Pos(), enemy.Pos()+Utils::Polar2Vector(1500, enemy.Dir()), COLOR_RED);
        }
        setSubTask(PlayerRole::makeItGoto(robotNum, gotoPoint, me2ball.dir(), flag));
    }
    if (taskMode == TaskMode::ZCLEAR){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZCLEAR", COLOR_RED);
        CVector offset = me.Pos().x() > -PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH ? CVector(800,0) : me.Pos().y() > 0 ? CVector(0, 800) : CVector(0, -800);
        if((me.Pos() - clearStartPos).mod() > 800) offset = CVector(0,0);
        setSubTask(PlayerRole::makeItGoto(robotNum, me.RawPos()+offset, (passTarget - me.Pos()).dir()));
    }
    if (taskMode == TaskMode::ZCHASE){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZCHASE", COLOR_ORANGE);
        TaskT chaseTask;
        chaseTask.executor = robotNum;
        chaseTask.player.pos = passTarget;
        chaseTask.player.kickpower = power;
        chaseTask.player.kick_flag = kick_flag;
        chaseTask.player.motion_mode = PlayerStatus::MotionMode::CHASE_BALL;
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(chaseTask));
    }
    lastTaskMode = taskMode;//wzf   把lastTaskMode移到这里了
    lastVec = robotNum;
    // force dribble -- mark
    DribbleStatus::Instance()->setDribbleCommand(robotNum, 3);
    /************** end ****************/
    _lastCycle = pVision->getCycle();
    return CStatedTask::plan(pVision);
}

double CZAttack::PosSafeDist(const CVisionModule* pVision, CGeoPoint& candidate)
{
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    static const double minDist = 2000;
    double safeDist = 1e4;
    std::vector<int> enemyNumVec;
    if (WorldModel::Instance()->getEnemyAmountInArea(candidate, minDist, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            auto& enemy = pVision->theirPlayer(enemyNum);
            double theta = (candidate-me.RawPos()).theta(enemy.Pos()-candidate);
            double dis = (candidate.dist(enemy.Pos()) + 1e-4)/(fabs(sin(theta)) + 1e-4);
            if (safeDist > dis) safeDist = dis;
        }
    }
    return safeDist;
}

CGeoPoint CZAttack::FinalSelfPassPos(const CVisionModule* pVision)
{
    double buffer = 200;
    CGeoPoint LeftPenalty(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-buffer, PARAM::Field::PENALTY_AREA_WIDTH/2.0+buffer);
    CGeoPoint MiddlePenalty(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-buffer, 0);
    CGeoPoint RightPenalty(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-buffer, -PARAM::Field::PENALTY_AREA_WIDTH/2.0-buffer);
    double leftDist = PosSafeDist(pVision, LeftPenalty);
    double middleDist = PosSafeDist(pVision, MiddlePenalty);
    double rightDist = PosSafeDist(pVision, RightPenalty);
    CGeoPoint finalPos = MiddlePenalty;
    double finalSafeDist = middleDist;
    if (leftDist > finalSafeDist)
    {
        finalPos = LeftPenalty;
        finalSafeDist = leftDist;
    }
    if (rightDist > finalSafeDist)
    {
        finalPos = RightPenalty;
        finalSafeDist = rightDist;
    }
    return finalPos;
}

double CZAttack::me2interTimeCal(const CVisionModule* pVision, CGeoPoint interPos)
{
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    CVector me2inter = (interPos-me.RawPos()).unit();
    //rotateTimeCal
    double angle_dist = me2inter.theta(meDir);
    double aw_real, time_acc, time_dec, time_flat, rotateTime=0;
    if (fabs(angle_dist) > 0.2)
    {
        double acc_factor = 2.5, wmax = 10, dot_vw = 40;
        compute_motion_1d(-angle_dist, me.RotVel(), 0, dot_vw, dot_vw, wmax, acc_factor, acc_factor, 1.0, aw_real, rotateTime, time_acc, time_dec, time_flat, ROTATE);
    }

    //lineTimeCal
    double v0 = me.Vel()*me2inter;
    double max_acc = 3000, vmax = 4000, lineTime = 0;
    double line_dist = me.RawPos().dist(interPos);
    double accDist = (vmax*vmax-v0*v0)/(2*max_acc);
    if (line_dist < accDist)
        lineTime = (sqrt(v0*v0+2*max_acc*line_dist)-fabs(v0))/max_acc;
    else
        lineTime = (vmax-fabs(v0))/max_acc + (line_dist-accDist)/vmax;
    if (v0 < 0)
        lineTime += 2*fabs(v0)/max_acc;
    return rotateTime+lineTime;
}
double CZAttack::enemy2interTimeCal(CGeoPoint enemyPos, CVector enemyVel, CGeoPoint interPos)
{
    double v = enemyVel*(interPos-enemyPos).unit();
    if (v <= 0) return 9999;
    else return enemyPos.dist(interPos)/v;
}

bool CZAttack::canSelfPassCheck(const CVisionModule* pVision, CGeoPoint selfPass_nextPos, double selfPass_nextQ)
{
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    const auto& ball = pVision->ball();
    if (ws_verbose) GDebugEngine::Instance()->gui_debug_line(me.RawPos(), selfPass_nextPos);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    bool Free_Rotate = true;
    bool canSelfPass = true;
    static const double minBreakDist = 2000;
    const double enemy_close_thread = 500;
    double meResponseTime = 0.2;
    std::vector<int> enemyNumVec;
    if(ws_debug)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-600), QString("vw: %1").arg(me.RotVel()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-700), QString("imu_vw: %1").arg(me.ImuRotateVel()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-800), QString("vx: %1").arg(me.Vel().rotate(-me.Dir()).x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1000), QString("vy: %1").arg(me.Vel().rotate(-me.Dir()).y()).toLatin1());
    }

    if (selfPass_nextQ < SELFPASS_Q_THREAD)
    {
        if (ws_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2000),"Q<-420");
        StopSelfPass = true;
        canSelfPass = false;
    }

    if (WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), minBreakDist, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
            auto& enemy = pVision->theirPlayer(enemyNum);

            //judge enemyTooClose and InFront
            double enemyAlpha = (enemy.Pos() - me.RawPos()).theta(selfPass_nextPos - me.RawPos());
//            if (enemy.Pos().dist(me.RawPos()) < enemy_close_thread && fabs(enemyAlpha) < PARAM::Math::PI/2)
//            {
//                if (ws_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2400),"enemy InFrontOf nextPos");
//                canSelfPass = false;
//            }

            if (enemy.Pos().dist(me.RawPos()) < 1500 && fabs(enemyAlpha) < 3*PARAM::Math::PI/5) Free_Rotate = false;
            else if(ws_debug){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1200), QString("enemyNum: %1").arg(enemyNum).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1400), QString("enemydist: %1").arg(enemy.Pos().dist(me.RawPos())).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1600), QString("enemyAlpha: %1").arg(enemyAlpha).toLatin1());
            }

            //judge enemyInFront
            double enemyTheta = (enemy.Pos() - me.RawPos()).theta(meDir);
            if (me.RawPos().dist(enemy.Pos()) < 400 && fabs(enemyTheta) < PARAM::Math::PI/3) StopSelfPass = true;
            double enemyTowardsBall_v = enemy.Vel()*(ball.Pos()-enemy.Pos()).unit();
            bool enemyInFront = /*fabs(enemyTheta) < PARAM::Math::PI/4 || */fabs(enemyAlpha) < PARAM::Math::PI/3;
            enemyInFront = enemyTowardsBall_v>500 ? enemyInFront : me.RawPos().dist(enemy.Pos())<1000 && enemyInFront;

            //judge enemyTowardsMeenemy_infront_thread
            bool enemyTowardsMe = false;
            if (enemy.Vel().mod() < 100) enemyTowardsMe = false;
            else
            {
                CVector me2nextVec = (selfPass_nextPos-me.RawPos()).unit()*600;
                CGeoPoint extensionPos(me.RawPos().x()+me2nextVec.x(), me.RawPos().y()+me2nextVec.y());
                CGeoSegment me2nextSeg(me.RawPos(), extensionPos);
                CGeoSegment enemySeg(enemy.Pos(), enemy.Pos()+enemy.Vel());
                if (me2nextSeg.IsSegmentsIntersect(enemySeg))
                {
                    CGeoPoint intersectPos = me2nextSeg.Intersection(enemySeg);
                    double me2interTime = me2interTimeCal(pVision, intersectPos);
                    double enemy2interTime = enemy2interTimeCal(enemy.Pos(), enemy.Vel(), intersectPos);
                    if (ws_debug)
                    {
                        GDebugEngine::Instance()->gui_debug_x(intersectPos);
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1800), QString("me2interTime: %1").arg(me2interTime).toLatin1());
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2000), QString("enemy2interTime: %1").arg(enemy2interTime).toLatin1());
                    }
                    if (me2interTime + meResponseTime < enemy2interTime) enemyTowardsMe = false;
                    else enemyTowardsMe = true;
                }
                else enemyTowardsMe = false;
            }
            if (ws_debug && enemyInFront)
            {
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2600),QString("enemy%1 InFrontOf me").arg(enemyNum).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2700),QString("enemyTheta:%1 enemyAlpha:%2").arg(enemyTheta).arg(enemyAlpha).toLatin1());
            }
            if (ws_debug && enemyTowardsMe) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2800),"enemyTowardsMe");
            if (enemyInFront || enemyTowardsMe)
            {
                canSelfPass = false;
                break;
            }
        }
    }
//    if (!Free_Rotate && fabs(me.RotVel()) > 1.0) //judge vw too big or vy too big
//    {
//        canSelfPass = false;
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3000),"vw too big");
//    }
    return canSelfPass;
}

bool CZAttack::canSelfPassCheckV2(const CVisionModule *pVision)
{
    CGeoPoint nextPos = ZCUDAModule::instance()->getBestSelfPass();
    double bestQ = ZCUDAModule::instance()->getBestSelfPassQ();
    if (bestQ < -9000)
    {
        StopSelfPass = true;
        return false;
    }
    const auto& me = pVision->ourPlayer(task().executor);
    const double enemy_close_thread = fmin(2*me.Pos().dist(nextPos), 2000);
    const double enemy_infront_thread = PARAM::Math::PI/6;
    const auto& ball = pVision->ball();
    CGeoPoint ballPos = ball.Valid()? ball.Pos() : me.RawPos()+Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, me.Dir());
    std::vector<int> enemyNumVec;
    if (WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), enemy_close_thread, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 300)) continue;
            auto& enemy = pVision->theirPlayer(enemyNum);
            double enemyInfront = (enemy.Pos() - me.RawPos()).theta(nextPos - me.RawPos());
            if (fabs(enemyInfront) < enemy_infront_thread) return false;
        }
    }
    return true;
}


double CZAttack::closeOffsetTime(const CVisionModule* pVision, int robotNum, int bestEnemyNum)
{
    const auto& ball = pVision->ball();
    const auto& me = pVision->ourPlayer(robotNum);
    const auto& enemy = pVision->theirPlayer(bestEnemyNum);
    const double closeThread = 300;
    const double veryCloseThread = 130;
    double OffsetTime = 0;
    if (me.RawPos().dist(ball.Pos()) < closeThread && enemy.RawPos().dist(ball.Pos()) > me.RawPos().dist(ball.Pos())) OffsetTime = deltaTime;
    else OffsetTime = 0;
    if (me.RawPos().dist(ball.Pos()) < veryCloseThread && enemy.RawPos().dist(ball.Pos()) > veryCloseThread) OffsetTime = deltaTime;
    return OffsetTime;
}

bool CZAttack::teammateBlock(const CVisionModule* pVision, const CGeoPoint &start, const CGeoPoint &target, const float &threshold) const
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

int CZAttack::needBlockEnemy(const CVisionModule* pVision, const int &num) const
{
    const CGeoPoint pos = pVision->ourPlayer(num).Pos();
    if(!Utils::InOurPenaltyArea(pos, 1000)) return -1;
    if(!pVision->ball().Valid() || pVision->ball().Vel().mod() < 300) return -1;
    const CGeoLine ballLine(pVision->ball().Pos(), pVision->ball().Vel().dir());
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
    {
        if(!pVision->theirPlayer(i).Valid()) continue;
        CGeoPoint enemy = pVision->theirPlayer(i).Pos();
        double enemy2Goal = (CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2,0) - enemy).dir();
        double enemyDir = pVision->theirPlayer(i).Dir();
        double dirDiff = fabs(Utils::Normalize(enemy2Goal - enemyDir));
        CGeoPoint enemyInterPos = ballLine.projection(enemy);
        if(Utils::InOurPenaltyArea(enemyInterPos, 0))
            enemyInterPos = Utils::MakeOutOfOurPenaltyArea(enemyInterPos, 100, pVision->ball().Vel().dir());
        double enemy2BallLine = enemyInterPos.dist(enemy);
        CGeoPoint meInterPos = ballLine.projection(pos);
        if(Utils::InOurPenaltyArea(meInterPos, 0))
            meInterPos = Utils::MakeOutOfOurPenaltyArea(meInterPos, 100, pVision->ball().Vel().dir());
        double me2BallLine = meInterPos.dist(pos);
        if(enemy2BallLine < 1000 && dirDiff < PARAM::Math::PI / 2 && me2BallLine > enemy2BallLine + 100 
            && Utils::InOurPenaltyArea(enemy, 1000))
        {
            return i;
        }
    }
    return -1;
}

bool CZAttack::judgeMiniSelfPass(const CVisionModule* pVision)
{
    double dribble_dist_thread = DRIBBLE_DIST + 50;
    double mini_step = 600;
    double enemy_close_thread = 2*mini_step, enemy_infront_thred = PARAM::Math::PI/3;
    bool frared = RobotSensor::Instance()->IsInfraredOn(task().executor);
    CGeoPoint dribblePoint = RobotSensor::Instance()->dribblePoint(task().executor);
    const auto& me = pVision->ourPlayer(task().executor);
    if (taskMode == TaskMode::ZSELFPASS || SELFPASS_MODE == 0 || !frared) return false;
    if (me.Pos().dist(dribblePoint) < dribble_dist_thread) return false;
    std::vector<int> enemyNumVec;
    double angleOffset = 0;
    if (fabs(me.RotVel()) > 3) angleOffset = me.RotVel() > 0 ? 0.2 : -0.2;
    double targetDir = Utils::Normalize(me.Dir()+angleOffset);
    miniSelfPassPos = me.Pos()+Utils::Polar2Vector(mini_step, targetDir);
    if (ws_debug){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3000), QString("targetDir: %1").arg(targetDir).toLatin1());
        GDebugEngine::Instance()->gui_debug_x(miniSelfPassPos, 2);
    }
    if (!Utils::IsInFieldV2(miniSelfPassPos, 500)) return false;
    if (miniSelfPassPos.dist(dribblePoint) < 1000) return false;
    if (WorldModel::Instance()->getEnemyAmountInArea(miniSelfPassPos, enemy_close_thread, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
            auto& enemy = pVision->theirPlayer(enemyNum);
            double enemyInfront = (enemy.Pos() - me.RawPos()).theta(Utils::Polar2Vector(1, me.Dir()));
            if (fabs(enemyInfront) < enemy_infront_thred) return false;
        }
    }
    return true;
}


CPlayerCommand* CZAttack::execute(const CVisionModule* pVision) {
    if (subTask()) {
        return subTask()->execute(pVision);
    }
    return nullptr;
}

// bool SPPosStabilityCheck(CGeoPoint new_pos)//检查selfPassPos是否稳定 wzf
// {
//     const int SAMPLING_TIME = 3;
//     const double COV_THRESHOLD = 3000;//协方差阈值  待调参
//     static double xyCov = 0,xyMean = 0, xMean = 0, yMean = 0;
//     static int not_stable_cnt = 0;
//     //采样n次selfPassPos，看其x,y的方差，如果方差小于一定值，则认为selfPassPos是稳定的，在此之前return false
//     static vector<CGeoPoint> selfPassPosSample;
//     if(selfPassPosSample.size() < SAMPLING_TIME)
//     {
//         CGeoPoint dummyPos(0,0);
//         for(int i=0;i<SAMPLING_TIME;i++)
//         {
//             selfPassPosSample.push_back(dummyPos);
//         }
//     }
//     if(selfPassPosSample.size() == SAMPLING_TIME)
//     {
//         //从协方差中剔除第一个元素的部分，加入new_pos的部分
//         xyMean = (xyMean * SAMPLING_TIME - selfPassPosSample[0].x() * selfPassPosSample[0].y() + new_pos.x() * new_pos.y()) / SAMPLING_TIME;
//         xMean = (xMean * SAMPLING_TIME - selfPassPosSample[0].x() + new_pos.x()) / SAMPLING_TIME;
//         yMean = (yMean * SAMPLING_TIME - selfPassPosSample[0].y() + new_pos.y()) / SAMPLING_TIME;
//         xyCov = xyMean - xMean * yMean;
//         //删去sample中的第一个元素，加入new_pos
//         selfPassPosSample.erase(selfPassPosSample.begin());
//         selfPassPosSample.push_back(new_pos);
//     }
//     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3000), QString("xyCov: %1").arg(xyCov).toLatin1());
//     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3400), QString("not_stable_cnt: %1").arg(not_stable_cnt).toLatin1());
//     if(xyCov > COV_THRESHOLD || xyCov < -COV_THRESHOLD) not_stable_cnt++;
//     else not_stable_cnt = 0;
//     if(not_stable_cnt > SAMPLING_TIME || xyCov == 0) return false;
//     else return true;
//     // if(xyCov < COV_THRESHOLD && xyCov > -COV_THRESHOLD && xyCov != 0) return true;
//     // else return false;
// }


// bool CZAttack::canInterTouchCheck(const CVisionModule* pVision,CGeoPoint selfPassPos)//wzf
// {
// const MobileVisionT& ball = pVision->ball();
//     //defs needed in getballv4
//     const int WAIT_TOUCH = 0;
//     const int STATIC = 1;
//     const int INTER_TOUCH = 2;
//     const int INTER = 3;
//     const int CHASE = 4;
//     const int RUSH = 5;
//     const int CHIP = 6;
//     const double MIN_BALL_MOVING_VEL = 70*10;
//     double TOUCH_ACCURACY = 6.0;

//     //Params needed for judgeMode in getballv4
//     const int robotNum = task().executor;
//     const PlayerVisionT& me = pVision->ourPlayer(robotNum);
//     bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
//     int fraredOn = RobotSensor::Instance()->fraredOn(robotNum);
//     int fraredOff = RobotSensor::Instance()->fraredOff(robotNum);
//     const int kick_flag = task().player.kick_flag;
//     bool rushMode = kick_flag & PlayerStatus::RUSH;
//     bool safeMode = kick_flag & PlayerStatus::SAFE;
//     static int lastGetBallMode = STATIC;
//     int getBallMode = STATIC;
//     //Params needed for normal judge in getballv4
//     CGeoPoint interPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);
//     CGeoPoint targetPoint = selfPassPos;
//     CVector interPoint2target = targetPoint - interPoint;
//     double NORMAL_TOUCH_DIR = 60.0;
//     double NORMAL_CHASE_DIR = 45.0;
//     double RUSH_BALL_DIR = 24;

//     //Do judgeMode like getballv4
//     if((kick_flag & PlayerStatus::NO_RUSH || (lastGetBallMode != INTER_TOUCH && Utils::InTheirPenaltyArea(ball.Pos(), PARAM::Vehicle::V2::PLAYER_SIZE) && Utils::InTheirPenaltyArea(me.Pos(), PARAM::Vehicle::V2::PLAYER_SIZE*6))))
//     {
//         getBallMode = STATIC;
//         lastGetBallMode = getBallMode;
//         if(selfPassTouch_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400), QString("STATIC1 not enter").toLatin1());
//         return false;
//     }
//     if(ball.Vel().mod() < MIN_BALL_MOVING_VEL /*|| (lastGetBallMode==STATIC && fraredOff < 5)*/)//球静止
//     {
//         getBallMode = rushMode ? RUSH : STATIC;
//         if(ball.Pos().dist(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos())<150 && pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Vel().mod()<500) getBallMode = STATIC;
//         if(! ball.Valid()&& (me.RawPos()-ball.RawPos()).mod()<80 && !frared){
//             getBallMode = STATIC;
//         }
//         lastGetBallMode = getBallMode;
//         if(selfPassTouch_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400), QString("ball stop not enter").toLatin1());
//         return false;
//     }
//     else
//     {
//         getBallMode = INTER;
//     }
//     //touch条件未判断
//     //chip条件未判断
//     double ballBias = fabs(Utils::Normalize(ball.Vel().dir() - interPoint2target.dir()));//球速方向和车的目标点指向接球点的方向夹角之差,即球要达到目标点要扭转的方向
//     double ballAngleDiff = fabs(Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - interPoint2target.dir()));//球的入线和出线夹角
//     double MayTouchAngle = NORMAL_TOUCH_DIR + 20;
//     double judgeInterAngle;
//     if (lastGetBallMode == INTER_TOUCH) judgeInterAngle = MayTouchAngle + 5;
//     else judgeInterAngle = MayTouchAngle;
//     if(fraredOn < 4 && ballAngleDiff < judgeInterAngle * PARAM::Math::PI / 180)
//     {
//         if((lastGetBallMode == INTER_TOUCH || lastGetBallMode == INTER) && ballAngleDiff > (NORMAL_TOUCH_DIR-10) * PARAM::Math::PI / 180){
//             if((targetPoint - ball.Pos()).mod() < 60.0)
//             {
//                 getBallMode = INTER;
//             }
//             else getBallMode = lastGetBallMode;
//         }
//         else
//         {
//             if((targetPoint - ball.Pos()).mod() < 60.0)
//             {
//                 getBallMode = INTER;
//             }
//             else
//             {
//                 getBallMode = INTER_TOUCH;
//             }
//         }
//     }
//     else if(ballBias < (NORMAL_CHASE_DIR / 180)*PARAM::Math::PI && !safeMode) { // May chase
//         getBallMode = CHASE;
//         if(selfPassTouch_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400),QString("CHASE not enter").toLatin1());
//     }
//     if(fabs(Utils::Normalize(ball.Vel().dir() - (ball.RawPos() - me.RawPos()).dir())) < RUSH_BALL_DIR *PARAM::Math::PI /180.0){
//         getBallMode = RUSH;
//         lastGetBallMode = getBallMode;
//         if(selfPassTouch_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400), QString("RUSH1 not enter").toLatin1());
//         return false;
//     }
//     if(lastGetBallMode==RUSH && (!ball.Valid() || (ball.RawPos() - me.RawPos()).mod() < 30*10)){
//         getBallMode = RUSH;
//         if(selfPassTouch_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400),QString("RUSH2 not enter").toLatin1());
//     }
//     lastGetBallMode = getBallMode;
//     //一些几何判断
//     CGeoPoint theirGoal = CGeoPoint(PARAM::Field::PITCH_LENGTH/2, 0);
//     double SP2theirGoalDir = (theirGoal - selfPassPos).dir();
//     double me2SPDir = (selfPassPos - me.Pos()).dir();
//     double AngDif = SP2theirGoalDir - me2SPDir;
//     const double ANGDIF_LIMIT = 1.6;
//     GDebugEngine::Instance()->gui_debug_line(me.Pos(), selfPassPos, COLOR_BLUE);
//     GDebugEngine::Instance()->gui_debug_line(selfPassPos, theirGoal, COLOR_WHITE);

//     //对敌方的判断
//     std::vector<int> enemyNumVec;
//     const double CloserJudgeAng = PARAM::Math::PI / 10;
//     const double CloserJudgeDist = 700;
//     const double MediumJudgeAng = PARAM::Math::PI / 7;
//     const double MediumJudgeDist = 1400;
//     const double FarJudgeAng = PARAM::Math::PI / 24;//对远处敌人的判断  未使用
//     const double FarJudgeDist = 2500;

//     if(selfPassTouch_debug)
//     {
//         GDebugEngine::Instance()->gui_debug_line(me.Pos(),me.Pos()+Utils::Polar2Vector(CloserJudgeDist, me.Dir()-CloserJudgeAng));
//         GDebugEngine::Instance()->gui_debug_line(me.Pos(),me.Pos()+Utils::Polar2Vector(CloserJudgeDist, me.Dir()+CloserJudgeAng));
//         GDebugEngine::Instance()->gui_debug_line(me.Pos()+Utils::Polar2Vector(CloserJudgeDist, me.Dir()+MediumJudgeAng),me.Pos()+Utils::Polar2Vector(MediumJudgeDist, me.Dir()+MediumJudgeAng));
//         GDebugEngine::Instance()->gui_debug_line(me.Pos()+Utils::Polar2Vector(CloserJudgeDist, me.Dir()-MediumJudgeAng),me.Pos()+Utils::Polar2Vector(MediumJudgeDist, me.Dir()-MediumJudgeAng));
//         // GDebugEngine::Instance()->gui_debug_line(me.Pos()+Utils::Polar2Vector(MediumJudgeDist, me.Dir()+FarJudgeAng),me.Pos()+Utils::Polar2Vector(FarJudgeDist, me.Dir()+FarJudgeAng));
//         // GDebugEngine::Instance()->gui_debug_line(me.Pos()+Utils::Polar2Vector(MediumJudgeDist, me.Dir()-FarJudgeAng),me.Pos()+Utils::Polar2Vector(FarJudgeDist, me.Dir()-FarJudgeAng));
//     }
//     if(WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), MediumJudgeDist, enemyNumVec, 0))
//     {
//         for (auto enemyNum : enemyNumVec) {
//             if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
//             double me2EnemyDir = fabs(Utils::Normalize((pVision->theirPlayer(enemyNum).Pos() - me.Pos()).dir() - me.Dir()));
//             double me2EnemyDist = pVision->theirPlayer(enemyNum).Pos().dist(me.Pos());
//             bool enemyInFront;
//             if( (me2EnemyDir < CloserJudgeAng && me2EnemyDist < CloserJudgeDist                                   ) ||
//                 (me2EnemyDir < MediumJudgeAng && me2EnemyDist >= CloserJudgeDist && me2EnemyDist < MediumJudgeDist))
//                 {
//                     enemyInFront = true;
//                 }
//             else enemyInFront = false;
//             if (enemyInFront){
//                 if(selfPassTouch_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400),QString("enemy in front not enter").toLatin1());
//                 return false;
//                 break;
//             }
//         }
//     }
//     //final judge
//     double me2ballDir = (ball.Pos() - me.Pos()).dir();
//     if((getBallMode == INTER_TOUCH || lastGetBallMode == INTER_TOUCH/* || getBallMode == INTER*/) /*&& fabs(Utils::Normalize(me.Dir() - me2ballDir)) < TOUCH_ACCURACY*PARAM::Math::PI/180.0*/)
//     {
//         return true;
//     }
//     else
//     {
//         if(selfPassTouch_debug)
//         {
//             if(getBallMode == INTER) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400),QString("INTER not enter").toLatin1());
//             else if(getBallMode == RUSH) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400),QString("final RUSH not enter").toLatin1());
//             else if(getBallMode == STATIC) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400),QString("final STATIC not enter").toLatin1());
//         // else if(fabs(Utils::Normalize(me.Dir() - me2ballDir)) >= TOUCH_ACCURACY*PARAM::Math::PI/180.0) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3100,-3400),QString("Touch Accuracy not enter").toLatin1());
//         }
//         return false;
//     }
// }
