#include "zback.h"
#include "VisionModule.h"
#include "skill/Factory.h"
#include "guardpos.h"
#include "SkillUtils.h"
#include "KickStatus.h"
#include "parammanager.h"
#include "GDebugEngine.h"

// L
#include "RobotSensor.h"
#include "QDateTime"
#include <QtAlgorithms>
#include <QVector>

// L
#include "TaskMediator.h"

//Luke
#include "RefereeBoxIf.h"
#include "playmode.h"
namespace {
const CGeoPoint OUR_GOAL = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, 0);
const CGeoPoint THEIR_GOAL = CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0, 0);

// L
const CGeoPoint BOUNDARY_UP   = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2.0,  PARAM::Field::PENALTY_AREA_WIDTH/2.0);
const CGeoPoint BOUNDARY_DOWN = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2.0, -PARAM::Field::PENALTY_AREA_WIDTH/2.0);
const CGeoPoint PENALTY_UP    = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2.0 + PARAM::Field::PENALTY_AREA_DEPTH,  PARAM::Field::PENALTY_AREA_WIDTH/2.0);
const CGeoPoint PENALTY_DOWN  = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2.0 + PARAM::Field::PENALTY_AREA_DEPTH, -PARAM::Field::PENALTY_AREA_WIDTH/2.0);
int theOnlyPlayer = -1;

// L
const int distFlagOut = 400;
int flagOut[PARAM::Field::MAX_PLAYER];

const double MIN_DIST_TO_PENALTY = PARAM::Vehicle::V2::PLAYER_SIZE;
const double DSS_DIST_FROM_PENALTY = PARAM::Vehicle::V2::PLAYER_SIZE*8;
bool DEBUG_ZBACK = true;

// L
bool DEBUG_ENEMYNUM     = true;
bool DEBUG_STATE        = true;
bool DEBUG_ENVIRONMENT  = true;
bool DEBUG_CHANGED      = true;
bool DEBUG_BALL         = true;
bool DEBUG_DELTA        = true;
bool DEBUG_PROPORTION   = true;
bool DEBUG_SAFETY       = true;
bool DEBUG_STATE_CHANGE = true;
bool DEBUG_GUARD_CIRCLE = true;
bool DEBUG_POWER        = true;
bool DEBUG_POWER_JUDGE  = true;
bool DEBUG_GO_OUT       = true;
bool DEBUG_CAPSULE      = true;
bool DEBUG_OWNGOAL      = true;
bool DEBUG_ONLYPLAYER   = true;
bool DEBUG_ISPLAYEROUT  = true;
bool DEBUG_BUFFER       = true;
bool DEBUG_KICK         = true;
bool DEBUG_LAST_BACK    = true;
// L
bool ONLY_DEFEND_ZABCK  = false;
// L
const double radiusGuardPos = 2000 * 1.5;
// L
const double bufferWidth = radiusGuardPos * 0.05;
const double TimeNeedForDribbleTurn = 0.25;
double Proportion = 1.5;
double ProportionDist = 1.5;
const int accValue = 50;
const double DeltaThreshold = 1.0;
const double DeltaThresholdDivide = 1.0;
const double DeltaThresholdDist = 500;
const double DeltaThresholdDistDivide = 500;
// const double dengerousTimeEnemy = 1.0;
// const double dengerousDistEnemy = 1500;
// const double dengerousTimeMe = 60;
// const double dengerousDistMe = 1200; // no use
const double maxFrared = 10;  // longest time to judge wheather or not a player has ball
// L
const double minEnemyDist = 500;
// L
int flagLastZback[PARAM::Field::MAX_PLAYER];
}

/*
DEBUG_LOG

2021/05/11 Medusa died once ball inter penalty area, in ZGoalie.cpp checkDanger()
2021/05/11 add global threshold of position to limit the action of zbacks, a CIRCLE around guardPos
2021/05/12 judge the players and enemys on the left and right
2021/05/12 ONLY 1 car could go out to fetchball
2021/05/13 add capsule, we go out when ball-circle is empty
2021/05/15 add NoOwnGoal, to avoid zback kick into our goal
2021/05/16 buffer, avoid state jumping
2021/05/20 add targetZback calcultion
2023/04/29 solve crash problem in generateTarget
2023/05/09 eliminate potential index out of range
*/

CZBack::CZBack()
{
    ZSS::ZParamManager::instance()->loadParam(DEBUG_ZBACK, "Debug/ZBack", false); // ONLY_DEFEND_ZABCK
    ZSS::ZParamManager::instance()->loadParam(ONLY_DEFEND_ZABCK, "Debug/ONLY_DEFEND_ZABCK", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_ENEMYNUM, "ZBack/ENEMYNUM", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_STATE, "ZBack/STATE", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_ENVIRONMENT, "ZBack/ENVIRONMENT", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_CHANGED, "ZBack/CHANGED", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_BALL, "ZBack/BALL", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_DELTA, "ZBack/DELTA", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_PROPORTION, "ZBack/PROPORTION", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_SAFETY, "ZBack/SAFETY", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_STATE_CHANGE, "ZBack/STATE_CHANGE", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_GUARD_CIRCLE, "ZBack/GUARD_CIRCLE", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_POWER, "ZBack/POWER", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_POWER_JUDGE, "ZBack/POWER_JUDGE", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_GO_OUT, "ZBack/GO_OUT", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_CAPSULE, "ZBack/CAPSULE", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_OWNGOAL, "ZBack/OWNGOAL", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_ONLYPLAYER, "ZBack/ONLYPLAYER", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_ISPLAYEROUT, "ZBack/ISPLAYEROUT", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_BUFFER, "ZBack/BUFFER", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_KICK, "ZBack/KICK", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_LAST_BACK, "ZBack/LAST_BACK", false);
}

void CZBack::plan(const CVisionModule *pVision)
{
    // L
    if ( pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1) {
        setState(NOR_DEF); // just INTO this state
                           // give state a initial value to start loop
                           // BEGINNING = 0
        CHANGED = false;
    }
    // L
    initializationEnvironment(pVision);

    // basic info
    int player = task().executor;
    int flag = task().player.flag;
    int index = task().player.rotdir; // direction of rtation
    int guardNum = task().player.kick_flag;
    double power = task().player.chipkickpower;// 2700
    // bool needKick = flag & PlayerStatus::KICK; // L
    bool KickOrNot = true;// L
    bool isChip = flag & PlayerStatus::CHIP;

    // L
    bool isDribble = flag & PlayerStatus::DRIBBLING;

    int bestEnemyNum = ZSkillUtils::instance()->getTheirHoldingPlayer() != -1 ? ZSkillUtils::instance()->getTheirHoldingPlayer() : ZSkillUtils::instance()->getTheirBestPlayer();
    int defendNum = task().ball.Sender;

    const PlayerVisionT& bestEnemy = pVision->theirPlayer(bestEnemyNum);
    const PlayerVisionT& defendEnemy = pVision->theirPlayer(defendNum);
    const MobileVisionT& ball = pVision->ball();
    const CGeoPoint& ballPos = ball.Pos();// L
    const PlayerVisionT& me = pVision->ourPlayer(player);
    const CGeoPoint& mePosAndDelta = me.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, PARAM::Math::PI/2.0);
    const CGeoPoint& mePosAndDeltaThree = me.Pos() + Utils::Polar2Vector(2 * PARAM::Vehicle::V2::PLAYER_SIZE, PARAM::Math::PI/2.0);

    // task
    TaskT GuardTask(task());
    CGeoPoint guardPos = GuardPos::Instance()->backPos(guardNum, index, player, -1); // KE avoid nil value

    // L
    int cur_state = state();

    // judge the position (NOR_DEF OR ABNOR_DEF)
    if(cur_state == NOR_DEF || cur_state == ABNOR_DEF || cur_state == FETCH_DRIBBLE_TURN_PASS) {
        // KickOrNot = true;

        if(defendNum < 0){ // normal state
            guardPos = GuardPos::Instance()->backPos(guardNum, index, player, -1);

            // if player NOT IN POSITION
            int validGuard = GuardPos::Instance()->checkValidNum(guardNum);
            int missingGuard = guardNum - validGuard; // number of players that out of position
            if (missingGuard > 0 && GuardPos::Instance()->validBackPos(guardPos, player)){
                KickOrNot = false;
                int missingCnt = 0;
                for (int i = 1; i <= missingGuard; ++i) {
                    if (GuardPos::Instance()->missingBackIndex(i) < index)
                        missingCnt++;// in range
                }
                int newindex = index - missingCnt; // calculate the index to be in position
                guardPos = GuardPos::Instance()->backPos(validGuard, newindex, player, -1);
                cur_state = NOR_DEF;
                flagOut[player] = 0;
            }
            theOnlyPlayer = -1;
        }
        else{
            guardPos = GuardPos::Instance()->backPos(guardNum, index, player, defendNum);
            cur_state = ABNOR_DEF;
            flagOut[player] = 0;
            theOnlyPlayer = -1;
            GuardTask.player.angle = (defendEnemy.Pos() - me.Pos()).dir();
        }
    }


    // L
    // 2021/05/22 if the player is not zback, flagOut[player] = 0
    if(CVector(me.Pos() - guardPos).mod() > distFlagOut && TaskMediator::Instance()->isBack(player)) flagOut[player] = 1;
    else flagOut[player] = 0;


    // L 2021/05/10
    // judge the condition to dribble ball
    // delete condition (Utils::InOurPenaltyArea(ball.Pos(), MIN_DIST_TO_PENALTY)
    // delete condition isMeGetBall(player, pVision)
    // delete noCarInCapsule(pVision, ballPos)
    // delete OthersInPenalty(guardNum, player) &&   ;   if(checkOnlyPlayer() || isAllNormalState(guardNum))
    // add guardNum >= 2
    // add ONLY_DEFEND_ZABCK
    // add avoidOwnGoalAngel(pVision, player) if true, jump state
    if(!ONLY_DEFEND_ZABCK) {
        if((guardNum >= 2 && // Du
                inGuardPosCircle(guardPos, player, pVision) &&
                isSafeEnvironment() &&
                (cur_state == NOR_DEF || cur_state == ABNOR_DEF) &&
                OthersInNormal(player) &&
                meCouldGetBall(pVision, guardPos)&&
                (RefereeBoxInterface::Instance()->getPlayMode() == PlayMode::PMStart ||
                 RefereeBoxInterface::Instance()->getPlayMode() == PlayMode::PMStart))
                || avoidOwnGoalAngle(pVision, player)) {
            theOnlyPlayer = player;
            // guardPos = ball.Pos(); // need to be modified
            KickOrNot = false;
            cur_state = FETCH_DRIBBLE_TURN_PASS;
            // L
            flagOut[player] = 1;
            if(DEBUG_STATE_CHANGE) {
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 3000), QString("LET'S GO CAVS!").toLatin1(), COLOR_ORANGE);
            }
        }
    }

    // set kick mode and power
    if (KickOrNot){
        if(!isChip) KickStatus::Instance()->setKick(player, power);
        else KickStatus::Instance()->setChipKick(player, power);
    }

    // set direction of (NOR_DEF OR ABNOR_DEF)
    if (cur_state == NOR_DEF || cur_state == ABNOR_DEF) {
        if (DEBUG_ZBACK){
            GDebugEngine::Instance()->gui_debug_x(guardPos, COLOR_CYAN);
            GDebugEngine::Instance()->gui_debug_msg(guardPos, QString("  %1 %2 defendNum: %3").arg(player).arg(index).arg(defendNum).toLatin1(), COLOR_CYAN);
        }
        if (Utils::InOurPenaltyArea(ball.Pos(), MIN_DIST_TO_PENALTY) || !ball.Valid()) {
            // Ball in penalty area // L
            GuardTask.player.angle = (bestEnemy.Pos() - OUR_GOAL).dir();
        }
        else {
            GuardTask.player.angle = (ball.Pos() - OUR_GOAL).dir();
        }
    }

    // todo: change pos if route across penalty
    GuardTask.player.pos = guardPos;

    // GDebugEngine
    if(DEBUG_STATE) {
        if (cur_state == NOR_DEF || cur_state == ABNOR_DEF) GDebugEngine::Instance()->gui_debug_msg(mePosAndDelta, QString("NORMAL_%1").arg(cur_state).toLatin1(), COLOR_WHITE);
        else if (cur_state == FETCH_DRIBBLE_TURN_PASS) {
            GDebugEngine::Instance()->gui_debug_msg(mePosAndDelta, QString("GETBALL_%1").arg(cur_state).arg(power).toLatin1(), COLOR_WHITE);
        }
    }
    if(DEBUG_ENVIRONMENT) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1600), QString("shortestTimeEnemy = %1").arg(shortestTimeEnemy).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1400), QString("shortestTimeMe    = %1").arg(shortestTimeMe).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1200), QString("NearestEnemyNum   = %1").arg(NearestEnemyNum).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1000), QString("NearestMeNum      = %1").arg(NearestMeNum).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,  600), QString("guardNum  = %1").arg(guardNum).toLatin1(), COLOR_RED);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,  400), QString("defendNum = %1").arg(defendNum).toLatin1(), COLOR_RED);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,  200), QString("count enemy  = %1").arg(countEnemyNum).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,    0), QString("count player = %1").arg(countPlayerNum).toLatin1(), COLOR_WHITE);
    }
    if(DEBUG_CHANGED) {
        if(CHANGED) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -400), QString("ERROR!!!CHANGED!!!").toLatin1(), COLOR_RED);
        else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -400), QString("NO CHANGE").toLatin1(), COLOR_GREEN);
    }
    if(DEBUG_BALL) {
        if (Utils::InOurPenaltyArea(ball.Pos(), MIN_DIST_TO_PENALTY) || !ball.Valid()) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -600), QString("BALL_IN_PENALTY_AREA").toLatin1(), COLOR_RED);
        }
        else {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -600), QString("BALL_OUT_PENALTY_AREA").toLatin1(), COLOR_GREEN);
        }
    }
    if(DEBUG_DELTA) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1600 + 800), QString("DeltaShortestEnemy = %1").arg(DeltashortestEnemy).toLatin1(), COLOR_ORANGE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1400 + 800), QString("DeltaShortestMe    = %1").arg(DeltashortestMe).toLatin1(), COLOR_ORANGE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1200 + 800), QString("DeltaNearestEnemy  = %1").arg(DeltaNearestEnemy).toLatin1(), COLOR_ORANGE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1000 + 800), QString("DeltaNearestMe     = %1").arg(DeltaNearestMe).toLatin1(), COLOR_ORANGE);
    }
    if(DEBUG_ONLYPLAYER) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1000, -1000), QString("ONLYPLAYER = %1").arg(theOnlyPlayer).toLatin1(), COLOR_RED);
    }
    if(DEBUG_GO_OUT) {
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if(OthersInNormal(i)) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 3000 - 200*i), QString("flagOut[%1] = %2").arg(i).arg(flagOut[i]).toLatin1(), COLOR_GREEN);
            else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 3000 - 200*i), QString("flagOut[%1] = %2").arg(i).arg(flagOut[i]).toLatin1(), COLOR_RED);
        }
    }
    if(DEBUG_KICK) {
        if(KickOrNot) GDebugEngine::Instance()->gui_debug_msg(mePosAndDeltaThree, QString("KICK").toLatin1(), COLOR_RED);
    }
    if(DEBUG_LAST_BACK) {
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if(flagLastZback[i]) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, 3000 - 200*i), QString("flagLastZback[%1] = %2").arg(i).arg(flagLastZback[i]).toLatin1(), COLOR_GREEN);
            else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, 3000 - 200*i), QString("flagLastZback[%1] = %2").arg(i).arg(flagLastZback[i]).toLatin1(), COLOR_RED);
        }
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if(TaskMediator::Instance()->isBack(i)) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 3000 - 200*i), QString("isBack[%1] = %2").arg(i).arg(flagLastZback[i]).toLatin1(), COLOR_GREEN);
            else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 3000 - 200*i), QString("isBack[%1] = %2").arg(i).arg(flagLastZback[i]).toLatin1(), COLOR_RED);
        }
    }

    // L 2021/05/22
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!TaskMediator::Instance()->isMarking(i) && flagLastZback[i] == 0) flagOut[i] = 0;
        flagLastZback[i] = TaskMediator::Instance()->isBack(i) ? 1 : 0;
    }

    // turn on DSS if far from PenaltyArea
    if (!Utils::InOurPenaltyArea(me.Pos(), DSS_DIST_FROM_PENALTY)) GuardTask.player.flag = PlayerStatus::ALLOW_DSS;



    bool safe4back2getball = true; // back get ball, 2026
    double check_dist_thres = 500;

    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) { // 如果本车周边一定距离内有非己方后卫，那么后卫不负责拿球
        if (i == player) continue;
        const PlayerVisionT& other = pVision->ourPlayer(i);
        if (other.Valid()) {
            if (!TaskMediator::Instance()->isBack(i) && me.Pos().dist(other.Pos()) < check_dist_thres) {
                safe4back2getball = false;
                break;
            }
        }
    }

    // L
    // set sub task IMPORTANT
    if(safe4back2getball){
        for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            const PlayerVisionT& enemy = pVision->theirPlayer(i);
            if (enemy.Valid()) {
                if (me.Pos().dist(enemy.Pos()) < check_dist_thres) {
                    safe4back2getball = false;
                    break;
                }
            }
        }
    }

    double getball_thres = 300; // 后卫主动拿球
    int bestenemy = ZSkillUtils::instance()->getTheirBestPlayer();
    int holdenemy = ZSkillUtils::instance()->getTheirHoldingPlayer();
    CGeoPoint shootPos = ball.Valid() ? ball.Pos() : holdenemy == -1 ? pVision->theirPlayer(bestenemy).Pos() : pVision->theirPlayer(holdenemy).Pos(); // same in SiuuuBack.cpp
    bool setBackGetBall = false;
    if(safe4back2getball && ball.Vel().mod() < 100 && me.Pos().dist(shootPos) < PARAM::Vehicle::V2::PLAYER_SIZE + getball_thres && !Utils::InOurPenaltyArea(shootPos, PARAM::Vehicle::V2::PLAYER_SIZE)) { // mly, 26.5.17
            int closestBack = -1;
            double minDist = 1e9;

            for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
                if(pVision->ourPlayer(i).Valid() && TaskMediator::Instance()->isBack(i)) {
                    double dist = pVision->ourPlayer(i).Pos().dist(ball.Pos());
                    if(dist < minDist) {
                        minDist = dist;
                        closestBack = i;
                    }
                }
            }

            if(closestBack == player) {
                // if(messinew->getLeaderNum()) {
                //     CGeoPoint leaderPos = messinew->getLeaderPos();
                //     GuardTask.player.angle = (leaderPos - me.Pos()).dir();
                // }
                GuardTask.player.pos = ball.Pos();
                setBackGetBall = true;
                setSubTask(TaskFactoryV2::Instance()->GetBallV4(GuardTask));
                if(me.RawDir()<M_PI/3.0 && me.RawDir()>-M_PI/3.0)
                    KickStatus::Instance()->setChipKick(player, 2700);
            }
    }



    if(!setBackGetBall && (cur_state == NOR_DEF || cur_state == ABNOR_DEF)) {
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
    }else if(!setBackGetBall) {
        // FETCH_DRIBBLE_TURN_PASS
        // makeItGetBallV4
        // 2021/05/12 change target
        // const CGeoPoint Target = task().player.pos;
        const CGeoPoint Target = CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0, 0);
        const CGeoPoint TargetLeader = generateTarget(pVision);
        // const CGeoPoint TargetLeader = pVision->ourPlayer(ZSkillUtils::instance()->getOurBestPlayer()).Pos();
        const CGeoPoint TargetZback = (fabs(Target.x() - Target.x()) < 1e-8 && fabs(TargetLeader.y() - Target.y()) < 1e-8) ? Target : TargetLeader;
        if(DEBUG_ZBACK) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, 1600), QString("ZBACK_TARGET -> %1, %2").arg(TargetZback.x()).arg(TargetZback.y()).toLatin1(), COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, 1400), QString("getOurBestPlayer = %1").arg(ZSkillUtils::instance()->getOurBestPlayer()).toLatin1(), COLOR_WHITE);
        }
        const CGeoPoint waitPos(task().player.kickpower, task().player.chipkickpower);
        const int FLAG = task().player.kick_flag;
        double precision = task().player.kickprecision > 0 ? task().player.kickprecision : -1;
        if(shortPassOrLong(pVision)) {
            power = calculatePower(me.Pos(), TargetZback);
        }
        else {
            if(Target.x() > 0)
                power = 3 * calculatePower(me.Pos(), Target);
            else
                power = 2 * calculatePower(me.Pos(), Target);
        }
        if(DEBUG_POWER) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -3000), QString("POWER = %1").arg(power).toLatin1(), COLOR_WHITE, 0, 123, 38);
        }

        setSubTask(PlayerRole::makeItGetBallV4(player, FLAG, TargetZback, waitPos, power, precision));
    }

    _lastCycle = pVision->getCycle(); // last frame
    CStatedTask::plan(pVision);
}

CPlayerCommand* CZBack::execute(const CVisionModule *pVision)
{
    if(subTask()) return subTask()->execute(pVision);
    return nullptr;
}

bool CZBack::OthersInNormal(int playerNum) {
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(flagOut[i] == 1 && i != playerNum) return false;
    }
    return true;
}

CGeoPoint CZBack::generateTarget(const CVisionModule *pVision) {
// zak debug 2023/4/29 after find medusa crashed with qvector: index out of range
//    int countEnemyHalf= 0;
//    QVector<QPair<int, double>> docuDistToGoal;
    std::vector<std::pair<int, double>> docuDistToGoal;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(pVision->ourPlayer(i).Valid() && pVision->ourPlayer(i).Pos().x() > 0) {
//            countEnemyHalf++;
//            docuDistToGoal.push_back(QPair<int, double>(i, sqrt(pow(THEIR_GOAL.x() - pVision->ourPlayer(i).Pos().x(), 2) + pow(fabs(THEIR_GOAL.y() - pVision->ourPlayer(i).Pos().y()), 2))));
            docuDistToGoal.push_back(std::pair<int, double>(i, pVision->ourPlayer(i).Pos().dist(THEIR_GOAL)));
        }
    }
    //zak add
    if(docuDistToGoal.size() == 0)
    {
//        std::cout << "0" << std::endl;
        return THEIR_GOAL;
    }
    // sorting
    // qSort(docuDistToGoal.begin()->second, docuDistToGoal.begin()->second);
//    for(int i = 0; i < countEnemyHalf; i++) {
//        for(int j = i; j < countEnemyHalf - 1; j++) {
//            if(docuDistToGoal.at(j).second >= docuDistToGoal.at(j + 1).second) {
//                docuDistToGoal.swapItemsAt(j, j + 1);
//            }
//        }
//    }
    for(auto i = docuDistToGoal.begin(); i != docuDistToGoal.end(); i++)
        for(auto j = i; j != docuDistToGoal.end() - 1; j++)
            if(j->second >= (j + 1)->second)
                std::iter_swap(j, j + 1);
    //zak debug: at this particular line, DID NOT check if docuDistToGoal is empty!!!
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, 1200), QString("Best enemyHalf -> %1, %2").arg(pVision->ourPlayer(docuDistToGoal.at(0).first).Pos().x()).arg(pVision->ourPlayer(docuDistToGoal.at(0).first).Pos().y()).toLatin1(), COLOR_WHITE);
//    for(int i = 0; i < countEnemyHalf; i++) {
//        if(isEnemyFarAway(pVision, docuDistToGoal.at(i).first)) {
//            return pVision->ourPlayer(docuDistToGoal.at(i).first).Pos();
//        }
//    }
    for(auto i = docuDistToGoal.begin(); i != docuDistToGoal.end(); i++)
        if(isEnemyFarAway(pVision, i->first))
            return pVision->ourPlayer(i->first).Pos();
    return THEIR_GOAL;
}

bool CZBack::isEnemyFarAway(const CVisionModule *pVision, int playerNum) {
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(pVision->theirPlayer(i).Valid() &&
                sqrt(pow(pVision->theirPlayer(i).Pos().x() - pVision->ourPlayer(playerNum).Pos().x(), 2) + pow(pVision->theirPlayer(i).Pos().y() - pVision->ourPlayer(playerNum).Pos().y(), 2)) <= minEnemyDist) return false;
    }
    return true;
}

bool CZBack::meCouldGetBall(const CVisionModule *pVision, CGeoPoint guardPos) {
    return CVector(pVision->ball().Pos() - guardPos).mod() < (radiusGuardPos - PARAM::Vehicle::V2::PLAYER_SIZE);
}

bool CZBack::avoidOwnGoalAngle(const CVisionModule *pVision, int playerNum) {
    bool retAngel = false;
    bool retBall = false;
    // Judge angel first
    double dirArray[4];
    const CGeoPoint playerPos = pVision->ourPlayer(playerNum).Pos();
    const CGeoPoint playerPosD = pVision->ourPlayer(playerNum).Pos() + Utils::Polar2Vector(2 * PARAM::Vehicle::V2::PLAYER_SIZE, PARAM::Math::PI/2.0);
    const CGeoPoint playerPosDD = playerPosD + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, PARAM::Math::PI/2.0);
    const CGeoPoint playerPosDDD  =playerPosDD + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, PARAM::Math::PI/2.0);
    const CGeoPoint playerPosDDDD  =playerPosDDD + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, PARAM::Math::PI/2.0);
    dirArray[0] = (playerPos - BOUNDARY_UP).dir();
    dirArray[1] = (playerPos - BOUNDARY_DOWN).dir();
    dirArray[2] = (playerPos - PENALTY_UP).dir();
    dirArray[3] = (playerPos - PENALTY_DOWN).dir();
    double minDir = dirArray[0];
    double maxDir = dirArray[0];
    for(int i = 0; i < 4; i++) {
        if(minDir >= dirArray[i]) minDir = dirArray[i];
        if(maxDir <= dirArray[i]) maxDir = dirArray[i];
    }
    retAngel = (pVision->ourPlayer(playerNum).Dir() >= minDir && pVision->ourPlayer(playerNum).Dir() <= maxDir);
    retBall = RobotSensor::Instance()->fraredOn(playerNum);
    if(DEBUG_OWNGOAL) {
        int R = 25;
        GDebugEngine::Instance()->gui_debug_arc(BOUNDARY_UP,   R, 0, 360, COLOR_RED);
        GDebugEngine::Instance()->gui_debug_arc(BOUNDARY_DOWN, R, 0, 360, COLOR_RED);
        GDebugEngine::Instance()->gui_debug_arc(PENALTY_UP,    R, 0, 360, COLOR_RED);
        GDebugEngine::Instance()->gui_debug_arc(PENALTY_DOWN,  R, 0, 360, COLOR_RED);
        GDebugEngine::Instance()->gui_debug_line(BOUNDARY_UP,   pVision->ourPlayer(playerNum).Pos(), COLOR_BLUE);
        GDebugEngine::Instance()->gui_debug_line(BOUNDARY_DOWN, pVision->ourPlayer(playerNum).Pos(), COLOR_BLUE);
        GDebugEngine::Instance()->gui_debug_line(PENALTY_UP,    pVision->ourPlayer(playerNum).Pos(), COLOR_BLUE);
        GDebugEngine::Instance()->gui_debug_line(PENALTY_DOWN,  pVision->ourPlayer(playerNum).Pos(), COLOR_BLUE);
        GDebugEngine::Instance()->gui_debug_msg(playerPosD, QString("MAX dir = %1").arg(maxDir).toLatin1(), COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_msg(playerPosDD, QString("MIN dir = %1").arg(minDir).toLatin1(), COLOR_YELLOW);
        if(retAngel) GDebugEngine::Instance()->gui_debug_msg(playerPosDDD, QString("ANGEL_IN_RANGE").toLatin1(), COLOR_GREEN);
        else GDebugEngine::Instance()->gui_debug_msg(playerPosDDD, QString("ANGEL_OUT_RANGE").toLatin1(), COLOR_RED);
        if(retBall) GDebugEngine::Instance()->gui_debug_msg(playerPosDDDD, QString("BALL_IN").toLatin1(), COLOR_GREEN);
        else GDebugEngine::Instance()->gui_debug_msg(playerPosDDDD, QString("BALL_OUT").toLatin1(), COLOR_RED);
    }
    if(DEBUG_OWNGOAL) {
        if(!(retBall && retAngel)) GDebugEngine::Instance()->gui_debug_msg(pVision->ourPlayer(playerNum).Pos() + Utils::Polar2Vector(2 * PARAM::Vehicle::V2::PLAYER_SIZE, -PARAM::Math::PI/2.0), "NO_OWN_GOAL", COLOR_GREEN, 0, 90, 100);
        else GDebugEngine::Instance()->gui_debug_msg(pVision->ourPlayer(playerNum).Pos() + Utils::Polar2Vector(2 * PARAM::Vehicle::V2::PLAYER_SIZE, -PARAM::Math::PI/2.0), "AVOID_OWN_GOAL", COLOR_RED, 0, 90, 100);
    }

    return retBall && retAngel;
}

bool CZBack::shortPassOrLong(const CVisionModule *pVision) {
    double enemyPosX[PARAM::Field::MAX_PLAYER];
    double enemyPosY[PARAM::Field::MAX_PLAYER];
    double playerPosX[PARAM::Field::MAX_PLAYER];
    double playerPosY[PARAM::Field::MAX_PLAYER];
    int dangerOne   = 0;
    int dangerTwo   = 0;
    int dangerThree = 0;
    int safeOne   = 0;
    int safeTwo   = 0;
    int safeThree = 0;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        enemyPosX[i] = pVision->theirPlayer(i).Pos().x();
        enemyPosY[i] = pVision->theirPlayer(i).Pos().y();
        if(enemyPosX[i] <= -2500 && abs(enemyPosY[i]) <= 2000 && pVision->theirPlayer(i).Valid()) {
            dangerOne++;
//            dangerTwo++;
//            dangerThree++;
        }
        else if(enemyPosX[i] <= -1500 && enemyPosY[i] <= PARAM::Field::PITCH_WIDTH/2.0 && pVision->theirPlayer(i).Valid()) {
            dangerTwo++;
//            dangerThree++;
        }
        else if(enemyPosX[i] <= 0 && enemyPosY[i] <= PARAM::Field::PITCH_WIDTH/2.0 && pVision->theirPlayer(i).Valid()) {
            dangerThree++;
        }
    }
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        playerPosX[i] = pVision->ourPlayer(i + 1).Pos().x();
        playerPosY[i] = pVision->ourPlayer(i + 1).Pos().y();
        if(playerPosX[i] <= -2500 && abs(playerPosY[i]) <= 2000 && pVision->ourPlayer(i).Valid()) {
            safeOne++;
        }
        else if(playerPosX[i] <= -1500 && playerPosY[i] <= PARAM::Field::PITCH_WIDTH/2.0 && pVision->ourPlayer(i).Valid()) {
            safeTwo++;
        }
        else if(playerPosX[i] <= 0 && playerPosY[i] <= PARAM::Field::PITCH_WIDTH/2.0 && pVision->ourPlayer(i).Valid()) {
            safeThree++;
        }
    }

    if(DEBUG_POWER_JUDGE) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -1600), QString("ONE   = %1").arg(dangerOne).toLatin1(), COLOR_RED);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -1800), QString("TWO   = %1").arg(dangerTwo).toLatin1(), COLOR_RED);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -2000), QString("THREE = %1").arg(dangerThree).toLatin1(), COLOR_RED);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -2200), QString("ONE   = %1").arg(safeOne).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -2400), QString("TWO   = %1").arg(safeTwo).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -2600), QString("THREE = %1").arg(safeThree).toLatin1(), COLOR_GREEN);
    }

    bool judge = false;

    if(dangerOne >= 1) judge = false;
    if(safeOne <= 1) judge = false;

    if((safeTwo - dangerTwo >= 1 && dangerTwo <= 2) &&
            (safeThree - dangerThree >= 0 && dangerThree <= 2))
        judge = true;

    if (DEBUG_POWER_JUDGE) {
        if (judge) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -3000), QString("JUDGE_SAFE").toLatin1(), COLOR_GREEN);
        else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -3000), QString("JUDGE_DANGER").toLatin1(), COLOR_RED);
    }

    return judge;
}

int CZBack::calculatePower(CGeoPoint MyPos, CGeoPoint Target) {
    return CVector(MyPos - Target).mod()/2.0;
}

void CZBack::initializationEnvironment(const CVisionModule *pVision)
{
    if (countEnemyNum != pVision->getTheirValidNum() ||
           countPlayerNum != pVision->getValidNum() ) CHANGED = true;
    else CHANGED = false;
    countEnemyNum = pVision->getTheirValidNum();
    countPlayerNum = pVision->getValidNum();
    // evalue the environment
    setShortestTimeEnemy();
    setShortestTimeMe();
    setNearestBallEnemy(pVision);
    setNearestBallMe(pVision);
}

bool CZBack::isMeGetBall(int playerNum, const CVisionModule *pVision) {
    // faraed information
    bool frared = RobotSensor::Instance()->IsInfraredOn(playerNum);
    // count the period of time while frared is ON
    if (frared) {
        infraredOn = infraredOn >= maxFrared ? maxFrared : infraredOn + 1;
    }
    else {
        infraredOn = 0;
    }

    const PlayerVisionT& me = pVision->ourPlayer(playerNum);
    const MobileVisionT& ball = pVision->ball();

    double HasBallJudgDist = PARAM::Vehicle::V2::DRIBBLE_SIZE;
    bool distHasBallHasBall = CVector(me.Pos() - ball.Pos()).mod() <= HasBallJudgDist;

    bool dirHasBallHasBall;
    double meDir = me.Dir();
    double me2Ball = (ball.Pos() - me.Pos()).dir();
    double meDir_me2Ball_Diff = abs(Utils::Normalize((meDir - me2Ball)));

    if (meDir_me2Ball_Diff < PARAM::Vehicle::V2::DRIBBLE_ANGLE) {
        dirHasBallHasBall = true;
    }
    else {
        dirHasBallHasBall = false;
    }

    bool isHasBallVision = dirHasBallHasBall && distHasBallHasBall;
    bool isMeHasBall = isHasBallVision && (infraredOn != 0);
    return isMeHasBall;
}

bool CZBack::isSafeEnvironment() {
    refreshProportion();
    refreshProportionDist();
    if(DEBUG_PROPORTION) {
         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -1000), QString("Time Proportion = %1").arg(Proportion).toLatin1(), COLOR_RED);
         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -1200), QString("Dist Proportion = %1").arg(ProportionDist).toLatin1(), COLOR_RED);
    }
    // judge the condition
    // safe or not
    bool TimeSafety;
    if (shortestTimeEnemy >= shortestTimeMe * Proportion &&
            shortestTimeEnemy - shortestTimeMe >= TimeNeedForDribbleTurn)
        TimeSafety = true;
    else {
        TimeSafety = false;
    }
    bool DistSafety;
    if(NearestEnemyNum >= NearestMeNum * ProportionDist &&
            NearestEnemyNum - NearestMeNum >= DeltaThresholdDist) {
        DistSafety = true;
    }
    else {bool isBackLastFrame = false;

        DistSafety = false;
    }
    if(DEBUG_SAFETY) {
           if(TimeSafety) {
               GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -1600), QString("TIME_SAFE").toLatin1(), COLOR_GREEN);
           }
           else {
               GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -1600), QString("TIME_DANGER").toLatin1(), COLOR_RED);
           }
           if(DistSafety) {
               GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -2000), QString("DIST_SAFE").toLatin1(), COLOR_GREEN);
           }
           else {
               GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -2000), QString("DIST_DANGER").toLatin1(), COLOR_RED);
           }
    }
    return TimeSafety && DistSafety;
}

void CZBack::refreshProportion() {
    Proportion = 1.5;
    if(abs(DeltashortestEnemy) >= DeltaThreshold || abs(DeltashortestMe) >= DeltaThreshold) {
        return; // error situation
    }
    else {
        Proportion = Proportion + (DeltashortestMe - DeltashortestEnemy)/DeltaThresholdDivide;
    }
}

void CZBack::refreshProportionDist() {
    ProportionDist = 1.5;
    if(abs(DeltaNearestEnemy) >= DeltaThresholdDist || abs(DeltaNearestMe) >= DeltaThresholdDist) {
        return;
    }
    else {
        // if we get the ball faster, DeltaNearestMe is smaller
        // if enemy get ball faster, DeltaNearestEnemy is smaller
        // we want we get the ball faster and the enemy slower
        ProportionDist = ProportionDist + (DeltaNearestMe - DeltaNearestEnemy)/DeltaThresholdDistDivide;
    }
}

bool CZBack::inGuardPosCircle(CGeoPoint guardPos, int player, const CVisionModule *pVision) {
    const CGeoPoint& playerPos = pVision->ourPlayer(player).Pos();
    // double dist = CVector(guardPos - playerPos).mod();
    double dist = guardPos.dist(playerPos);
    // const CGeoPoint& mePosAndDeltaTwo = playerPos + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, -PARAM::Vehicle::V2::PLAYER_SIZE);
    if(DEBUG_GUARD_CIRCLE) {
        GDebugEngine::Instance()->gui_debug_arc(guardPos, radiusGuardPos, 0, 360, COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_msg(mePosAndDeltaTwo, QString("DIST = %1").arg(dist).toLatin1(), COLOR_RED);
        if(dist < radiusGuardPos)  {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -2400), QString("IN_CIRCLE").toLatin1(), COLOR_GREEN);
        }
        else {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -2400), QString("OUT_CIRCLE").toLatin1(), COLOR_RED);
        }
    }
    if(DEBUG_BUFFER) {
        GDebugEngine::Instance()->gui_debug_arc(guardPos, radiusGuardPos - bufferWidth, 0, 360, COLOR_GREEN);
    }
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, -1600), QString("TIME_SAFE").toLatin1(), COLOR_GREEN);
    if(dist < radiusGuardPos) {
        return true;
    }
    return false;
}

// zak change: calculate them inside the function or use skillutils' results
// double CZBack::TimeEnemyFetchBall(int enemyNum) {
//     return ZSkillUtils::instance()->getTheirInterTime(enemyNum);
// }

// double CZBack::TimeMeFetchBall(int playerNum) {
//     return ZSkillUtils::instance()->getOurInterTime(playerNum);
// }

// double CZBack::distEnemyToBall(int enemyNum, const CVisionModule *pVision) {
//     const PlayerVisionT& enemy = pVision->theirPlayer(enemyNum);
//     const MobileVisionT& ball = pVision->ball();
//     double dist = CVector(enemy.Pos() - ball.Pos()).mod();
//     return dist;
// }

// double CZBack::distMeToBall(int playerNum, const CVisionModule *pVision) {
//     const PlayerVisionT& player = pVision->ourPlayer(playerNum);
//     const MobileVisionT& ball = pVision->ball();
//     double dist = CVector(player.Pos() - ball.Pos()).mod();
//     return dist;
// }

void CZBack::setShortestTimeEnemy() {
    //or use
    //double time = ZSkillUtils::instance()->getTheirBestInterTime();
    // zak debug: why not use skillutils?
    // int retNum = 0;
    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
    //     if(TimeEnemyFetchBall(retNum + 1) >= TimeEnemyFetchBall(i + 1)) //zak debug: why add 1? would cause index out of range!
    //         retNum = i;
    // }
    // // calculate the delta of last frame and current frame
    // DeltashortestEnemy = TimeEnemyFetchBall(retNum + 1) - shortestTimeEnemy;
    // shortestTimeEnemy = TimeEnemyFetchBall(retNum + 1);
//    if(DEBUG_ENVIRONMENT) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 1600), QString("NUM = %1").arg(retNum + 1).toLatin1(), COLOR_WHITE);
    double time = ZSkillUtils::instance()->getTheirBestInterTime();
    DeltashortestEnemy = time - shortestTimeEnemy;
    shortestTimeEnemy = time;
}

void CZBack::setShortestTimeMe() {
    //or use
    //double time = ZSkillUtils::instance()->getOurBestInterTime();
    // zak debug: why not use skillutils?
    // int retNum = 0;
    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
    //     if(TimeMeFetchBall(retNum + 1) >= TimeMeFetchBall(i + 1))
    //         retNum = i;
    // }
    // DeltashortestMe = TimeMeFetchBall(retNum + 1) - shortestTimeMe;
    // shortestTimeMe = TimeMeFetchBall(retNum + 1);
//    if(DEBUG_ENVIRONMENT) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 1400), QString("NUM = %1").arg(retNum + 1).toLatin1(), COLOR_WHITE);
    int bestNum = 0;
    double bestTime = ZSkillUtils::instance()->getOurInterTime(bestNum);
    for(int i = 1; i < PARAM::Field::MAX_PLAYER; i++) {
        if(ZSkillUtils::instance()->getOurInterTime(i) < bestTime) {
            bestNum = i;
            bestTime = ZSkillUtils::instance()->getOurInterTime(i);
        }
    }
    DeltashortestMe = bestTime - shortestTimeMe;
    shortestTimeMe = bestTime;
}

void CZBack::setNearestBallEnemy(const CVisionModule *pVision) {
    // zak debug: potential index out of range
    // int retNum = 0;
    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
    //     if(distEnemyToBall(retNum + 1, pVision) >= distEnemyToBall(i + 1, pVision))
    //         retNum = i;
    // }
    // DeltaNearestEnemy = distEnemyToBall(retNum + 1, pVision) - NearestEnemyNum;
    // NearestEnemyNum = distEnemyToBall(retNum + 1, pVision);
//    if(DEBUG_ENVIRONMENT) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 1200), QString("NUM = %1").arg(retNum + 1).toLatin1(), COLOR_WHITE);
    CGeoPoint ballPos = pVision->ball().Pos();
    int bestNum = 0;
    double bestDist = 9999;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(pVision->theirPlayer(i).Valid() && pVision->theirPlayer(i).Pos().dist(ballPos) < bestDist) {
            bestNum = i;
            bestDist = pVision->theirPlayer(i).Pos().dist(ballPos);
        }
    }
    DeltaNearestEnemy = bestDist - NearestEnemyNum;
    NearestEnemyNum = bestDist;
}

void CZBack::setNearestBallMe(const CVisionModule *pVision) {
    // zak debug: potential index out of range
    // int retNum = 0;
    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
    //     if(distMeToBall(retNum + 1, pVision) >= distMeToBall(i + 1, pVision))
    //         retNum = i;
    // }
    // DeltaNearestMe = distMeToBall(retNum + 1, pVision) - NearestMeNum;
    // NearestMeNum = distMeToBall(retNum + 1, pVision);
//    if(DEBUG_ENVIRONMENT) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 1000), QString("NUM = %1").arg(retNum + 1).toLatin1(), COLOR_WHITE);
    CGeoPoint ballPos = pVision->ball().Pos();
    int bestNum = 0;
    double bestDist = 9999;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(pVision->ourPlayer(i).Valid() && pVision->ourPlayer(i).Pos().dist(ballPos) < bestDist) {
            bestNum = i;
            bestDist = pVision->ourPlayer(i).Pos().dist(ballPos);
        }
    }
    DeltaNearestMe = bestDist - NearestMeNum;
    NearestMeNum = bestDist;
}
