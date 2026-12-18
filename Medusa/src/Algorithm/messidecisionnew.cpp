
#include "messidecisionnew.h"
#include "SkillUtils.h"
#include "RobotSensor.h"
#include "ballmodel.h"
#include "RefereeBoxIf.h"
#include "TaskMediator.h"
#include "ShootModule.h"
#include "receivePos.h"
#include <QDebug>
#include "GDebugEngine.h"
#include "BallStatus.h"
#include "parammanager.h"
#include "staticparams.h"
#include "ShootRangeList.h"
#include <iostream>
#include "WorldModel.h"
#include "Semaphore.h"
#include "Global.h"
#include "RefereeBoxIf.h"
#include "passposevaluate.h"
#include "defencesquence.h"
#include "BallPredictor.h"
#include "GuardPosV2.h"
#include "GuardPosV3.h"
#include "CMmotion.h"
#include "kickregulation.h"
#include "CUDAModule/CUDAModule.h"
#include "OpenACCModule/OpenACCModule.h"
#include "areadividing.h"
#include <QDateTime>
#include <random>
#include <cmath>
//wanglijie add whole namespace 2023 1.23
namespace{
   //wanglijie add relevant scores for passing, dribbling and shooting
    namespace STATE{
        QString leaderChooseState = "";
        bool keepLeaderState = false;
        int changeShootCycle = 30;
        int changePassCycle = 10;
        int changeDribbleCycle = 0;
    }
    namespace PASS{
        double maxPassScore = -9999;
        double maxShootScore = -9999;
        double selfPassScore = -9999;
        double flatPassQ = -9999;
        double chipPassQ = -9999;
        double directPassQ = -9999;
        double weakSidePassQ = -9999;
        double DIRECT_PASS_THRESHOLD = 0.98;
        double WEAK_PASS_THRESHOLD = 1;
        double WEAK_PASS_LINE = -2300;
        double WEAK_PASS_SIDE = 1500;
        int CHOOSE_FLAT_DIFF = 0;
        int CHOOSE_SELFPASS_DIFF = 5;
        int CHOOSE_SHOOT_THRESHOLD = 50;//60
        int CHOOSE_SHOOT_DIFF = 20; //zak add
        int CHOOSE_PASS_TWO_THRESHOLD = 62;//68
        float GOOD_SINGLE_PASS_THRESHOLD = 88.5;//88.5
        int SHOOT_OVER_PASS_THRESHOLD = 80;
        int SHOOT_THEIR_FACE_THRESHOLD = 70;
        int NO_KICK_CNT = 0;
        int MAX_NO_KICK = 5;
        double bufferTime = 0.4;
    }
    namespace RECALCULATE {
        //对方的反应时间
        double THEIR_RESPONSE_TIME = 0.5;
        double THEIR_CHIP_RESPONSE_TIME = 0.3;
        //传球角度误差, 角度制
        double PASS_ANGLE_ERROR = 2;
        //重算的条件
        QString recomputeCondition = "";
        //是否忽略近处的车
        double IGNORE_CLOSE_ENEMY_DIST = 1000;
        bool IGNORE_THEIR_GUARD = true;
        //无效传球点保持的最大帧数
        const int MAX_INVALID_CNT = 30;
        //保持传球点的最大帧数
        const int MAX_KEEP_PASS_CNT = 60;
        //保持selfpass分数和最终目标点的最大帧数
        const int DRIBBLE_INTERVAL = 15;
        //wang lijie add，保持直接传球的信息
        const int MAX_DIRECT_CNT = 40;
        //liu hanchuan add，保持弱侧传球的信息
        const int MAX_WEAKSIDE_CNT = 30;
    }
    bool CHIP_GETBALL_DEBUG;
    bool AGGRESSIVE_DEF = true;
    bool SIGNAL_TO_CUDA = false;
    // 判断leader拿着球的距离
    const int HOLDBALL_DIST = 200;
    //避免射门后马上改变leader
    const int MIN_CHANGE_LEADER_INTERVEL = 10;
    //改变接球车的最小间隔
    const int MIN_CHANGE_RECEIVER_INTERVAL = 30;
    // 传球失败时的截球时间差
    const int WRONG_LEADER_INTERTIME = 2;
    // 判断球在禁区前静止,ZBACK车辆可以拿球的时长  zak add
    const int ZBACK_GET_BALL_INTERTIME = 30;
    //无人持球时判断攻守状态的界限  zak add
    const int ATTACK_X = PARAM::Field::PITCH_LENGTH / 6;
    const int DEFEND_X = -PARAM::Field::PITCH_LENGTH / 6;
    // fixBuf的倍数
    double FIX_BUF_RATIO = 1;
    //射门时其他车的静态跑位点
    // const CGeoPoint STATIC_POS[4] = {CGeoPoint(PARAM::Field::PITCH_LENGTH / 4, PARAM::Field::PITCH_WIDTH / 8),
    //                                  CGeoPoint(PARAM::Field::PITCH_LENGTH / 4, -PARAM::Field::PITCH_WIDTH / 8),
    //                                  CGeoPoint(PARAM::Field::PITCH_LENGTH / 4, PARAM::Field::PITCH_WIDTH / 9),
    //                                  CGeoPoint(PARAM::Field::PITCH_LENGTH / 4, -PARAM::Field::PITCH_WIDTH / 9)};
    const CGeoPoint STATIC_POS[4] = {CGeoPoint(PARAM::Field::PITCH_LENGTH / 4, PARAM::Field::PITCH_WIDTH / 4), // mly, 2026.6.2
                                    CGeoPoint(PARAM::Field::PITCH_LENGTH / 4, -PARAM::Field::PITCH_WIDTH / 4),
                                    CGeoPoint(PARAM::Field::PITCH_LENGTH / 4, PARAM::Field::PITCH_WIDTH / 5),
                                    CGeoPoint(PARAM::Field::PITCH_LENGTH / 4, -PARAM::Field::PITCH_WIDTH / 5)};
    bool INTER_DEBUG;
    bool DOUBLE_STRIKER = true;   //wlj add, 双前锋
    bool SIDE_COUNTER = false;    //wlj add, 边路反击
    bool SHOOT_THEIR_FACE = false; //wlj add, 射对方脸换任意球
    bool NO_SHOOT = false;
    bool MESSI_DEBUG = true;
    bool REF_DEBUG = true;
    bool AREA_DEBUG = true;
    bool IS_RIGHT = false;
    bool CIRCLE_DEBUG = false;
    bool USE_MESS = true;
    bool ONLY_CHIP = false;
    bool ONLY_FLAT = false; // 4.21, mly
    bool NO_SELFPASS = false;
    bool NO_DIRECT = false;
    bool ONLY_SELFPASS = false;
    bool useZGet = false;
    bool useWeakSidePass = false;
    bool sideSelfPass = false;
    bool defendzzx = false;
    bool MidddleSelfpass = false;
    int LautaroRunThreshold = 400;
    int keepCounterCnt = 200;
    int keepTheirFaceCnt = 60;
    int dribbleKeepCnt = 0;
    double sideSelfPassDiff = 70;
    int weakSide = 0;
    int chipSolverCnt = 0;
    CGeoPoint chipReceive(-9999, -9999);
    double chipLine = -2300;
    bool forceSelfPass = false;
    // double selfPassDecay = 0.0;
    double selfPassDecayStep = 0.02;
    bool USE_SCREEN_BLOCK = false;
    const int SCREEN_BLOCK_LOCK_CYCLE = 90;

    bool USE_TRANSITION_STATES = false;
}
CMessiDecisionNew::CMessiDecisionNew()
    : cycle(0)
    , target(-9999, -9999)
    , passVel(0)
    , messiState(MessiStates::Init)
    , lastMessiState(MessiStates::Init)
    , leaderState(LeaderStates::None)
    , attackState(AttackStates::NoAttack)
    , leaderNum(-1)
    , receiverNum(-1)
    , substituteNum(-1)
    , worstNum(-1)
    , shootVelLimit(6500)
    , shootVel(0)
    , normalPassVel(0)
    , directPassVel(0)
    , needSubstitute(false)
    , leaderPos(-9999, -9999)
    , messCenter(0, 0)
    , pickupPos(0, 0)
    , receiverPos(STATIC_POS[0])
    , screenShootValid(false)
    , screenBlockEnemy(-1)
    , screenReceiverTarget(9999, 9999)
    , screenBlockLocked(false)
    , screenBlockLockCycle(-9999)
    , screenBlockReceiver(-1)
    , screenBlockLockedEnemy(-1)
    , screenBlockLockedTarget(9999, 9999)
    , DEBUG_SWITCH(false)
    , USE_CHIP_SOLVER(true)
    , CHIP_SOLVER_DEBUG(false)
    , FIX_RATIO(1.0)
    , canPass(false)
    , canShoot(false)
    , canDribble(false)
    , canDirectPass(false)
    , canKickNow(false)
    , normalCanKick(false)
    , buffer(200)
    , lastRecomputeCycle(0)
    , lastChangeReceiverCycle(-9999)
    , lastChangeLeaderCycle(-9999)
    , lastUpdateRunPosCycle(-9999)
    , lastCalculatePassCycle(-9999)
    , lastBallInZbackCycle(-9999)
    , inValidPassCnt(0)
    , inValidShootCnt(0)
    , isFlat(true)
    , messTime(0)
    , lastMessTime(0)
    , messCycle(0)
    , smallBallRound(CGeoPoint(0, 0), 500)
    , bigBallRound(CGeoPoint(0, 0), 800)
    , LautaroRound(CGeoPoint(0, 0), 500)
    , flatPassPos(CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 200, 0))
    , flatShootPos(CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 200, 0))
    , chipPassPos(CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 200, 0))
    , chipShootPos(CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 200, 0))
    , LukakuStancePos(CGeoPoint(3200, 1800))
    , isTouching(false)
    , pVision(nullptr){
        leftFlag = IS_RIGHT ? -1 : 1;
        otherPos[0] = CGeoPoint(PARAM::Field::PITCH_LENGTH / 8, PARAM::Field::PITCH_WIDTH / 4);
        otherPos[1] = CGeoPoint(PARAM::Field::PITCH_LENGTH / 8, -PARAM::Field::PITCH_WIDTH / 4);
        otherPos[2] = CGeoPoint(PARAM::Field::PITCH_LENGTH * 3 / 8, PARAM::Field::PITCH_WIDTH / 4);
        otherPos[3] = CGeoPoint(PARAM::Field::PITCH_LENGTH * 3 / 8, -PARAM::Field::PITCH_WIDTH / 4);
        sideChipPos[4] = CGeoPoint(3500, 1800);
        sideChipPos[3] = CGeoPoint(3500, 0);
        sideChipPos[2] = CGeoPoint(3500, -1800);
        sideChipPos[1] = CGeoPoint(4500, -2400);
        sideChipPos[0] = CGeoPoint(3900, -1300);
        finalSelfPassPosCandidates.push_back(CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-buffer, PARAM::Field::PENALTY_AREA_WIDTH/2.0+buffer)); //LeftPenalty
        finalSelfPassPosCandidates.push_back(CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-buffer, 0));   //MiddlePenalty
        finalSelfPassPosCandidates.push_back(CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-buffer, -PARAM::Field::PENALTY_AREA_WIDTH/2.0-buffer));  //RightPenalty
        ZSS::ZParamManager::instance()->loadParam(MESSI_DEBUG, "MessiNew/MessiDebug", true);
        ZSS::ZParamManager::instance()->loadParam(REF_DEBUG, "MessiNew/RefDebug", true);
        ZSS::ZParamManager::instance()->loadParam(NO_SHOOT, "MessiNew/NoShoot", false);
        ZSS::ZParamManager::instance()->loadParam(AREA_DEBUG, "MessiNew/areaDebug", true);
        ZSS::ZParamManager::instance()->loadParam(PASS::DIRECT_PASS_THRESHOLD, "MessiNew/directThreshold", 0.95);
        ZSS::ZParamManager::instance()->loadParam(PASS::WEAK_PASS_THRESHOLD, "MessiNew/weakThreshold", 1);
        ZSS::ZParamManager::instance()->loadParam(IS_RIGHT, "ZAlert/IsRight", false);
        ZSS::ZParamManager::instance()->loadParam(CIRCLE_DEBUG, "MessiNew/circleDebug", false);
        ZSS::ZParamManager::instance()->loadParam(USE_MESS, "MessiNew/useMess", true);
        ZSS::ZParamManager::instance()->loadParam(ONLY_CHIP, "MessiNew/onlyChip", false);
        ZSS::ZParamManager::instance()->loadParam(ONLY_FLAT, "MessiNew/onlyFlat", false);
        ZSS::ZParamManager::instance()->loadParam(NO_SELFPASS, "MessiNew/noSelfPass", false);
        ZSS::ZParamManager::instance()->loadParam(NO_DIRECT, "MessiNew/noDirect", false);
        ZSS::ZParamManager::instance()->loadParam(ONLY_SELFPASS, "MessiNew/onlySelfPass", false);
        ZSS::ZParamManager::instance()->loadParam(PASS::CHOOSE_FLAT_DIFF, "MessiNew/chooseFlatDiff", 0);
        ZSS::ZParamManager::instance()->loadParam(PASS::CHOOSE_SELFPASS_DIFF, "MessiNew/chooseSelfPassDiff", 5);
        ZSS::ZParamManager::instance()->loadParam(USE_CHIP_SOLVER, "MessiNew/useChipSolver", true);
        ZSS::ZParamManager::instance()->loadParam(AGGRESSIVE_DEF, "MessiNew/aggressiveDef", false);
        ZSS::ZParamManager::instance()->loadParam(shootVelLimit, "MessiNew/shootVelLimit", 6500);
        ZSS::ZParamManager::instance()->loadParam(DOUBLE_STRIKER, "MessiNew/DOUBLE_STRIKER", false);
        ZSS::ZParamManager::instance()->loadParam(keepLeaderState, "MessiNew/keepLeaderState", false);
        ZSS::ZParamManager::instance()->loadParam(SIDE_COUNTER, "MessiNew/SIDE_COUNTER", false);
        ZSS::ZParamManager::instance()->loadParam(goalieNum, "MessiNew/ourGoalie", 1);
        ZSS::ZParamManager::instance()->loadParam(SHOOT_THEIR_FACE, "MessiNew/shootTheirFace", false);
        ZSS::ZParamManager::instance()->loadParam(PASS::SHOOT_THEIR_FACE_THRESHOLD, "MessiNew/shootTheirFaceThreshold", 70);
        ZSS::ZParamManager::instance()->loadParam(messWaitTime, "MessiNew/messWaitTime", 60);
        ZSS::ZParamManager::instance()->loadParam(sideMessLine, "MessiNew/sideMessLine", 3500);
        ZSS::ZParamManager::instance()->loadParam(useZGet,"MessiNew/USE_ZGET", false);
        ZSS::ZParamManager::instance()->loadParam(useWeakSidePass,"MessiNew/useWeakSidePass", false);
        ZSS::ZParamManager::instance()->loadParam(sideSelfPass,"MessiNew/SIDE_SELFPASS", false);
        ZSS::ZParamManager::instance()->loadParam(sideSelfPassDiff,"MessiNew/sideSelfPassDiff", 75);
        ZSS::ZParamManager::instance()->loadParam(defendzzx,"MessiNew/defendzzx", false);
        ZSS::ZParamManager::instance()->loadParam(MidddleSelfpass,"MessiNew/MidddleSelfpass", false);
        ZSS::ZParamManager::instance()->loadParam(PASS::WEAK_PASS_LINE, "MessiNew/weakPassLine", -2300);
        ZSS::ZParamManager::instance()->loadParam(PASS::WEAK_PASS_SIDE, "MessiNew/weakPassSide", 1500);
        ZSS::ZParamManager::instance()->loadParam(chipLine, "MessiNew/chipLine", -2300);
        ZSS::ZParamManager::instance()->loadParam(selfPassDecayStep, "MessiNew/selfPassDecayStep", 0.02);
        ZSS::ZParamManager::instance()->loadParam(USE_SCREEN_BLOCK, "MessiNew/USE_SCREEN_BLOCK", false);
        ZSS::ZParamManager::instance()->loadParam(selfpassTestMode, "SelfPass/testMode", false);

        ZSS::ZParamManager::instance()->loadParam(selfpassTestMode, "SelfPass/testMode", false);
        ZSS::ZParamManager::instance()->loadParam(USE_TRANSITION_STATES, "MessiNew/USE_TRANSITION_STATES", false);

    }

void CMessiDecisionNew::generateAttackDecision()
{               
    //更新视觉
    registerVision(vision);
    //更新cycle
    updateCycle();
    // 判断攻守状态
    // judgeState();
    // 更复杂的攻守状态以及过渡状态的状态机judgeTransitionState(), by dhh 2026
    if(!USE_TRANSITION_STATES) judgeState();
    else judgeTransitionState();
    // 处理GC指令
    processGCCommand();
    // 选择leader
    chooseLeader();
    // wang lijie add 2023.1.5 计算进攻的状态，压制性进攻还是防守反击
    judgeAttackState();
    // 计算射门点、传球点等信息   //wanglijie note 2023.1.21 receiverpos and other's running pos included
    generateTarget();
    // 判断leader状态
    judgeLeaderState();
    // 一高一快双前锋
    judgeOneHighOneFast();
    // 边路反击
    judgeSideCounter();
    //选择替换车
    chooseSubstitution();
    // 打印debug信息
    showDebug();
}

//wang lijie notes, 判断攻守状态
void CMessiDecisionNew::judgeState()
{   
    
    //wang lijie add
    string ballStatus = ZSkillUtils::instance()->getBallStatus();
    bool ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");
    bool theirBall = (ballStatus == "Their" || ballStatus == "TheirHolding");
    bool both = (ballStatus == "Both" || ballStatus == "BothHolding");
    // 解决传球失败时错误的匹配 wang lijie add
    if ((messiState == MessiStates::Attack) && ZSkillUtils::instance()->getOurInterTime(leaderNum) - ZSkillUtils::instance()->getOurBestInterTime() > WRONG_LEADER_INTERTIME
             && !Utils::InOurPenaltyArea(pVision->ourPlayer(ZSkillUtils::instance()->getOurBestPlayer()).Pos(), 500) ) {
        messiState = MessiStates::Defend;
        return;
    }
    // fix状态，用于挑球时避免错误判断，优先级最高
    static int fixBuf = 0;
    if(messiState!=MessiStates::Fix){
        fixBuf = 0;
    }
    // 球在飞行中
    if (fixBuf > 0)
    {
        // 挑球预测模块计算出球落点, 且球落点在场内, 按照正常状态处理
        if (USE_CHIP_SOLVER && pVision->ball().ChipBallState() && Utils::IsInField(pVision->ball().SecondChipPos()))
            fixBuf = 0;
        else {
            fixBuf--;
            messiState = MessiStates::Fix;
            return;
        }
    }
    // 当挑球时，启动fix状态
    else if (RobotSensor::Instance()->IsKickerOn(leaderNum) == IS_CHIP_KICK_ON && leaderState != LeaderStates::Dribble) {
        messiState = MessiStates::Fix;
        double fixTime = BallModel::instance()->chipJumpTime(passVel);
        fixBuf = static_cast<int>(fixTime * PARAM::Vision::FRAME_RATE * FIX_RATIO);
    }
    // 非fix情况，按照正常状态处理 wang lijie corrects
    else{
        static int changeCount = 0;
        static MessiState lastTemp = MessiStates::Defend;
        static MessiState temp = MessiStates::Defend;
        //所有状态机的判断
        const PlayerVisionT& enemy = pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer());
        bool enemyHoldBall = (enemy.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, enemy.Dir())).dist(pVision->ball().Pos()) < HOLDBALL_DIST;
        const PlayerVisionT& leader = pVision->ourPlayer(leaderNum);
        bool leaderHoldBall = (leader.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, leader.Dir())).dist(pVision->ball().Pos()) < HOLDBALL_DIST;
        bool leaderInfrared = RobotSensor::Instance()->IsInfraredOn(leaderNum);
        bool isChipState = pVision->ball().ChipBallState() && Utils::IsInField(pVision->ball().SecondChipPos());
        if ((DefenceSquence::Instance()->attackerAmount() < 2 && pVision->ball().X() > ATTACK_X) && !isChipState) {
            temp = MessiStates::Attack;
        } else if (DefenceSquence::Instance()->attackerAmount() > 1 && pVision->ball().X() < 0) {
            temp = MessiStates::Defend;
        } else if((ourBall || ((leaderHoldBall || leaderInfrared) && !enemyHoldBall)) && !isChipState){
            temp = MessiStates::Attack;
        } else if(theirBall || enemyHoldBall) {
            temp = MessiStates::Defend;
        } else {
            if(pVision->ball().X() > ATTACK_X)
                temp = MessiStates::Attack;
            else if(pVision->ball().X() < DEFEND_X)
                temp = MessiStates::Defend;
            else
                temp = messiState;
        }
        //状态机持续时间大于5帧，跳转
        if (lastTemp != temp) {
            changeCount = 0;
        }
        else {
            changeCount++;
        }

        if(!pVision->ball().Valid()){
            changeCount = 0;
        }

        if(messiState == MessiStates::Fix){
            messiState = ourBall ? MessiStates::Attack : MessiStates::Defend;
            changeCount = 0;
        }
        //测试时候出现状态跳转过慢情况，此处减小PASS状态跳转持续时间
        else if (temp == MessiStates::Attack && changeCount >= 15) {
            messiState = MessiStates::Attack;
            changeCount = 0;
        }
        else if (temp == MessiStates::Defend && changeCount > 5 && leaderState != LeaderStates::Dribble) {
            messiState = MessiStates::Defend;
            changeCount = 0;
        }
        lastTemp = temp;
    }
    //wang lijie add, new messistate: Mess
    if(USE_MESS){
        judgeChaoticSituation();
    }
    if(SIDE_COUNTER){
        judgeSideCounter();
    }
    //wang lijie add, 防守反击的状态保持
    if(lastMessiState == MessiStates::Counter && messiState == cycle && cycle - lastCounterCycle <= keepCounterCnt){
        messiState = MessiStates::Counter;
        return;
    }
    else{
        lastCounterCycle = cycle;
    }
    lastMessiState = messiState;
}

void CMessiDecisionNew::judgeTransitionState()
{
    // 攻防转换版状态机：
    // 1. Fix 仍然保持最高优先级，用来处理我方挑球后视觉短暂不稳定的问题。
    // 2. 非 Fix 状态下，不再只用一个 if-else 直接判 Attack/Defend，而是按当前 messiState 分 case。
    // 3. 正常转换先判 temp，再按 from->to 的专属稳定帧数更新 nextState：
    //    D->A 15, D->TA 7, TA->D 5, TA->A 8, A->D 5, A->KD 5, KD->D 5, KD->A 8。
    static int fixBuf = 0;
    static int defendToAttackCount = 0;
    static int defendToTuchelAttackCount = 0;
    static int tuchelAttackToDefendCount = 0;
    static int tuchelAttackToAttackCount = 0;
    static int attackToDefendCount = 0;
    static int attackToKloppDefenseCount = 0;
    static int kloppDefenseToDefendCount = 0;
    static int kloppDefenseToAttackCount = 0;
    static MessiState temp = MessiStates::Defend;
    enum {
        KloppNone = 0,
        KloppRecoverShape,
        KloppCounterPress
    };
    static int kloppDefenseMode = KloppNone;

    string ballStatus = ZSkillUtils::instance()->getBallStatus();
    bool ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");
    bool ourHolding = (ballStatus == "OurHolding");
    bool theirBall = (ballStatus == "Their" || ballStatus == "TheirHolding");
    bool theirHolding = (ballStatus == "TheirHolding");

    const PlayerVisionT& enemy = pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer());
    const PlayerVisionT& leader = pVision->ourPlayer(leaderNum);
    bool enemyHoldBall = (enemy.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, enemy.Dir())).dist(pVision->ball().Pos()) < HOLDBALL_DIST;
    bool leaderHoldBall = (leader.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, leader.Dir())).dist(pVision->ball().Pos()) < HOLDBALL_DIST;

    if (enemyHoldBall && leaderHoldBall) {
        if (ourHolding) {
            enemyHoldBall = false;
        }
        else if (theirHolding) {
            leaderHoldBall = false;
        }
        else if (ourBall) {
            enemyHoldBall = false;
        }
        else if (theirBall) {
            leaderHoldBall = false;
        }
    }

    // Fix 只由我方挑球触发。进入 Fix 后，如果 chip solver 已经给出合法落点，就提前退出 Fix；
    // 否则按预计飞行时间冻结状态，避免球在空中时被地面控球/截球判据误判。
    if (messiState != MessiStates::Fix) {
        fixBuf = 0;
    }
    if (fixBuf > 0) {
        if (USE_CHIP_SOLVER && pVision->ball().ChipBallState() && Utils::IsInField(pVision->ball().SecondChipPos())) {
            fixBuf = 0;
        } else {
            fixBuf--;
            messiState = MessiStates::Fix;
            return;
        }
    } else if (RobotSensor::Instance()->IsKickerOn(leaderNum) == IS_CHIP_KICK_ON && leaderState != LeaderStates::Dribble) {
        messiState = MessiStates::Fix;
        double fixTime = BallModel::instance()->chipJumpTime(passVel);
        fixBuf = static_cast<int>(fixTime * PARAM::Vision::FRAME_RATE * FIX_RATIO);
    } else {
        bool leaderInfrared = RobotSensor::Instance()->IsInfraredOn(leaderNum);
        bool isChipState = pVision->ball().ChipBallState() && Utils::IsInField(pVision->ball().SecondChipPos());

        // 老 judgeState 的四个核心优先级，后面所有过渡态都是围绕这四个条件做“扩展”，
        // 而不是另起一套完全独立的 counter candidate。
        int attackerAmount = DefenceSquence::Instance()->attackerAmount();
        // P1: 球已经到前场，且对方进攻人数少，直接认为可以进入常规进攻。
        bool attackByFrontField = (attackerAmount < 2 && pVision->ball().X() > ATTACK_X) && !isChipState;
        // P2: 对方进攻人数很多且球在我方半场，直接防守。这里从老代码的 >1 放宽到 >3，
        // 给 2/3 人压上但 danger 不高的场景留出 KloppDefense/TuchelAttack 的过渡空间。
        bool defendByBackField = attackerAmount > 3 && pVision->ball().X() < DEFEND_X;
        // P3: 双方几何hold冲突时已先按全局球权消解。
        bool attackByPossession = (ourBall || ((leaderHoldBall || leaderInfrared) && !enemyHoldBall)) && !isChipState;
        // P4: 对方控球/近似控球。
        bool defendByPossession = theirBall || enemyHoldBall;
        // 老逻辑兜底项：四个高优先级都不明显时，只看球的纵向位置。
        bool attackByBallX = pVision->ball().X() > ATTACK_X;
        bool defendByBallX = pVision->ball().X() < DEFEND_X;

        // 下面这些是过渡态额外需要的输入。注意：当前文件的大多数攻防判断都默认 +X 是我方进攻方向；
        // 如果之后要支持左右换边不归一化，需要把这些 X 判据和上面的 P1/P2/P3/P4 一起统一处理。
        const CGeoPoint ballPos = pVision->ball().Pos();
        const int dangerAmount = DefenceSquence::Instance()->dangerAmount();
        const int ourBestPlayer = ZSkillUtils::instance()->getOurBestPlayer();
        const int theirBestPlayer = ZSkillUtils::instance()->getTheirBestPlayer();
        const double ourBestInterTime = ZSkillUtils::instance()->getOurInterTime(ourBestPlayer);
        const double theirBestInterTime = ZSkillUtils::instance()->getTheirInterTime(theirBestPlayer);
        const bool ourBestValid = pVision->ourPlayer(ourBestPlayer).Valid();
        const bool theirBestValid = pVision->theirPlayer(theirBestPlayer).Valid();
        // loose ball 场景：我方最快车明显先到，才允许从防守主动进入 TuchelAttack。
        const bool ourBestReachFirst = ourBestValid && theirBestValid && ourBestInterTime + 0.20 < theirBestInterTime;
        // 对方最快车明显先到只作为四个老优先级都 miss 后的回退依据，不能压过 P1/P2/P3/P4。
        const bool theirBestReachFirst = ourBestValid && theirBestValid && theirBestInterTime + 0.20 < ourBestInterTime;
        // loose ball 场景：双方第一点接近，不能直接当作我方优势，只能结合球周围人数判断。
        const bool firstTouchContested = ourBestValid
                                         && theirBestValid
                                         && ourBestInterTime + 0.50 >= theirBestInterTime
                                         && theirBestInterTime + 0.50 >= ourBestInterTime;
        // 球已经在禁区附近时，优先保证清险，不用 loose-ball 反击逻辑冒险。
        const bool ballInOurDanger = Utils::InOurPenaltyArea(ballPos, 1000);

        int ourNearBall = 0;
        int enemyNearBall = 0;
        int frontSupportNum = 0;
        int wideSupportNum = 0;
        for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if (pVision->ourPlayer(i).Valid() && i != goalieNum) {
                const CGeoPoint ourPos = pVision->ourPlayer(i).Pos();
                if (ourPos.dist(ballPos) < 400) {
                    ourNearBall++;
                }
                // TuchelAttack 的目标不是立刻进攻，而是先让前面至少有人。
                // frontSupport 要求：非 leader、在球前方 800mm 以上、至少进入我方后场偏前区域，且不站进禁区。
                if (i != leaderNum
                    && ourPos.x() > ballPos.x() + 800
                    && ourPos.x() > -PARAM::Field::PITCH_LENGTH / 6
                    && !Utils::InOurPenaltyArea(ourPos, 500)) {
                    frontSupportNum++;
                }
                // wideSupport 要求：非 leader、在球前方 800mm 以上，同时拉到宽度 1/4 pitch 外侧。
                // 这里不要求它必须很靠前，因为边路接应本质上是给转移/出球方向。
                if (i != leaderNum
                    && ourPos.x() > ballPos.x() + 800
                    && fabs(ourPos.y()) > PARAM::Field::PITCH_WIDTH / 4
                    && !Utils::InOurPenaltyArea(ourPos, 500)) {
                    wideSupportNum++;
                }
            }
            if (pVision->theirPlayer(i).Valid()) {
                const CGeoPoint enemyPos = pVision->theirPlayer(i).Pos();
                if (enemyPos.dist(ballPos) < 500) {
                    enemyNearBall++;
                }
            }
        }
        // opponentPressureLow 表示我方持球/第一点附近压力不大：
        // 球边对手少，同时 danger 数不高，允许先组织由守转攻。
        bool opponentPressureLow = enemyNearBall <= 2;
        // P1 的延伸：球在前场，但对方 attackerAmount 是 2/3。
        // 这时不直接进 Attack，而是先进入 TuchelAttack，补接应/站位后再看能不能正式打。
        bool frontFieldTuchelAttack = !attackByFrontField && pVision->ball().X() > 0 && !isChipState
                                      && attackerAmount >= 2 && attackerAmount <= 3 && dangerAmount < 2;
        // P2 放宽后的补偿：球在后场但没有触发“必须防守”，如果我方持球且压力低，
        // 进入 TuchelAttack，让前场和边路先跑出来，而不是马上因为我方控球直接切 Attack。
        bool backFieldPossessionTuchelAttack = !defendByBackField && pVision->ball().X() < 0
                                               && attackByPossession && opponentPressureLow;
        // P3 的收紧版：只有前场持球，且没有被 P1/P2 抢走优先级，才从 Defend 直接进 Attack。
        bool frontFieldPossessionAttack = !defendByBackField
                                          && pVision->ball().X() > ATTACK_X && attackByPossession;
        // 攻转守准备态：球在我方半场，对方 attackerAmount 是 2/3 且 danger 不高。
        // 这不是直接防守，而是看到对方有推进趋势时，先让队形进入回防/压迫准备。
        bool backFieldKloppDefense = !defendByBackField && pVision->ball().X() < 0
                                      && attackerAmount >= 2 && attackerAmount <= 3 && dangerAmount < 2;
        // 攻转守准备态的另一类：前场被断后，如果球边至少还有一个我方球员，优先进入反抢准备。
        // 只有对面明确 holding ball 时才反抢，避免 loose ball / 预测球权不清楚时 helper 找不到明确压迫对象。
        bool theirHoldingPossession = theirHolding || enemyHoldBall;
        bool frontFieldCounterPressKloppDefense = !defendByBackField && !attackByPossession
                                                  && theirHoldingPossession && pVision->ball().X() > 0
                                                  && ourNearBall >= 1;
        // 进攻时被偷家：对面已经在危险区制造 danger，且不是大规模压上，而是少数车持球/预计先到球。
        // 这类不是普通攻转守准备，应该回到 Defend。这里按 X 方向判断后场，用 pitch length 而不是 pitch width。
        bool backDoorDefend = pVision->ball().X() < -PARAM::Field::PITCH_LENGTH / 6
                              && dangerAmount >= 1 && attackerAmount <= 2 && (enemyHoldBall || theirBestReachFirst);
        // TuchelAttack 内允许 attackerAmount 在 3/4 间抖动：4 人但 danger 不高时继续保持过渡态，
        // 避免刚跑出边路/前压点就因为人数统计跳变被拉回 Defend。
        bool tuchelAcceptFourAttackers = attackerAmount == 4 && dangerAmount < 2;
        // KloppDefense -> Defend 第一类：P2 重新成立、danger 变高，或者出现偷家，直接落防守。
        bool kloppHardDefend = defendByBackField || dangerAmount >= 2 || backDoorDefend;
        // KloppDefense -> Defend 第二类：前三优先级都没触发，但 P4 对方持球成立，且球已经进到我方后场。
        bool kloppBackFieldPossessionDefend = !attackByFrontField && !defendByBackField && !attackByPossession
                                              && defendByPossession && pVision->ball().X() < 0;
        // KloppDefense 的回进攻条件之一：P1 成立，且不是明确的前场反抢场景。
        bool kloppFrontFieldAttack = attackByFrontField && !frontFieldCounterPressKloppDefense;
        // TuchelAttack -> Attack 的后场条件：我方仍然持球、压力低，而且已经跑出了前场点和边路点。
        // 这对应“先进入过渡态创造接应，再正式进入进攻”的设想。
        bool backFieldTuchelToAttack = !attackByFrontField && !defendByBackField
                                        && pVision->ball().X() < 0 && attackByPossession
                                        && opponentPressureLow && frontSupportNum >= 1 && wideSupportNum >= 1;
        // 四个老优先级都 miss 时才进入 loose ball 分支；如果球权已经明显在对面，直接按 P4 防守。
        bool fourPriorityMiss = !attackByFrontField && !defendByBackField && !attackByPossession && !defendByPossession;
        // loose ball 的守转攻：球不危险、对面压力低，我方第一点更好，或双方第一点接近但我方球边人数不亏。
        // 这块先保持保守，因为它最容易把“丢失球权”误判成“反击机会”。
        bool looseBallTuchelAttack = fourPriorityMiss && !isChipState && !ballInOurDanger && opponentPressureLow
                                     && (ourBestReachFirst || (firstTouchContested && ourNearBall >= enemyNearBall));
        // KloppDefense 里的 loose ball：我方第一点明显占优且球不危险，可以结束反抢准备回进攻。
        bool looseBallKloppAttack = fourPriorityMiss && !isChipState && !ballInOurDanger && pVision->ball().X() > 0
                                    && (ourBestReachFirst || (firstTouchContested && ourNearBall >= enemyNearBall));
        // KloppDefense 里的 loose ball：对方第一点更好，或双方接近但球边人数吃亏，应该落防守。
        bool looseBallKloppDefend = fourPriorityMiss && !isChipState
                                    && (ballInOurDanger || pVision->ball().X() < 0)
                                    && (theirBestReachFirst || (firstTouchContested && enemyNearBall > ourNearBall));

        MessiState nextState = messiState;
        temp = messiState;
        int nextKloppDefenseMode = kloppDefenseMode;
        auto resetTransitionCounts = [&]() {
            defendToAttackCount = 0;
            defendToTuchelAttackCount = 0;
            tuchelAttackToDefendCount = 0;
            tuchelAttackToAttackCount = 0;
            attackToDefendCount = 0;
            attackToKloppDefenseCount = 0;
            kloppDefenseToDefendCount = 0;
            kloppDefenseToAttackCount = 0;
        };
        auto transitionReady = [&](int& transitionCount, const int threshold) {
            if(!pVision->ball().Valid()){
                transitionCount = 0;
                return false;
            }
            transitionCount++;
            return transitionCount >= threshold;
        };

        switch (messiState) {
        case MessiStates::Init:
        case MessiStates::Mess:
            // Init/Mess 暂时照搬老 judgeState：先按四个优先级算 temp，再用稳定帧数真正落状态。
            if (attackByFrontField) {
                temp = MessiStates::Attack;
            }
            else if (defendByBackField) {
                temp = MessiStates::Defend;
            }
            else if (attackByPossession) {
                temp = MessiStates::Attack;
            }
            else if (defendByPossession) {
                temp = MessiStates::Defend;
            }
            else {
                if (attackByBallX)
                    temp = MessiStates::Attack;
                else if (defendByBallX)
                    temp = MessiStates::Defend;
                else
                    temp = messiState;
            }

            if(!pVision->ball().Valid()){
                resetTransitionCounts();
            }
            else if (temp == MessiStates::Attack) {
                defendToAttackCount++;
                attackToDefendCount = 0;
            }
            else if (temp == MessiStates::Defend) {
                attackToDefendCount++;
                defendToAttackCount = 0;
            }

            if (temp == MessiStates::Attack && defendToAttackCount >= 15) {
                nextState = MessiStates::Attack;
                resetTransitionCounts();
            }
            else if (temp == MessiStates::Defend && attackToDefendCount > 5 && leaderState != LeaderStates::Dribble) {
                nextState = MessiStates::Defend;
                resetTransitionCounts();
            }
            break;
        case MessiStates::Defend:
            // 防守态只关心“什么时候可以向进攻方向释放”：
            // 明确的前场优势直接进 Attack；不够明确但有反击准备价值的，先进 TuchelAttack。
            if (attackByFrontField) {
                temp = MessiStates::Attack;
            }
            else if (frontFieldTuchelAttack || backFieldPossessionTuchelAttack) {
                temp = MessiStates::TuchelAttack;
            }
            else if (frontFieldPossessionAttack) {
                temp = MessiStates::Attack;
            }
            else if (looseBallTuchelAttack) {
                temp = MessiStates::TuchelAttack;
            }
            else {
                temp = MessiStates::Defend;
            }

            // Defend -> Attack: 15; Defend -> TuchelAttack: 7.
            if (temp == MessiStates::Attack && transitionReady(defendToAttackCount, 15)) {
                nextState = MessiStates::Attack;
                kloppDefenseMode = KloppNone;
                resetTransitionCounts();
            }
            else if (temp == MessiStates::TuchelAttack && transitionReady(defendToTuchelAttackCount, 7)) {
                nextState = MessiStates::TuchelAttack;
                kloppDefenseMode = KloppNone;
                resetTransitionCounts();
            }
            else if (temp == MessiStates::Defend) {
                resetTransitionCounts();
            }
            break;
        case MessiStates::Attack:
            // 进攻态只关心“什么时候要收”：对方已经形成明确后场威胁就切 Defend；
            // 威胁还没到必须防守，但对方有 2/3 人压上时，先进入 KloppDefense 做攻转守准备。
            if (ZSkillUtils::instance()->getOurInterTime(leaderNum) - ZSkillUtils::instance()->getOurBestInterTime() > WRONG_LEADER_INTERTIME
                    && !Utils::InOurPenaltyArea(pVision->ourPlayer(ZSkillUtils::instance()->getOurBestPlayer()).Pos(), 500)) {
                resetTransitionCounts();
                messiState = MessiStates::Defend;
                kloppDefenseMode = KloppNone;
                return;
            }
            else {
                if (defendByBackField && !attackByFrontField) {
                    temp = MessiStates::Defend;
                }
                else if (backDoorDefend && !attackByFrontField) {
                    temp = MessiStates::Defend;
                }
                else if (backFieldKloppDefense && !attackByFrontField) {
                    temp = MessiStates::KloppDefense;
                    nextKloppDefenseMode = KloppRecoverShape;
                }
                else if (frontFieldCounterPressKloppDefense) {
                    temp = MessiStates::KloppDefense;
                    nextKloppDefenseMode = KloppCounterPress;
                }
                else if (defendByPossession && !attackByFrontField && !defendByBackField && !attackByPossession) {
                    temp = MessiStates::Defend;
                }
                else if (defendByBallX && !attackByFrontField && !defendByBackField && !attackByPossession && !defendByPossession) {
                    temp = MessiStates::Defend;
                }
                else {
                    temp = MessiStates::Attack;
                }

                // Attack -> Defend: 5; Attack -> KloppDefense: 5.
                if (temp == MessiStates::Defend && transitionReady(attackToDefendCount, 5)) {
                    nextState = MessiStates::Defend;
                    kloppDefenseMode = KloppNone;
                    resetTransitionCounts();
                }
                else if (temp == MessiStates::KloppDefense && transitionReady(attackToKloppDefenseCount, 5)) {
                    nextState = MessiStates::KloppDefense;
                    kloppDefenseMode = nextKloppDefenseMode == KloppNone ? KloppRecoverShape : nextKloppDefenseMode;
                    resetTransitionCounts();
                }
                else if (temp == MessiStates::Attack) {
                    resetTransitionCounts();
                }
            }
            break;
        case MessiStates::Fix:
            // Fix 结束后的兜底：球权在我方回进攻，否则回防守。真正的细分转换交给下一帧状态机。
            nextState = ourBall ? MessiStates::Attack : MessiStates::Defend;
            kloppDefenseMode = KloppNone;
            resetTransitionCounts();
            break;
        case MessiStates::TuchelAttack:
            // TuchelAttack 是由守转攻准备态，不等于 Attack：
            // 回退条件仍尊重 P2/P4；升级到 Attack 需要前场直接优势，或后场已经跑出前场+边路接应。
            if (defendByBackField && !tuchelAcceptFourAttackers && !attackByFrontField) {
                temp = MessiStates::Defend;
            }
            else if (defendByPossession && pVision->ball().X() < 0 && !attackByFrontField && !defendByBackField && !attackByPossession) {
                temp = MessiStates::Defend;
            }
            else if (backFieldTuchelToAttack || attackByFrontField) {
                temp = MessiStates::Attack;
            }
            // 只有四个老优先级都没有给出明确方向时，才让“对方稳定先到球”把 TuchelAttack 拉回 Defend。
            else if (fourPriorityMiss) {
                if(!pVision->ball().Valid()){
                    resetTransitionCounts();
                }
                else if (theirBestReachFirst) {
                    temp = MessiStates::Defend;
                }
                else {
                    temp = MessiStates::TuchelAttack;
                }
            }
            else {
                temp = MessiStates::TuchelAttack;
            }

            // TuchelAttack -> Defend: 5; TuchelAttack -> Attack: 8.
            if (temp == MessiStates::Defend && transitionReady(tuchelAttackToDefendCount, 5)) {
                tuchelAttackToAttackCount = 0;
                nextState = MessiStates::Defend;
                kloppDefenseMode = KloppNone;
                resetTransitionCounts();
            }
            else if (temp == MessiStates::Attack && transitionReady(tuchelAttackToAttackCount, 8)) {
                tuchelAttackToDefendCount = 0;
                nextState = MessiStates::Attack;
                kloppDefenseMode = KloppNone;
                resetTransitionCounts();
            }
            else if (temp == MessiStates::TuchelAttack) {
                resetTransitionCounts();
            }
            else if (temp == MessiStates::Defend) {
                tuchelAttackToAttackCount = 0;
            }
            else if (temp == MessiStates::Attack) {
                tuchelAttackToDefendCount = 0;
            }
            break;
        case MessiStates::KloppDefense:
            // KloppDefense 是攻转守准备态，内部再分两种：
            // RecoverShape: 先落位，P1 重新成立时可以较顺畅回 Attack。
            // CounterPress: 前场被断后的反抢，优先看是否抢回/二点球，而不是被 P1 直接拉回 Attack。
            if (kloppDefenseMode == KloppCounterPress) {
                if (kloppHardDefend) {
                    temp = MessiStates::Defend;
                }
                else if (frontFieldPossessionAttack) {
                    temp = MessiStates::Attack;
                }
                else if (looseBallKloppAttack) {
                    temp = MessiStates::Attack;
                }
                else if (kloppBackFieldPossessionDefend || looseBallKloppDefend) {
                    temp = MessiStates::Defend;
                }
                else if (kloppFrontFieldAttack) {
                    temp = MessiStates::Attack;
                }
                else {
                    temp = MessiStates::KloppDefense;
                }
            }
            else {
                if (kloppFrontFieldAttack) {
                    temp = MessiStates::Attack;
                }
                else if (kloppHardDefend) {
                    temp = MessiStates::Defend;
                }
                else if (frontFieldPossessionAttack) {
                    temp = MessiStates::Attack;
                }
                else if (kloppBackFieldPossessionDefend) {
                    temp = MessiStates::Defend;
                }
                else if (looseBallKloppAttack) {
                    temp = MessiStates::Attack;
                }
                else if (looseBallKloppDefend) {
                    temp = MessiStates::Defend;
                }
                else {
                    temp = MessiStates::KloppDefense;
                }
            }

            // KloppDefense -> Defend: 5; KloppDefense -> Attack: 8.
            if (temp == MessiStates::Defend && transitionReady(kloppDefenseToDefendCount, 5)) {
                kloppDefenseToAttackCount = 0;
                nextState = MessiStates::Defend;
                kloppDefenseMode = KloppNone;
                resetTransitionCounts();
            }
            else if (temp == MessiStates::Attack && transitionReady(kloppDefenseToAttackCount, 8)) {
                kloppDefenseToDefendCount = 0;
                nextState = MessiStates::Attack;
                kloppDefenseMode = KloppNone;
                resetTransitionCounts();
            }
            else if (temp == MessiStates::KloppDefense) {
                resetTransitionCounts();
            }
            else if (temp == MessiStates::Defend) {
                kloppDefenseToAttackCount = 0;
            }
            else if (temp == MessiStates::Attack) {
                kloppDefenseToDefendCount = 0;
            }
            break;
        default:
            break;
        }

        messiState = nextState;
    }

    if(USE_MESS){
        judgeChaoticSituation();
    }
    lastMessiState = messiState;
}


//wang lijie notes, 判断混乱状态
void CMessiDecisionNew::judgeChaoticSituation(){
    // ball in the air
    if(messiState == MessiStates::Fix){
        return;
    }
    CGeoPoint ballPosition = pVision->ball().Pos();
    smallBallRound.setCenter(ballPosition);
    bigBallRound.setCenter(ballPosition);
    int smallMessNum = 0;
    int bigMessNum = 0;
    int ourBigMessNum = 0;
    int ourSmallMessNum = 0;
    int theirSmallMessNum = 0;
    int theirBigMessNum = 0;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(pVision->ourPlayer(i).Valid()){
            CGeoPoint ourPlayerPos = pVision->ourPlayer(i).Pos();
            if(smallBallRound.inRound(ourPlayerPos)){
                ourSmallMessNum++;
            }
            if(bigBallRound.inRound(ourPlayerPos)){
                ourBigMessNum++;
            }
        }
        if(pVision->theirPlayer(i).Valid()){
            CGeoPoint theirPlayerPos = pVision->theirPlayer(i).Pos();
            if(smallBallRound.inRound(theirPlayerPos)){
                theirSmallMessNum++;
            }
            if(bigBallRound.inRound(theirPlayerPos)){
                theirBigMessNum++;
            }
        }
    }
    smallMessNum = ourSmallMessNum + theirSmallMessNum;
    bigMessNum = ourBigMessNum + theirBigMessNum;
    bool suitableBallPos = false;
    if(divideArea(ballPosition)==middleSideWayArea||divideArea(ballPosition)==frontSideWayArea){
        suitableBallPos = true;
    }
    if(suitableBallPos){
        if(ourSmallMessNum>=2&&theirSmallMessNum>=2){
            messTime++;
        }
        else if(bigMessNum>=5&&ourBigMessNum>=2&&theirBigMessNum>=2){
            messTime++;
        }
        else if(pVision->ball().Pos().x() >= sideMessLine && pVision->ourPlayer(leaderNum).Pos().x() >= sideMessLine && !canShoot){
            messTime++;
        }
    }
    if(messTime>=5&&(messTime - lastMessTime)==1){
        messiState = MessiStates::Mess;
    }
    else if(messTime>=5&&(messTime - lastMessTime)==0){
        messCycle++;
    }
    if(messCycle>=5){
        messTime = 0;
        messCycle = 0;
    }
    if(messiState == MessiStates::Mess){
        messCenter = pVision->ball().Pos();
    }
    lastMessTime = messTime;
}

//wang lijie notes, 处理裁判盒指令
void CMessiDecisionNew::processGCCommand()
{
    // zak add: substitution judgement
    // if(messiState == MessiStates::Defend) // trick: if defending, wait for autoref to stop the game
    //     needSubstitute = false;
    // else if(pVision->getValidNum() + 1 > RefereeBoxInterface::Instance()->getMaxPlayer())
    if(pVision->getValidNum() + 1 > RefereeBoxInterface::Instance()->getMaxPlayer())
        needSubstitute = true;
    else
        needSubstitute = false;
    // needSubstitute = true;
    // zak add: advantage judgement
    if(messiState != MessiStates::Defend && pVision->ball().Pos().x() > -PARAM::Field::PITCH_LENGTH / 4)
        RefereeBoxInterface::Instance()->setAdvantage(true);
    else if(pVision->getCurrentRefereeMsg() == "OurIndirectKick" || pVision->getCurrentRefereeMsg() == "OurDirectKick")
        RefereeBoxInterface::Instance()->setAdvantage(true);
    else
        RefereeBoxInterface::Instance()->setAdvantage(false);
}

//wang lijie add, 传球的leaderWaitPos
void CMessiDecisionNew::updateLeaderWaitPos(){
    static int ballStopCnt = 0;
    ballStopCnt = (pVision->ball().Vel().mod() < 15 && pVision->ourPlayer(leaderNum).Pos().dist(pVision->ball().Pos()) > 1500) ? ballStopCnt + 1 : 0;
    if(changeLeader){
        lastChangeLeaderCycle = cycle;
    }
    if(pVision->ball().Valid() && ballStopCnt >= 3){
        leaderWaitPos = pVision->ball().Pos();
    }
    if(cycle == lastChangeLeaderCycle && lastMessiState == MessiStates::Fix){
        leaderWaitPos = receiverPos;
    }
}

//wang lijie add, 后卫拿球判断
void CMessiDecisionNew::judgeBackGetBall(){
    if(Utils::InOurPenaltyArea(pVision->ball().Pos(), 5*PARAM::Vehicle::V2::PLAYER_SIZE) && !Utils::InOurPenaltyArea(pVision->ball().Pos(), 0)){
        if(!zbackJudgeFlag){
            zbackJudgeFlag = true;
            lastBallInZbackCycle = cycle;
        }
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,500),"Ball Near Penalty!", COLOR_WHITE);
    }
    else{
        zbackJudgeFlag = false;
    }
    bool ballInZback = zbackJudgeFlag && cycle - lastBallInZbackCycle > ZBACK_GET_BALL_INTERTIME;
    // zak add: judgements for zback to get ball
    CGeoSegment leader2ball(vision->ourPlayer(leaderNum).Pos(), vision->ball().Pos());
    int theirBest = ZSkillUtils::instance()->getTheirBestPlayer();
    CGeoPoint enemyproj = leader2ball.projection(vision->theirPlayer(theirBest).Pos());
    if(defendzzx){
        if(ballInZback && ZSkillUtils::instance()->getTheirHoldingPlayer() == -1){   // ball between zback, no attacker
            backGetBall = true;
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,500),"Clear Ball Between ZBack!", COLOR_WHITE);
        }
        
        else if(AGGRESSIVE_DEF &&
                (DefenceSquence::Instance()->attackerAmount() < 2 || (leader2ball.IsPointOnLineOnSegment(enemyproj)&& Utils::InOurPenaltyArea(vision->ball().Pos(), PARAM::Vehicle::V2::PLAYER_SIZE * 15) )) &&
                (GuardPosV3::Instance()->missingBack()==0)){
            backGetBall = true;
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,500),"ZBack to intercept!", COLOR_ORANGE);
        }
    }
    else{
        if(ballInZback && ZSkillUtils::instance()->getTheirHoldingPlayer() == -1){   // ball between zback, no attacker
            backGetBall = true;
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,500),"Clear Ball Between ZBack!", COLOR_WHITE);
        }
        
        else if(AGGRESSIVE_DEF &&
                (DefenceSquence::Instance()->attackerAmount() < 2 || (leader2ball.IsPointOnLineOnSegment(enemyproj)&& Utils::InOurPenaltyArea(vision->ball().Pos(), PARAM::Vehicle::V2::PLAYER_SIZE * 15) )) &&
                (GuardPosV2::Instance()->missingBack()==0)){
            backGetBall = true;
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,500),"ZBack to intercept!", COLOR_ORANGE);
        }
    }
}

//选取Leader以及Leader状态切换
void CMessiDecisionNew::chooseLeader()
{
    changeLeader = false;
    backGetBall = false;
    //wang lijie add, 球到我方禁区前，后卫判断出来拿球，成为leader
    bool needBackZget = true;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(pVision->theirPlayer(i).Valid()){
            CGeoPoint iPos = pVision->theirPlayer(i).Pos();
            if(Utils::InOurPenaltyArea(iPos, 2000) && pVision->ball().Pos().dist(iPos) <= 2000){
                // if(defendzzx)
                // needBackZget = true;
                // else
                // needBackZget = false;
                // break;
                if (Utils::InOurPenaltyArea(iPos, 1000) && pVision->ball().Pos().dist(iPos) <= 500) {
                    needBackZget = true;
                    break;
                }
                needBackZget = false;
            }
        }
    }
    if(messiState !=  MessiStates::Counter && !(leaderPos.x() >= 0 || pVision->ball().Pos().x() >= 0) && needBackZget){ //wang lijie add, 防止反击时后卫拿球出现匹配问题，同时给接应车更多的到位时间
        judgeBackGetBall();
    }
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 2700), QString("inter change info : %1 %2 %3 %4")
                                                                            .arg(messiState != MessiStates::Fix)
                                                                            .arg(messiState != MessiStates::Mess)
                                                                            .arg(!RobotSensor::Instance()->IsInfraredOn(leaderNum))
                                                                            .arg(cycle - lastChangeLeaderCycle >= 10)
                                                                            // .arg(!(leaderState == SHOOT && lastChangedLeaderState == Dribble))
                                                                            .toLatin1(), COLOR_WHITE);

    // 传球，切换leader为receiver

    bool ballTruelyKickedOut = false;
    static int kickedCnter = 0;
    if(RobotSensor::Instance()->IsKickerOn(leaderNum) || (kickedCnter > 0 && kickedCnter < 5)){
        kickedCnter++;
    }else if(kickedCnter >= 5){
        CVector ballDir = pVision->ball().Vel();
        CVector targetDir = target - pVision->ball().Pos();
        ballTruelyKickedOut = ballDir.mod() > 500 && fabs(Utils::Normalize(ballDir.dir() - targetDir.dir())) < PARAM::Math::PI / 6;
        kickedCnter = 0;
    }
    if (ballTruelyKickedOut && leaderState != LeaderStates::Dribble && leaderState != LeaderStates::Shoot && receiverNum != goalieNum && receiverNum != -1) { 
        int temp = leaderNum;
        leaderNum = receiverNum;
        receiverNum = temp;
        changeLeader = true;
        STATE::leaderChooseState = "PASS";
        if(leaderNum != -1) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-1400) * (IS_RIGHT ? -1 : 1), QString("Is Ball Kicked OUT").toLatin1(), COLOR_ORANGE);
    }

    // 否则根据截球判断选择leader
    else if (messiState != MessiStates::Fix && messiState != MessiStates::Mess && !RobotSensor::Instance()->IsInfraredOn(leaderNum) && cycle - lastChangeLeaderCycle >= 10/* && !(leaderState == SHOOT && lastChangedLeaderState == Dribble)*/) {
        int bestInterPlayer = leaderNum;
        // double bestInterTime = 99999;
        // double bestInterPointDist = 99999;
        // if (leaderNum != -1) {
        //     bestInterTime = ZSkillUtils::instance()->getOurInterTime(leaderNum);
        //     bestInterPointDist = pVision->ourPlayer(leaderNum).Pos().dist(ZSkillUtils::instance()->getOurInterPoint(leaderNum));
        // }
        
        // for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        //     // player valid, not goalie, not back or back need get ball
        //     if(pVision->ourPlayer(i).Valid() && (!TaskMediator::Instance()->isBack(i) || backGetBall) && i != goalieNum){
        //         CGeoSegment me2ball(pVision->ourPlayer(i).Pos(), vision->ball().Pos());
        //         const auto theirBest = ZSkillUtils::instance()->getTheirBestPlayer();
        //         CGeoPoint enemyproj = me2ball.projection(vision->theirPlayer(theirBest).Pos());
        //         CVector enemy2ballLine = enemyproj - vision->theirPlayer(theirBest).Pos();
        //         double interTime = ZSkillUtils::instance()->getOurInterTime(i);
        //         double newInterPointDist = pVision->ourPlayer(i).Pos().dist(ZSkillUtils::instance()->getOurInterPoint(i));
        //         // not select player blocked by enemy
        //         if(me2ball.IsPointOnLineOnSegment(enemyproj) && enemy2ballLine.mod() < 1200){
        //             interTime += 0.5;
        //             newInterPointDist += 200;
        //         }
        if((leaderState == LeaderStates::Dribble && messiState != MessiStates::Defend)) {
            ;
        }else {
            bestInterPlayer = ZSkillUtils::instance()->getOurBestPlayer();
        }
        //         if(interTime < bestInterTime && newInterPointDist < bestInterPointDist && !(leaderState == LeaderStates::Dribble && messiState != MessiStates::Defend)) {
        //             bestInterPlayer = i;
        //             bestInterTime = interTime;
        //             bestInterPointDist = newInterPointDist;
        //         }
        //     }
        // }
        STATE::leaderChooseState = "";
        STATE::leaderChooseState += "bestInter" + QString::number(bestInterPlayer);
        //bestinterPlayer
        if (TaskMediator::Instance()->isBack(bestInterPlayer)) {
            if (backGetBall) {
                changeLeader = true;
                leaderNum = bestInterPlayer;
                STATE::leaderChooseState += " BACK GET BALL";
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 0), "Back Get Ball!!!", COLOR_WHITE);
            } else {
                changeLeader = true;

            }
        } else if (leaderNum != bestInterPlayer && bestInterPlayer != goalieNum) {
            changeLeader = true;
            leaderNum = bestInterPlayer;
            STATE::leaderChooseState += " INTERCEPT";
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,0),"New Best Leader!!!", COLOR_CYAN);
            // if(leaderNum == 13) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6000, -400), "BBB", COLOR_WHITE);
        } else {
            STATE::leaderChooseState += " NO CHANGE";
        }
    }

    // 挑球预测来选择leader
    if(USE_CHIP_SOLVER){
        if(ZSkillUtils::instance()->isInFlyTime()){
            int bestChipPlayer = -1;
            double bestChipDist = 99999;
            double bestChipTime = 99999;
            for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
                if(pVision->ourPlayer(i).Valid() && (AGGRESSIVE_DEF || !TaskMediator::Instance()->isBack(i)) && i != goalieNum){
                    CGeoPoint chipInterPoint = ZSkillUtils::instance()->getChipInterPoint(i);
                    double dist = pVision->ourPlayer(i).Pos().dist(chipInterPoint);
                    if(CHIP_SOLVER_DEBUG){
                        GDebugEngine::Instance()->gui_debug_arc(chipInterPoint,100,360,COLOR_PURPLE);
                        GDebugEngine::Instance()->gui_debug_arc(chipInterPoint,150,0,360,COLOR_PURPLE);
                    }
                    double time = ZSkillUtils::instance()->getChipInterTime(i);
                    if(dist < bestChipDist && time < bestChipTime){
                        bestChipDist = dist;
                        bestChipTime = time;
                        bestChipPlayer = i;
                    }
                }
            }
            if(leaderNum != bestChipPlayer && bestChipPlayer != -1){
                changeLeader = true;
                leaderNum = bestChipPlayer;
                chipSolverCnt++;
                STATE::leaderChooseState = "CHIP SOLVER " + QString::number(chipSolverCnt);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,600),"Chip Solver Change Leader!!!", COLOR_WHITE);
            }
        }
    }
    
    //wang lijie add， 更新leaderWaitPos
    updateLeaderWaitPos();

    //只剩一个车时，直接选为leader
    if(pVision->getValidNum() == 1){
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
            if(pVision->ourPlayer(i).Valid() && i != goalieNum){
                leaderNum = i;
                STATE::leaderChooseState = "ONLY ONE PLAYER";
                break;
            }
        }
    }

    if (leaderNum == -1) {
        STATE::leaderChooseState = "NO LEADER";
        return;
    }
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6500, -100), QString("LEADER: %1").arg(leaderNum).toLatin1(), COLOR_WHITE);
}

// wang lijie add 2023.1.5 计算进攻的状态，压制性进攻还是防守反击
void CMessiDecisionNew::judgeAttackState(){
    leaderPos = pVision->ourPlayer(leaderNum).Pos();
    ZCUDAModule::instance()->setLeader(leaderNum);
    ZCUDAModule::instance()->setLeaderPos(leaderPos);
    if(leaderPos.x() > 0 || pVision->ball().Pos().x() > 0){
        attackState = suppressiveAttack;
    }
    else if(leaderPos.x() < -PARAM::Field::PITCH_LENGTH / 4 || pVision->ball().Pos().x() < -PARAM::Field::PITCH_LENGTH / 4){
        attackState = counterAttack;
    }
    else{
        int theirAttackNum = 0;//对方进攻球员数量
        int ourCounterAttackNum = 0;//我方反击球员数量
        int ourSuppressiveAttackNum = 0;//我方压制性进攻球员数量
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
            if(pVision->theirPlayer(i).Pos().x() < -PARAM::Field::PITCH_LENGTH / 6){
                theirAttackNum++;
            }
            if(pVision->ourPlayer(i).Pos().x() > PARAM::Field::PITCH_LENGTH / 6){
                ourSuppressiveAttackNum++;
            }
            if(pVision->ourPlayer(i).Pos().x() < PARAM::Field::PITCH_LENGTH / 6&&pVision->ourPlayer(i).Pos().x() > -PARAM::Field::PITCH_LENGTH / 6){
                ourCounterAttackNum++;
            }
        }
        if(ourCounterAttackNum >= 2){
            attackState = counterAttack;
        }
        else if(ourSuppressiveAttackNum >= 2){
            attackState = suppressiveAttack;
        }
        else if(theirAttackNum >= 2){
            attackState = counterAttack;
        }
        else{
            attackState = suppressiveAttack;
        }
    }
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 4600), QString("Attack State: %1").arg(attackState == suppressiveAttack ? "Suppressive" : "Counter").toLatin1(), COLOR_WHITE);
}

//计算射门点、传球点等信息
void CMessiDecisionNew::generateTarget()
{   
    
    auto refereeMsg = pVision->getCurrentRefereeMsg();
    auto nextRefereeMsg = vision->getNextRefereeMsg();
    
    //开球策略选择
    if(refereeMsg == "OurKickOff"){
        kickOffDirect();
    }
    //任意球策略选择
    else if(refereeMsg == "OurDirectKick" || refereeMsg == "OurIndirectKick"){
        freeKickFlatPass();
    } else if(refereeMsg == "TheirIndirectKick" || refereeMsg == "TheirDirectKick" || refereeMsg == "TheirBallPlacement" ||
        nextRefereeMsg == "TheirBallPlacement" || nextRefereeMsg == "TheirIndirectKick" || nextRefereeMsg == "TheirDirectKick") {
        generateFreekickDefPos();
    }
    //inter touch时生成信息延时
    isTouching = (getBallMode == GetBallModes::INTER_TOUCH);
    if(needRunPosUpdate() && !forceSelfPass){
        if(!isTouching){
            ZCUDAModule::instance()->calculateBestPass();
        }
        pickupPos = judgePickUpPos();
        if(cycle - lastChangeReceiverCycle > MIN_CHANGE_RECEIVER_INTERVAL || !pVision->ourPlayer(receiverNum).Valid()){
            ZCUDAModule::instance()->setReceiver(-1);
        }
        else{
            ZCUDAModule::instance()->setReceiver(receiverNum);
        }
    }
    //计算射门点
    generateShootInfo();
    //计算传球点
    generatePassInfo();
    //计算盘带点
    generateDribbleInfo();
    //计算Receiver跑位点
    generateReceiverAndTarget();
    //计算其他进攻车的跑位点
    if(needRunPos()){
        generateOtherRunPos();
    }
    getBallMode = ZSkillUtils::instance()->judgeOurGetBallMode(pVision, leaderNum, target, getBallMode, !isFlat, canKick);
}

//判断当前leader状态, 决策树
void CMessiDecisionNew::judgeLeaderState()
{   
    if (lastLeaderState != leaderState) {
        lastChangedLeaderState = lastLeaderState;
    }
    //change lastState
    lastLeaderState = leaderState;
    // Jack notes, avoid leaderState change too fast
    if(keepLeaderState){
        switch (lastLeaderState)
        {
        case Dribble:
            {
                if(cycle - lastDribbleCycle >= STATE::changeDribbleCycle){
                    lastDribbleCycle = cycle;
                    break;
                }
                else{
                    canShoot = false;
                    canPass = false;
                    canDribble = true;
                    break;
                }
            }
        case Shoot:
            {
                if(cycle - lastShootCycle >= STATE::changeShootCycle){
                    lastShootCycle = cycle;
                    break;
                }
                else{
                    canShoot = true;
                    canPass = false;
                    canDribble = false;
                    break;
                } 
            }
        case Pass:{
            if(cycle - lastPassCycle >= STATE::changePassCycle){
                lastPassCycle = cycle;
                break;
            }
            else{
                canShoot = false;
                canPass = true;
                canDribble = false;
                break;
            }
            }
        }
    }
    if(ONLY_SELFPASS && !useZGet){
        leaderState = Dribble;
        canKick = false;
        canKickNow = false;
    }

    else if(canShoot && !NO_SHOOT){
        leaderState = Shoot;
        canPass = false;
        // target = shootTarget;
        canKick = true;
        isFlat = true;
        passVel = shootVelLimit;
    }
    //wang lijie add, mess情况，挑球传递
    else if((messiState == MessiStates::Mess) && !canShoot && !meShoot && messTime >= messWaitTime && PASS::flatPassQ <= 85){  //wang lijie
        // passTarget = pickupPos;
        // receiverPos = passTarget;
        isFlat = false;
        leaderState = Pass;
        passVel = BallModel::instance()->chipPassVel(pVision, passTarget);
        canDirectPass = false;
        canKick = true;
        canPass = true;
        // mess为比较特殊的状态，所以在此重新赋值计算receiver,暂时未想到优雅的代码处理方式 added by lhc 2025.04.27
        receiverPos = chipReceive;
        // target = chipPassPos;
        target = chipReceive;
        generateReceiverTime();
    }
    //wang li jie add, counter情况，挑球传递
    else if(messiState == MessiStates::Counter && SIDE_COUNTER){ 
        passTarget = sideCounterRunPos;
        receiverPos = passTarget;
        isFlat = false;
        leaderState = Pass;
        target = passTarget;
        passVel = BallModel::instance()->chipPassVel(pVision, passTarget);
        canDirectPass = false;
        canKick = normalCanKick;
    }
    else if(shootingTheirFace){
        leaderState = Shoot;
        canPass = false;
        target = pVision->theirPlayer(enemyFace).Pos();
        canKick = true;
        isFlat = true;
        passVel = shootVelLimit;
    }
    else if(canWeakSidePass && !NO_SHOOT){
        canDribble = false;
        leaderState = Pass;
        canPass = true;
        // target = weakSideTarget;
        canKick = true;
        // isFlat = false;
        passVel = weakSidePassVel;
        // receiverPos = weakSideTarget;
    }
    // 能直接传球
    else if(canDirectPass && !ONLY_CHIP && !NO_DIRECT){
        canPass = false;
        canDribble = false;
        leaderState = Pass;
        // target = directPassTarget;
        passVel = directPassVel;
        // receiverPos = directPassTarget;
        isFlat = true;
    }
    //能盘带
    else if(canDribble && !NO_SELFPASS && !useZGet){
        leaderState = Dribble;
        canKick = false;
        canKickNow = false;
    }
    // 普通传球
    else if(canPass){

        leaderState = Pass;
        // target = passTarget;
        // receiverPos = passTarget;
        passVel = normalPassVel;
        canKick = normalCanKick;
        if(ONLY_CHIP){
            isFlat = false;
        }
        if(ONLY_FLAT){
            isFlat = true;
        }
        if(!isFlat){
            passVel = BallModel::instance()->chipPassVel(pVision, passTarget);
        }
        //1.传给威胁点
        //2.给接应点
    }
    else{
        target = passTarget;
        passVel = normalPassVel;
        canPass = true;
        canKick = normalCanKick;
        leaderState = Pass;
        receiverPos = passTarget;
        if(ONLY_CHIP){
            isFlat = false;
        }
        if(!isFlat){
            passVel = BallModel::instance()->chipPassVel(pVision, passTarget);
        }
        generateReceiverTime();
    }
    if (leaderState == LeaderStates::Dribble) {
        CGeoRound leaderRound(pVision->ourPlayer(leaderNum).Pos(), 500);
        int inRoundEnemyNum = 0;
        for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if (pVision->theirPlayer(i).Valid() && leaderRound.inRound(pVision->theirPlayer(i).Pos())) {
                inRoundEnemyNum++;
            }
        }
        if (inRoundEnemyNum > 3) inRoundEnemyNum = 3; //限制人数
        dribbleKeepCnt += inRoundEnemyNum;
    } else if (dribbleKeepCnt > 0) {
        dribbleKeepCnt--;
    }


}

// 更新跑位
bool CMessiDecisionNew::needRunPos() {
    bool needRunPos = false;
    //GetBall
    if (lastMessiState != messiState) {
        needRunPos = true;
    }
    //每隔一段时间更新runPos
    else if (cycle - lastUpdateRunPosCycle > 25) {
        needRunPos = true;
    }

    return needRunPos;
}

// 判断是否需要更新Receiver跑位点和传球点计算
bool CMessiDecisionNew::needRunPosUpdate() {
    CGeoPoint leaderPosition = pVision->ourPlayer(leaderNum).Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, pVision->ourPlayer(leaderNum).Dir());
    CGeoPoint ballPosition = pVision->ball().Pos();
    // 每隔一段时间更新更好的接球点
    if (cycle - lastCalculatePassCycle > RECALCULATE::MAX_KEEP_PASS_CNT){
        lastCalculatePassCycle = cycle;
        RECALCULATE::recomputeCondition = "NORMAL UPDATE";
        return true;
    }
    // 解決leader和receiver重合問題
    if(leaderNum == receiverNum){
        RECALCULATE::recomputeCondition = QString("LEADER = RECEIVER = %1").arg(leaderNum);
        return true;
    }
    // leader拿到球的时候，判断此时传球点是否有效，排除射门的情况
    else if (inValidPassCnt == RECALCULATE::MAX_INVALID_CNT) {
        RECALCULATE::recomputeCondition = "INVALID PASS";
        return true;
    }
    else if (inValidShootCnt == RECALCULATE::MAX_INVALID_CNT){
        RECALCULATE::recomputeCondition = "INVALID SHOOT";
        return true;
    }
    // 当传球点太近时,重新计算
    else if (!Utils::InTheirPenaltyArea(target, 0) && leaderPosition.dist(ballPosition) < HOLDBALL_DIST && PassPosEvaluate::instance()->passTooClose(target,leaderPos,canDribble)) {
        RECALCULATE::recomputeCondition = "TOO CLOSE";
        return true;
    }
    // 极端条件:receiver被拿下去,receiver在禁区
    else if ((!Utils::InTheirPenaltyArea(target, 0) && !pVision->ourPlayer(receiverNum).Valid()) || Utils::InOurPenaltyArea(pVision->ourPlayer(receiverNum).Pos(),0)) {
        RECALCULATE::recomputeCondition = "INVALID RECEIVER";
        return true;
    }
    // 极端条件:leader接球时传球点已经在后面
    else if (leaderPosition.dist(ballPosition) < HOLDBALL_DIST && PassPosEvaluate::instance()->passBack(receiverPos, leaderPos, isFlat)) {
        RECALCULATE::recomputeCondition = "PASS TO BACK";
        return true;
    }
    // 用于测试的开关, wanglijie note: change SIGNAL_TO_CUDA to true to use
    else if (SIGNAL_TO_CUDA) {
        RECALCULATE::recomputeCondition = "SIGNAL TO CUDA";
        return true;
    }
    // else if(!normalCanKick){
    //     RECALCULATE::recomputeCondition = "PASS CANKICK CHECK";
    //     return true;
    // }
    RECALCULATE::recomputeCondition = "NORMAL";
    return false;
}

// 计算Receiver跑位点
void CMessiDecisionNew::generateReceiverAndTarget() {
    int lastReceiverNum = receiverNum;
    // default
    target = passTarget;
    receiverPos = passTarget;
    // 意外情况处理:拿不到点时leader还在上一个receiverPos
    static int inValidPosCnt = 0;
    static const double CLOSE_DIST = 1000;
    inValidPosCnt = receiverPos.dist(pVision->ourPlayer(leaderNum).Pos()) < CLOSE_DIST ? inValidPosCnt + 1 : 0;
    if(inValidPosCnt > 3 * PARAM::Vision::FRAME_RATE){
        double dist1 = STATIC_POS[0].dist(pVision->ourPlayer(leaderNum).Pos());
        double dist2 = STATIC_POS[1].dist(pVision->ourPlayer(leaderNum).Pos());
        if(dist1 > CLOSE_DIST && dist2 > CLOSE_DIST)
            receiverPos = dist1 < dist2 ? STATIC_POS[0] : STATIC_POS[1];
        else
            receiverPos = dist1 > CLOSE_DIST ? STATIC_POS[0] : STATIC_POS[1];
    }
    
    //receiver's running pos when leader is dribbling
    if(canDribble && !NO_SELFPASS && !useZGet){
        double dist1 = STATIC_POS[2].dist(pVision->ourPlayer(leaderNum).Pos());
        double dist2 = STATIC_POS[3].dist(pVision->ourPlayer(leaderNum).Pos());
        if(dist1 > CLOSE_DIST && dist2 > CLOSE_DIST)
            receiverPos = dist1 < dist2 ? STATIC_POS[2] : STATIC_POS[3];
        else
            receiverPos = dist1 > CLOSE_DIST ? STATIC_POS[2] : STATIC_POS[3];
        target = dribbleTarget;
    }
    //receiver's running pos when leader is directly passing
    if(!NO_DIRECT && canDirectPass && !ONLY_CHIP){
        receiverPos = directPassTarget;
        target = directPassTarget;
        // receiverNum = ZCUDAModule::instance()->getBestDirectNum();
    }
    //receiver's running pos when leader is normally passing
    if(canPass && !canWeakSidePass){
        canDribble = false;
        if(isFlat){
            receiverPos = passTarget;
            target = passTarget;
            // receiverNum = ZCUDAModule::instance()->getBestFlatPassNum();
        }
        else if(!isFlat){
            receiverPos = chipReceive;
            target = chipReceive;
            // receiverNum = ZCUDAModule::instance()->getBestChipPassNum();
        }
    }
    //receiver's running pos when leader is weak side passing
    if(canWeakSidePass && useWeakSidePass){
        receiverPos = weakSideTarget;
        target = weakSideTarget;
        // receiverNum = ZCUDAModule::instance()->getBestWeakSideNum();
    }
    //wang lijie add
    if(receiverNum == goalieNum){
        receiverNum = -1;
    }

    // mly, 6.3
    if (USE_SCREEN_BLOCK && screenShootValid) {
        receiverPos = screenReceiverTarget;
        if(receiverNum != lastReceiverNum) lastChangeReceiverCycle = cycle;
        return;
    }

    //receiver's running pos when leader is shooting
    double tempPower = shootVelLimit;
    if(!NO_SHOOT&& (canShoot || (RobotSensor::Instance()->IsInfraredOn(leaderNum) && ShootModule::Instance()->canShootNow(pVision, leaderNum, tempPower, target)))){
        receiverPos = pVision->ourPlayer(leaderNum).Pos().y() < 0 ? STATIC_POS[0] : STATIC_POS[1];
        target = shootTarget;
    }
    generateReceiverTime();
    //can't pass cases
    bool distantChip = (pVision->ourPlayer(leaderNum).Pos().dist(passTarget) > 3500 && leaderPos.x() < chipLine);
    if(!isFlat && pVision->ourPlayer(receiverNum).Pos().dist(passTarget) > 2000 && !distantChip){ //Jack note, avoid distant flat pass
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 1000), QString("too distant %1").arg(receiverNum).toLatin1(), COLOR_GREEN);
        normalCanKick = false;
    }
    // receiver 接不到球
    CVector passLine = passTarget - pVision->ball().Pos();
    if (isFlat && !Utils::InTheirPenaltyArea(passTarget, 1000) && predictedTime(pVision->ourPlayer(receiverNum), passTarget) > 2 * BallSpeedModel::Instance()->timeForVelocityDist(normalPassVel * passLine.unit(), pVision->ball().Pos().dist(passTarget))){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 1200), QString("ball model check %1").arg(receiverNum).toLatin1(), COLOR_GREEN);
        normalCanKick = false;
    }
    if(!isFlat&&!Utils::IsInField(passTarget, 500)){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 1400), QString("out of field %1").arg(receiverNum).toLatin1(), COLOR_GREEN);
        normalCanKick = false;
    }
    // 判断当前是否改变receiver
    if(receiverNum != lastReceiverNum){
        lastChangeReceiverCycle = cycle;
    }
    // if(leaderState == LeaderStates::Pass){
    //     receiverPos = passTarget;
    // }
    if(SIDE_COUNTER && messiState == MessiStates::Counter){
        receiverNum = sideCounterReceiver;
    }
}

void CMessiDecisionNew::generateReceiverTime()
{
    int tempReceiverNum = receiverNum;
    double bestInterTime = 99999;
    double bestInterPointDist = 99999;
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        // player valid, not goalie, not back or back need get ball
        if(pVision->ourPlayer(i).Valid() && (!TaskMediator::Instance()->isBack(i)) && i != goalieNum && i != leaderNum){
            CGeoSegment me2target(pVision->ourPlayer(i).Pos(), receiverPos);
            const auto theirBest = ZSkillUtils::instance()->getTheirBestPlayer();
            CGeoPoint enemyproj = me2target.projection(vision->theirPlayer(theirBest).Pos());
            CVector enemy2meLine = enemyproj - vision->theirPlayer(theirBest).Pos();
            double interTime = predictedTime(pVision->ourPlayer(i).Pos(), pVision->ourPlayer(i).Vel(), receiverPos, CVector(0, 0));
            double newInterPointDist = pVision->ourPlayer(i).Pos().dist(receiverPos);
            // not select player blocked by enemy
            if(me2target.IsPointOnLineOnSegment(enemyproj) && enemy2meLine.mod() < 1200){
                interTime += 0.5;
                newInterPointDist += 200;
            }
            if(interTime < bestInterTime && newInterPointDist < bestInterPointDist){
                bestInterTime = interTime;
                bestInterPointDist = newInterPointDist;
                tempReceiverNum = i;
            }
        }
    }
    receiverNum = tempReceiverNum;
}

// 生成射门的信息
void CMessiDecisionNew::generateShootInfo(){
    ShootModule::Instance()->generateShootInfo(pVision);
    canKickNow = false;

    screenShootValid = false;
    screenReceiverTarget = CGeoPoint(9999, 9999);
    screenBlockEnemy = -1;

    //计算能否直接射门
    PASS::maxShootScore = max(ZCUDAModule::instance()->getBestFlatShootQ(), ZCUDAModule::instance()->getBestChipShootQ());
    // 维护最佳平射点和挑射点
    flatShootPos = Utils::IsInField(ZCUDAModule::instance()->getBestFlatShoot()) ? ZCUDAModule::instance()->getBestFlatShoot() : flatShootPos;
    chipShootPos = Utils::IsInField(ZCUDAModule::instance()->getBestChipShoot()) ? ZCUDAModule::instance()->getBestChipShoot() : chipShootPos;
    canShoot = (ShootModule::Instance()->canShoot() || ShootModule::Instance()->leaderCanShoot())&&(leaderPos.x() > 0);
    // 普通射门情况
    // 维护射门目标点
    // if(!isTouching){
        shootTarget = ShootModule::Instance()->leaderCanShoot() ? ShootModule::Instance()->leaderBestTarget() : ShootModule::Instance()->getBestTarget();
    // }
    if(canShoot&&!NO_SHOOT){
        shootVel = shootVelLimit;
        receiverPos = pVision->ourPlayer(leaderNum).Pos().y() < 0 ? STATIC_POS[0] : STATIC_POS[1];
    }
    double tempPower = shootVelLimit;
    CGeoPoint tempTarget; 
    // canShootNow，直接射门情况
    if(!NO_SHOOT&&RobotSensor::Instance()->IsInfraredOn(leaderNum) && ShootModule::Instance()->canShootNow(vision, leaderNum, tempPower, tempTarget)){
        shootTarget = tempTarget;
        canShoot = true;
        canKickNow = true;
        shootVel = tempPower;
        receiverPos = pVision->ourPlayer(leaderNum).Pos().y() < 0 ? STATIC_POS[0] : STATIC_POS[1];
    }
    // 当在禁区附近情况，如果队友位置不能射门，优先考虑自己射门，充分利用zbreak的能力
    double interTime = 0;
    bool badPass = PASS::flatPassQ < PASS::SHOOT_OVER_PASS_THRESHOLD && PASS::chipPassQ < PASS::SHOOT_OVER_PASS_THRESHOLD;
    bool receiverCantShoot = !ShootModule::Instance()->canShootFrom(pVision, receiverPos, interTime);
    bool nearPenalty = Utils::InTheirPenaltyArea(leaderPos, 1500) && leaderPos.x() <= 4800 && fabs(leaderPos.y()) <= PARAM::Field::PENALTY_AREA_DEPTH / 2 + 1200;
    if (USE_SCREEN_BLOCK) {
    const CGeoPoint theirGoal(PARAM::Field::PITCH_LENGTH / 2.0, 0); // mly, 6.2
    string ballStatus = ZSkillUtils::instance()->getBallStatus();
    bool _ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");
    CGeoPoint ballPos = pVision->ball().Pos();
    bool ballNearGoal = ballPos.dist(theirGoal) < 5000 || Utils::InTheirPenaltyArea(ballPos, 1500);
    bool leaderNearGoal = leaderPos.dist(theirGoal) < 5000 || Utils::InTheirPenaltyArea(leaderPos, 1500);
    bool screenBlockKeep = USE_SCREEN_BLOCK && !NO_SHOOT && _ourBall && ballNearGoal && leaderNearGoal;
    bool shouldCheckScreenShoot = USE_SCREEN_BLOCK && !NO_SHOOT && _ourBall && !canShoot && !canKickNow && ballNearGoal && leaderNearGoal;
    bool screenBlockLockActive = screenBlockLocked && screenBlockKeep && cycle - screenBlockLockCycle < SCREEN_BLOCK_LOCK_CYCLE && screenBlockReceiver >= 0 && screenBlockReceiver != leaderNum && screenBlockReceiver != goalieNum && screenBlockLockedTarget.x() < 9000 && pVision->ourPlayer(screenBlockReceiver).Valid();

    if (screenBlockLockActive) {
        screenShootValid = true;
        receiverNum = screenBlockReceiver;
        screenReceiverTarget = screenBlockLockedTarget;
        screenBlockEnemy = screenBlockLockedEnemy;
    }
    else if (shouldCheckScreenShoot) {
        const double screenBuffer = PARAM::Vehicle::V2::PLAYER_SIZE;
        const double xFront = PARAM::Field::PITCH_LENGTH / 2.0 - PARAM::Field::PENALTY_AREA_DEPTH;
        const CGeoPoint screenPoints[3] = {
            CGeoPoint(xFront, PARAM::Field::PENALTY_AREA_WIDTH / 2.0),
            CGeoPoint(xFront, 0),
            CGeoPoint(xFront, -PARAM::Field::PENALTY_AREA_WIDTH / 2.0)
        };
        double bestScore = -999999.0;
        int bestReceiver = -1;
        CGeoPoint bestPoint(9999, 9999);

        for(const auto& rawPoint : screenPoints){
            CGeoPoint candidate = Utils::MakeOutOfTheirPenaltyArea(rawPoint, screenBuffer);
            GDebugEngine::Instance()->gui_debug_x(candidate, COLOR_GRAY);
            int nearestEnemy = -1;
            double nearestEnemyDist = 999999.0;
            for(int i = 0; i < PARAM::Field::MAX_PLAYER; ++i){
                if(!pVision->theirPlayer(i).Valid()) continue;
                if(!Utils::InTheirPenaltyArea(pVision->theirPlayer(i).Pos(), 2000)) continue;
                double enemyDist = pVision->theirPlayer(i).Pos().dist(candidate);
                if(enemyDist < nearestEnemyDist){
                    nearestEnemyDist = enemyDist;
                    nearestEnemy = i;
                }
            }
            if(nearestEnemy < 0) continue;

            int candidateReceiver = -1;
            double receiverDist = 999999.0;
            for(int i = 0; i < PARAM::Field::MAX_PLAYER; ++i){
                if(!pVision->ourPlayer(i).Valid() || i == leaderNum || i == goalieNum || TaskMediator::Instance()->isBack(i)) continue;
                double dist = pVision->ourPlayer(i).Pos().dist(candidate);
                if(dist < receiverDist){
                    receiverDist = dist;
                    candidateReceiver = i;
                }
            }
            if(candidateReceiver < 0) continue;

            double score = -nearestEnemyDist * 0.7 - receiverDist * 0.25 - leaderPos.dist(candidate) * 0.05;
            if(score <= bestScore) continue;
            bestScore = score;
            bestReceiver = candidateReceiver;
            bestPoint = candidate;
            screenBlockEnemy = nearestEnemy;
        }

        if(bestReceiver >= 0){
            screenShootValid = true;
            receiverNum = bestReceiver;
            screenReceiverTarget = bestPoint;
            screenBlockLocked = true;
            screenBlockLockCycle = cycle;
            screenBlockReceiver = bestReceiver;
            screenBlockLockedEnemy = screenBlockEnemy;
            screenBlockLockedTarget = bestPoint;
        }
        else{
            screenBlockLocked = false;
            screenBlockReceiver = -1;
            screenBlockLockedEnemy = -1;
            screenBlockLockedTarget = CGeoPoint(9999, 9999);
        }
    }
    else{
        screenBlockLocked = false;
        screenBlockReceiver = -1;
        screenBlockLockedEnemy = -1;
        screenBlockLockedTarget = CGeoPoint(9999, 9999);
    }
    }
    else{
        screenBlockLocked = false;
        screenBlockReceiver = -1;
        screenBlockLockedEnemy = -1;
        screenBlockLockedTarget = CGeoPoint(9999, 9999);
    }



    meShoot = (badPass || receiverCantShoot) && nearPenalty && !canShoot && !NO_SHOOT && !isTouching && !canKickNow; //Jack notes, 避免在底线上强制调用zbreak，错失传球机会
    if(meShoot){
        canShoot = true;  //wang lijie add
    }
    if(cycle - lastShootTheirFaceCycle > keepTheirFaceCnt && !canShoot){
        lastShootTheirFaceCycle = cycle;
        judgeShootFace();
    }
}

// 选择混乱状态下的接球点，包括边路传中
CGeoPoint CMessiDecisionNew::judgePickUpPos(){
    if(pVision->ball().Pos().x() >= sideMessLine && leaderPos.x() >= sideMessLine && !canShoot){
        pickupPos = judgeSideChipPos();
    }
    else{
        pickupPos = judgeMessPickUpPos();
    }
    return pickupPos;
}

// 选择边路传中点
CGeoPoint CMessiDecisionNew::judgeSideChipPos(){
    vector<int> enemyNum;
    int upFlag = pVision->ourPlayer(leaderNum).Pos().y() > 0 ? 1 : -1;
    // bool chipPickOK = false;
    for(int i = 0; i < 5; i++){
        CGeoPoint chipPickPos = CGeoPoint(sideChipPos[i].x(), sideChipPos[i].y() * upFlag);
        sideChipPos[i] = CGeoPoint(sideChipPos[i].x(), sideChipPos[i].y() * upFlag);
        WorldModel::Instance()->getEnemyAmountInArea(chipPickPos, 400 + i * 50, enemyNum, 0);
        if(enemyNum.size() == 0){
            // chipPickOK = true;
            enemyNum.clear();
            return chipPickPos;
        }
    }
    return CGeoPoint(3800, 0);
    // if(!chipPickOK){
    //     return CGeoPoint(3800 * leftFlag, 0);
    // }
}

//混乱状态下的接球点
CGeoPoint CMessiDecisionNew::judgeMessPickUpPos(){
    if(messCenter.x() <= 0){
        pickupPos = CGeoPoint((messCenter.x() + 1000), 0);
    }
    else if(messCenter.x() > 0 && messCenter.x() < 4200){
        pickupPos = CGeoPoint(3000, 0);
    }
    return pickupPos;
}

// 生成传球信息
void CMessiDecisionNew::generatePassInfo(){
    normalCanKick = false;
    forceChip = false;
    // variables
    CGeoPoint leaderPosition = pVision->ourPlayer(leaderNum).Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, pVision->ourPlayer(leaderNum).Dir());
    CGeoPoint receiverPosition = pVision->ourPlayer(receiverNum).Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, pVision->ourPlayer(receiverNum).Dir());
    CGeoPoint ballPosition = pVision->ball().Pos();
    double interTime2;
    canPass = false;
    const static double riskPosX = PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 4*PARAM::Vehicle::V2::PLAYER_SIZE;
    const static double riskPassX = PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 10*PARAM::Vehicle::V2::PLAYER_SIZE;
    weakSide = ZSkillUtils::instance()->calculateWeakSideArea(vision); 
    // 维护最佳平射点和挑射点
    flatPassPos = Utils::IsInField(ZCUDAModule::instance()->getBestFlatPass()) ? ZCUDAModule::instance()->getBestFlatPass() : flatPassPos;
    chipPassPos = Utils::IsInField(ZCUDAModule::instance()->getBestChipPass()) ? ZCUDAModule::instance()->getBestChipPass() : chipPassPos;
    // 计算传球点信息
    PASS::maxPassScore = max(ZCUDAModule::instance()->getBestFlatPassQ(), ZCUDAModule::instance()->getBestChipPassQ());
    PASS::flatPassQ = ZCUDAModule::instance()->getBestFlatPassQ();
    PASS::chipPassQ = ZCUDAModule::instance()->getBestChipPassQ();
    if(Utils::InTheirPenaltyArea(leaderPos, 1500) || divideArea(leaderPos) == middleSideWayArea || divideArea(flatPassPos) == middleSideWayArea){
        PASS::flatPassQ *= 1.1;
    }
    if(leaderPos.x() <= -1500){
        PASS::chipPassQ *= 1.1;
    }
    if(divideArea(chipPassPos) == frontSideWayArea) PASS::chipPassQ *= 1.1; // mly, 6.2
    if(pVision->ball().X() < chipLine){
        isFlat = false;
        forceChip = true;
    }
    // 选择平射点或者挑射点
    if(Utils::IsInField(flatPassPos) && Utils::IsInField(chipPassPos)){
        isFlat = PASS::chipPassQ - PASS::flatPassQ > PASS::CHOOSE_FLAT_DIFF ? false : true;
    }
    else if(Utils::IsInField(chipPassPos)){
        isFlat = false;
    }
    else if(Utils::IsInField(flatPassPos)){
        isFlat = true;
    }
    isFlat = forceChip ? 0 : isFlat;
    //特殊情况，CUDA平射挑射都算不出来，那么一直更新跑位点
    if (ZCUDAModule::instance()->getBestFlatPassQ() == -9999 && ZCUDAModule::instance()->getBestChipPassQ() == -9999)
    {
        generateOtherRunPos();
        lastUpdateRunPosCycle = cycle;
        if (RECALCULATE::recomputeCondition == "PASS TO BACK")
        {
            receiverPos = pVision->ourPlayer(leaderNum).Pos().y() < 0 ? STATIC_POS[0] : STATIC_POS[1];
        }
    }
    int lastReceiverNum = receiverNum;

    //wanglijie note, flat pass
    if(isFlat && Utils::IsInField(flatPassPos)){
        passTarget = flatPassPos;
        // receiverPos = passTarget;
        normalPassVel = BallModel::instance()->flatPassVel(pVision, passTarget, receiverNum, PASS::bufferTime, RECALCULATE::PASS_ANGLE_ERROR);
        receiverNum = ZCUDAModule::instance()->getBestFlatPassNum();
        if(Utils::InTheirPenaltyArea(passTarget, 0)){
            normalPassVel = shootVelLimit;
        }
        inValidPassCnt = 0;
        inValidShootCnt = 0;
    }
    //wanglijie note, chip pass
    else if(!isFlat && Utils::IsInField(chipPassPos)){
        passTarget = chipPassPos;
        chipReceive = passTarget;
        receiverNum = ZCUDAModule::instance()->getBestChipPassNum();
        normalPassVel = BallModel::instance()->chipPassVel(pVision, passTarget);
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1000, 1000), QString("bsbssbssbsbbssbsbsbssbsbsbssbs").toLatin1(), COLOR_GREEN);
        if(Utils::InTheirPenaltyArea(chipReceive, 0)){
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1000), QString("in penalty areaaaaaaaaaaaaaa").toLatin1(), COLOR_GREEN);
            CGeoPoint controlPoint = passTarget + Utils::Polar2Vector(9000, (passTarget - ballPosition).dir());
            CGeoSegment passSeg(passTarget, controlPoint);
            // GDebugEngine::Instance()->gui_debug_msg(WorldModel::Instance()->penaltyIntersection(passSeg), QString("penalty intersection aaaaaaaaaaaaaaaaaaaaaaa").toLatin1(), COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_x(WorldModel::Instance()->penaltyIntersection(passSeg));
            chipReceive = WorldModel::Instance()->penaltyIntersection(passSeg) + Utils::Polar2Vector(PARAM::Field::MAX_PLAYER_SIZE, (passTarget - ballPosition).dir());
            // GDebugEngine::Instance()->gui_debug_msg(chipReceive, QString("sbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb").toLatin1(), COLOR_GREEN);
            normalPassVel = BallModel::instance()->chipPassVel(pVision, passTarget);
            passVel = normalPassVel;
        }
        inValidPassCnt = 0;
        inValidShootCnt = 0;
    }

    //wanglijie note not flat or chip pass, so passing to fixed points
    else{
        passTarget = leaderPos.y() < 0 ? CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500, PARAM::Field::PENALTY_AREA_WIDTH / 2 + 500) :
                                                CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500, - PARAM::Field::PENALTY_AREA_WIDTH / 2 - 500);
    }

    //judge passing
    CVector passLine = passTarget - ballPosition;
    //特殊情况放宽条件:禁区附近
    if(!isFlat && Utils::InTheirPenaltyArea(receiverPos, 1000) && receiverPos.x() > riskPosX && leaderPosition.x() > riskPassX){
        canPass = true;
        normalCanKick = true;
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 400), QString("in penalty area").toLatin1(), COLOR_GREEN);

    }
    //非自传的平射点
    else if(isFlat && ZSkillUtils::instance()->validShootPos(pVision, leaderPosition, normalPassVel, receiverPos, interTime2, RECALCULATE::THEIR_RESPONSE_TIME, RECALCULATE::IGNORE_CLOSE_ENEMY_DIST, true, RECALCULATE::IGNORE_THEIR_GUARD, INTER_DEBUG)){
        canPass = true;
        normalCanKick = true;
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 800), QString("can shoot after pass").toLatin1(), COLOR_GREEN);
    }
    //挑射点
    else if (!isFlat && ZSkillUtils::instance()->validChipPos(pVision, leaderPosition, normalPassVel, receiverPos, RECALCULATE::THEIR_CHIP_RESPONSE_TIME, RECALCULATE::IGNORE_THEIR_GUARD, INTER_DEBUG)){
        canPass = true;
        normalCanKick = true;
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 600), QString("can chip after pass").toLatin1(), COLOR_GREEN);
    }
    else if(pVision->ball().Pos().x() < chipLine){
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 200), QString("smaller than chipLine").toLatin1(), COLOR_GREEN);
        normalCanKick = true;
    }
    else if(isTouching){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 1600), QString("is touching").toLatin1(), COLOR_GREEN);
        normalCanKick = true;
    }
    else if(pVision->ourPlayer(receiverNum).Pos().dist(passTarget) < 1500){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 2200), QString("receiver near target").toLatin1(), COLOR_GREEN);
        normalCanKick = true;
    }
    // 当receiver离挑球点比较近的时候踢出
    // //can't pass cases
    // bool distantChip = (pVision->ourPlayer(leaderNum).Pos().dist(passTarget) > 3500 && leaderPos.x() < chipLine);
    // if(!isFlat && pVision->ourPlayer(receiverNum).Pos().dist(passTarget) > 2000 && !distantChip){ //Jack note, avoid distant flat pass
    //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 1000), QString("too distant %1").arg(receiverNum).toLatin1(), COLOR_GREEN);
    //     normalCanKick = false;
    // }
    // // receiver 接不到球
    // if (isFlat && !Utils::InTheirPenaltyArea(passTarget, 1000) && predictedTime(pVision->ourPlayer(receiverNum), passTarget) > 1.5 * BallSpeedModel::Instance()->timeForVelocityDist(normalPassVel * passLine.unit(), ballPosition.dist(passTarget))){
    //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 1200), QString("ball model check %1").arg(receiverNum).toLatin1(), COLOR_GREEN);
    //     normalCanKick = false;
    // }
    // if(!isFlat&&!Utils::IsInField(passTarget, 500)){
    //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 1400), QString("out of field %1").arg(receiverNum).toLatin1(), COLOR_GREEN);
    //     normalCanKick = false;
    // }
    // NO KICK计数
    if ((leaderPosition.dist(ballPosition) < HOLDBALL_DIST || RobotSensor::Instance()->IsInfraredOn(leaderNum)) && !canPass) PASS::NO_KICK_CNT = PASS::NO_KICK_CNT < static_cast<int>(PARAM::Vision::FRAME_RATE * PASS::MAX_NO_KICK) ? PASS::NO_KICK_CNT + 1 : static_cast<int>(PARAM::Vision::FRAME_RATE * PASS::MAX_NO_KICK);
    else PASS::NO_KICK_CNT = 0;
    // didn't kick for a long time or need clear
    if (PASS::NO_KICK_CNT >= static_cast<int>(PARAM::Vision::FRAME_RATE * PASS::MAX_NO_KICK * 1.5)){
        passTarget = leaderPos.y() < 0 ? CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500, PARAM::Field::PENALTY_AREA_WIDTH / 2 + 500) :
                                                       CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500, - PARAM::Field::PENALTY_AREA_WIDTH / 2 - 500);
        if(passTarget.dist(leaderPos) > PARAM::Field::PITCH_LENGTH * 5 / 12)
        {
            double dir = (passTarget - leaderPos).dir();
            chipReceive = passTarget = leaderPos + Utils::Polar2Vector(PARAM::Field::PITCH_LENGTH * 5 / 12, dir);
        }
        normalPassVel = BallModel::instance()->chipPassVel(pVision, passTarget);
        isFlat = false;
        canPass = true;
        canKick = true;
        normalCanKick = true;
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 1800), QString("long time no kick").toLatin1(), COLOR_GREEN);
    }
    if (leaderPosition.x() <= (DOUBLE_STRIKER ? 0 : chipLine)) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(400, 1800), QString("force chip").toLatin1(), COLOR_GREEN);
        if (weakSide == LEFTSIDE) {
            passTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500, PARAM::Field::PENALTY_AREA_WIDTH / 2 + 500);
        } else if (weakSide == RIGHTSIDE) {
            passTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500, - PARAM::Field::PENALTY_AREA_WIDTH / 2 - 500);
        } else {
            passTarget = leaderPos.y() > 0 ? CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500, PARAM::Field::PENALTY_AREA_WIDTH / 2 + 500) :
                                                       CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500, - PARAM::Field::PENALTY_AREA_WIDTH / 2 - 500);
        }
        if(passTarget.dist(leaderPos) > PARAM::Field::PITCH_LENGTH * 5 / 12)
        {
            double dir = (passTarget - leaderPos).dir();
            chipReceive = passTarget = leaderPos + Utils::Polar2Vector(PARAM::Field::PITCH_LENGTH * 5 / 12, dir);
        }
        normalPassVel = BallModel::instance()->chipPassVel(pVision, passTarget);
        isFlat = false;
        canPass = true;
        canKick = true;
        normalCanKick = true;
    }
    CGeoSegment passSeg(passTarget, pVision->ball().Pos());
    if (isFlat) {
        if (canKick) {
            for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
                if (pVision->theirPlayer(i).Valid() && !Utils::InTheirPenaltyArea(pVision->theirPlayer(i).Pos(), 0)){
                    auto enemyPos = pVision->theirPlayer(i).Pos();
                    auto enemyProj = passSeg.projection(enemyPos);
                    if (enemyProj.dist(enemyPos) < 2 * PARAM::Vehicle::V2::PLAYER_SIZE && passSeg.IsPointOnLineOnSegment(enemyProj)){
                        isFlat = false;
                        chipReceive = passTarget;
                        break;
                    }
                }
            }
        }
        if (isTouching) {
            for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
                if (pVision->ourPlayer(i).Valid() || receiverNum != i || leaderNum != i){
                    auto allayPos = pVision->ourPlayer(i).Pos();
                    auto allayProj = passSeg.projection(allayPos);
                    if (allayProj.dist(allayPos) < PARAM::Vehicle::V2::PLAYER_SIZE && passSeg.IsPointOnLineOnSegment(allayProj)){
                        normalCanKick = false;
                        break;
                    }
                }
            }
        }
    }
    if((leaderPosition.dist(ballPosition) < HOLDBALL_DIST || RobotSensor::Instance()->IsInfraredOn(leaderNum)) && !normalCanKick){
            inValidPassCnt = inValidPassCnt >= RECALCULATE::MAX_INVALID_CNT ? RECALCULATE::MAX_INVALID_CNT : inValidPassCnt + 1;
    }
    else {
        inValidPassCnt = 0;
    }

    if((leaderPosition.dist(ballPosition) < HOLDBALL_DIST || RobotSensor::Instance()->IsInfraredOn(leaderNum)) && !canPass){
        inValidShootCnt = inValidShootCnt >= RECALCULATE::MAX_INVALID_CNT ? RECALCULATE::MAX_INVALID_CNT : inValidShootCnt + 1;
     }
    else {
        inValidShootCnt = 0;
    }
    // 计算能否直接传球
    canDirectPass = false;   //wang lijie notes 直接传球应当在防守反击，撞墙配合时使用
    if (!NO_DIRECT) {
        if((cycle - lastDirectCycle > RECALCULATE::MAX_DIRECT_CNT && (!(canKick && leaderState == Pass)) || leaderState == Dribble) || PASS::directPassQ < 0){
            ZCUDAModule::instance()->calculateDirectPass();
            lastDirectCycle = cycle;
        }
        PASS::directPassQ = ZCUDAModule::instance()->getBestDirectQ();
        directPassTarget = ZCUDAModule::instance()->getBestDirectPoint();
        PASS::maxPassScore = max(PASS::maxPassScore, PASS::directPassQ);

        //wang lijie add, directPassTarget check
        bool directSafe = false;
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(800, 200), QString("leaderDir %1").arg(pVision->ourPlayer(leaderNum).Dir()).toLatin1(), COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(800, 400), QString("passLineDir %1").arg(atan2(directPassTarget.y() - leaderPos.y(), directPassTarget.x() - leaderPos.x())).toLatin1(), COLOR_GREEN);
        if(divideArea(CGeoPoint(directPassTarget.x(), directPassTarget.y())) == backMidWayArea || divideArea(CGeoPoint(directPassTarget.x(), directPassTarget.y())) == backSideWayArea){
            directSafe = false;
        }
        else if(leaderPos.x() > 1000){
            if((leaderPos.x() - directPassTarget.x()) >= 500){
                directSafe = false;
            }
            else if(directPassTarget.x() >= PARAM::Field::PITCH_LENGTH * 11 / 24){
                directSafe = false;
            }
        }
        else if(leaderPos.dist(directPassTarget) >= PARAM::Field::PITCH_LENGTH/2 || leaderPos.dist(directPassTarget) <= PARAM::Field::PITCH_LENGTH / 12){
            directSafe = false;
        }
        else if(pVision->ourPlayer(receiverNum).Pos().dist(directPassTarget) >= PARAM::Field::PITCH_LENGTH / 4){
            directSafe = false;
        }
        else if(fabs(leaderPos.x() - directPassTarget.x()) <= 500){
            directSafe = false;
        }
        else if(divideArea(CGeoPoint(ballPosition.x(), ballPosition.y())) == frontSideWayArea && leaderPos.x() >= 4200){
            directSafe = false;
        }
        else if(fabs(Utils::Normalize(pVision->ourPlayer(leaderNum).Dir() - (directPassTarget - leaderPos).dir())) >= PARAM::Math::PI / 10){
            directSafe = false;
        }
        else if(leaderPos.x() < -1000){
            directSafe = false;
        }

        else{
            directSafe = true;
        }
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-2000) * (IS_RIGHT ? -1 : 1), QString("directSafe: %1").arg(directSafe).toLatin1(), COLOR_GREEN);
        if(PASS::directPassQ > PASS::flatPassQ * PASS::DIRECT_PASS_THRESHOLD && PASS::directPassQ > PASS::chipPassQ * PASS::DIRECT_PASS_THRESHOLD && (!canShoot || NO_SHOOT) && directSafe){
            canDirectPass = true;
            canKickNow = true;
            passTarget = directPassTarget;
            directPassVel = BallModel::instance()->flatPassVel(pVision, directPassTarget, receiverNum, PASS::bufferTime, RECALCULATE::PASS_ANGLE_ERROR); // 0.85
            // receiverNum = ZCUDAModule::instance()->getBestDirectNum();
            // receiverPos = directPassTarget;
        }
    }
    canWeakSidePass = false;   
    if (useWeakSidePass && (fabs(leaderPos.x()) < PASS::WEAK_PASS_LINE && fabs(leaderPos.y()) > PASS::WEAK_PASS_SIDE)){
        canWeakSidePass = false;   
        if((cycle - lastWeakSideCycle > RECALCULATE::MAX_WEAKSIDE_CNT && (!(canKick && leaderState == Pass)) || leaderState == Dribble) || PASS::weakSidePassQ < 0){
            ZCUDAModule::instance()->calculateWeakSidePass();
            lastWeakSideCycle = cycle;
        }
        PASS::weakSidePassQ = ZCUDAModule::instance()->getBestWeakSideQ();
        PASS::maxPassScore = max(PASS::maxPassScore, PASS::weakSidePassQ);
        weakSideTarget = ZCUDAModule::instance()->getBestWeakSidePos();

        //lhc add, weakSideTarget check
        bool weakSideSafe = true;
        if(divideArea(weakSideTarget) == backMidWayArea || divideArea(weakSideTarget) == backSideWayArea){
            weakSideSafe = false;
        }else if(fabs(Utils::Normalize(pVision->ourPlayer(leaderNum).Dir() - (weakSideTarget - leaderPos).dir())) >= PARAM::Math::PI / 3){
            weakSideSafe = false;
        }
    
        if(PASS::weakSidePassQ > 0 && PASS::weakSidePassQ > PASS::flatPassQ * PASS::WEAK_PASS_THRESHOLD && PASS::weakSidePassQ > PASS::chipPassQ * PASS::WEAK_PASS_THRESHOLD && (!canShoot || NO_SHOOT) && weakSideSafe){
            canWeakSidePass = true;
            CGeoSegment passLine(leaderPos, weakSideTarget);
            // auto receiverProj = passLine.projection(pVision->ourPlayer(receiverNum).Pos());
            // CGeoSegment receiverLine(leaderPos, receiverProj);
            bool weakCanFlat = true;
            for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
                if (pVision->theirPlayer(i).Valid()){
                    auto enemyPos = pVision->theirPlayer(i).Pos();
                    auto enemyProj = passLine.projection(enemyPos);
                    if (enemyProj.dist(enemyPos) < 4 * PARAM::Vehicle::V2::PLAYER_SIZE && passLine.IsPointOnLineOnSegment(enemyProj)){
                        weakCanFlat = false;
                        break;
                    }
                }
            }
            if (weakCanFlat){
                isFlat = true;
                weakSidePassVel = BallModel::instance()->flatPassVel(pVision, weakSideTarget, receiverNum, PASS::bufferTime, RECALCULATE::PASS_ANGLE_ERROR);
            } else {
                isFlat = false;
                weakSidePassVel = BallModel::instance()->chipPassVel(pVision, weakSideTarget) * 0.9;
            }
            passTarget = weakSideTarget;
            // receiverNum = ZCUDAModule::instance()->getBestWeakSideNum();
            // receiverPos = weakSideTarget;
        }
    } else {
        canWeakSidePass = false;
        weakSideTarget = CGeoPoint(-9999, -9999);
        PASS::weakSidePassQ = -9999;
    }

    if (ONLY_FLAT && Utils::IsInField(flatPassPos)) { // 4.21, only flat
    forceChip = false;
    isFlat = true;
    passTarget = flatPassPos;
    receiverNum = ZCUDAModule::instance()->getBestFlatPassNum();
    normalPassVel = BallModel::instance()->flatPassVel(
        pVision, passTarget, receiverNum, PASS::bufferTime, RECALCULATE::PASS_ANGLE_ERROR
    );
    if (Utils::InTheirPenaltyArea(passTarget, 0)) {
        normalPassVel = shootVelLimit;
    }
}
}

//生成盘带信息
void CMessiDecisionNew::generateDribbleInfo(){
    //计算能否盘带推进，生成推进的目标点信息
    
    if(cycle - lastCalculateDribbleCycle > RECALCULATE::DRIBBLE_INTERVAL && !NO_SELFPASS){
        PASS::selfPassScore = ZCUDAModule::instance()->getBestSelfPassQ();
        dribbleTarget = ZCUDAModule::instance()->getBestSelfPass();
        if((divideArea(leaderPos) == middleSideWayArea || divideArea(leaderPos) == frontSideWayArea || divideArea(leaderPos) == backSideWayArea) && !selfpassTestMode){
            double length = leaderPos.dist(getFinalSelfPassPos());
            // lhc changed 2025.2.18, used a more simple and understandable way
                // the formmer way 
                // CGeoPoint wVector = CGeoPoint((getFinalSelfPassPos().x() - leaderPos.x()) / length , (getFinalSelfPassPos().y() - leaderPos.y()) / length);
                // CGeoPoint(leaderPos.x() + 1200 * wVector.x(), leaderPos.y() + 1200 * wVector.y());
            CVector wVector = getFinalSelfPassPos() - leaderPos;
            dribbleTarget = leaderPos + 1200 * wVector.unit();
        }
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -3200), QString("dribbleTarget: (%1, %2)").arg(dribbleTarget.x()).arg(dribbleTarget.y()).toLatin1(), COLOR_GREEN);
        lastCalculateDribbleCycle = cycle;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2500, -2500), QString("DRIBBLETARGET: %1, %2").arg(dribbleTarget.x()).arg(dribbleTarget.y()).toLatin1(), COLOR_GREEN);
    }
    PASS::selfPassScore = PASS::selfPassScore - dribbleKeepCnt * selfPassDecayStep;
    dribbleDistance = pVision->ourPlayer(leaderNum).Pos().dist(dribbleTarget);
    //wang lijie change
    if (dribbleKeepCnt * selfPassDecayStep > 5) {
        forceSelfPass = false;
    } else if (dribbleKeepCnt * selfPassDecayStep < 1) {
        forceSelfPass = pVision->getValidNum() <= 1 || (leaderPos.x() > -2000 && leaderPos.x() < 1800 && pVision->ball().Pos().x() > -2000 && divideArea(leaderPos) ==middleSideWayArea && divideArea(pVision->ball().Pos()) ==middleSideWayArea && (PASS::maxPassScore < sideSelfPassDiff) && !canWeakSidePass && sideSelfPass);
    }
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2500, -2000), QString("forceSelfPass: %1").arg(forceSelfPass).toLatin1(), COLOR_GREEN);
    // forceSelfPass = 1;
    double maxScore = max(PASS::maxPassScore, PASS::maxShootScore);
    maxScore = max(maxScore, PASS::directPassQ / PASS::DIRECT_PASS_THRESHOLD);
    maxScore = max(maxScore, PASS::weakSidePassQ / PASS::WEAK_PASS_THRESHOLD);
    if(PASS::selfPassScore > maxScore + PASS::CHOOSE_SELFPASS_DIFF && !forceChip){
        canDribble = true;
        canPass = false;
        canDirectPass = false;
    }
    else if(PASS::selfPassScore < maxScore - PASS::CHOOSE_SELFPASS_DIFF){
        canDribble = false;
    }
    if(forceSelfPass && !forceChip){
        canDribble = true;
        canPass = false;
        canDirectPass = false;
    }
}

//Muller running
void CMessiDecisionNew::generateOtherRunPos() {
    MullerRunModule::Instance()->generateRunPos(pVision, receiverPos, leaderPos);
    otherPos[0] = MullerRunModule::Instance()->runPos(0);
    otherPos[1] = MullerRunModule::Instance()->runPos(1);
    otherPos[2] = MullerRunModule::Instance()->runPos(2);
    otherPos[3] = MullerRunModule::Instance()->runPos(3);
    otherPos[4] = MullerRunModule::Instance()->runPos(4);
    otherPos[5] = MullerRunModule::Instance()->runPos(5);
    lastUpdateRunPosCycle = cycle;
}

// 门将开大脚时的传球点
CGeoPoint CMessiDecisionNew::goaliePassPos() {
    CGeoPoint leaderPos = pVision->ourPlayer(leaderNum).Pos();
    // leader在前场时传leader
    if(leaderPos.x() > 0 && Utils::IsInField(leaderPos, 0)){
        return leaderPos;
    }
    // 否则传到对方禁区前沿制造混乱, 6000是最大挑球距离
    else if(vision->ball().Y() > 0){
        return vision->ball().Pos() + Utils::Polar2Vector(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Math::PI /6);}
    else{
        return vision->ball().Pos() + Utils::Polar2Vector(PARAM::Field::PITCH_LENGTH / 2, PARAM::Math::PI /6);}
}

//任意球传球点
CGeoPoint CMessiDecisionNew::freeKickPos() {
    return ZCUDAModule::instance()->getBestFreeKickPos();
}

//任意球直接射门
bool CMessiDecisionNew::canDirectKick() {
    CGeoPoint ballPos;
    if(vision->getCurrentRefereeMsg() == "OurBallPlacement") {
        ballPos = vision->getBallPlacementPosition();
    }
    else {
        ballPos = vision->ball().Pos();
    }
    double interTime = 0.0;

    return ShootModule::Instance()->canShootFrom(vision, ballPos, interTime);
}

//wang lijie add , carry from zattack, 最终的自传点
CGeoPoint CMessiDecisionNew::getFinalSelfPassPos()
{
    double leftDist = getPosSafeDist(finalSelfPassPosCandidates[0]);
    double middleDist = getPosSafeDist(finalSelfPassPosCandidates[1]);
    double rightDist = getPosSafeDist(finalSelfPassPosCandidates[2]);
    CGeoPoint finalPos = finalSelfPassPosCandidates[1];
    double finalSafeDist = middleDist;
    if (leftDist > finalSafeDist)
    {
        finalPos = finalSelfPassPosCandidates[0];
        finalSafeDist = leftDist;
    }
    if (rightDist > finalSafeDist)
    {
        finalPos = finalSelfPassPosCandidates[2];
        finalSafeDist = rightDist;
    }
    if(divideArea(leaderPos) == middleSideWayArea || divideArea(leaderPos) == frontSideWayArea || divideArea(leaderPos) == backSideWayArea){
    bool inLeft = false;
    bool inRight = false;
    bool enemyInLeft = false;
    bool enemyInRight = false;
    bool enemyInMidLeft = false;
    bool enemyInMidRight = false;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(i != leaderNum){
            if(divideArea(pVision->theirPlayer(i).Pos()) == middleSideWayArea ){
                if(pVision->theirPlayer(i).Pos().y() < 0){
                    enemyInRight = true;
                }
                else{
                    enemyInLeft = true;
                }
            }
            if(divideArea(pVision->theirPlayer(i).Pos()) == middleMidWayArea ){
                if(pVision->theirPlayer(i).Pos().y() < 0){
                    enemyInMidRight = true;
                }
                else{
                    enemyInMidLeft = true;
                }
            }
        }
    }
    if(MidddleSelfpass){
        if(enemyInMidLeft && enemyInMidRight){
            if(leaderPos.y() > 0)
            finalPos = CGeoPoint(4600, 3300);
            else
            finalPos = CGeoPoint(4600, -3300);
        }
        else{
        if(enemyInLeft && !enemyInRight){
            if(leaderPos.y() > 0)
            finalPos = CGeoPoint(3600, -800);
            else
            finalPos = CGeoPoint(4600, -3300);
        }
        else if(enemyInRight && !enemyInLeft){
            if(leaderPos.y() > 0)
            finalPos = CGeoPoint(4600, 3300);
            else
            finalPos = CGeoPoint(3600, 800);
        }
        else if(enemyInRight && enemyInLeft){
            if(leaderPos.y() > 0)
            finalPos = CGeoPoint(3600, 800);
            else
            finalPos = CGeoPoint(3600, -800);
        }
        else if(!enemyInRight && !enemyInLeft){
            if(leaderPos.y() > 0)
            finalPos = CGeoPoint(4600, 3300);
            else
            finalPos = CGeoPoint(4600, -3300);
        }
    }
    }
    else{
        if(leaderPos.y() > 0)
            finalPos = CGeoPoint(4000, 3000);
        else
            finalPos = CGeoPoint(4000, -3000);
    }
    }
    GDebugEngine::Instance()->gui_debug_msg(finalPos, QString("FinalSelfPassPos").toLatin1(), COLOR_CYAN);
    return finalPos;
}

// selfpass 安全性评估， from zattack
double CMessiDecisionNew::getPosSafeDist(CGeoPoint candidate)
{
    int robotNum = leaderNum;     //task().executor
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

void CMessiDecisionNew::showDebug()
{
    // GDebugEngine::Instance()->gui_debug_arc(pVision->ball().Pos(), 4300, 0, 360, COLOR_PURPLE);
    // GDebugEngine::Instance()->gui_debug_arc(leaderPos, 4300, 0, 360, COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-200) * (IS_RIGHT ? -1 : 1), QString("leader: %1  receiver: %2  substitute: %3").arg(leaderNum).arg(receiverNum).arg(substituteNum).toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-400) * (IS_RIGHT ? -1 : 1), QString("canKickNow: %1 WeakSidePassScore: %2").arg(canKickNow).arg(PASS::weakSidePassQ,3,'f',2).toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-600) * (IS_RIGHT ? -1 : 1), QString("SelfPassScore: %1 PassScore: %2 ShootScore: %3 DirectScore: %4").arg(PASS::selfPassScore,3,'f',2).arg(PASS::maxPassScore,3,'f',2).arg(PASS::maxShootScore,3,'f',2).arg(PASS::directPassQ,3,'f',2).toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-800) * (IS_RIGHT ? -1 : 1), QString("isFlat: %1  canKick: %2 normalCanKick %3  Flat: %4  Chip: %5").arg(isFlat).arg(canKick).arg(normalCanKick).arg(PASS::flatPassQ).arg(PASS::chipPassQ).toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-1000) * (IS_RIGHT ? -1 : 1), QString("leaderState: ").toLatin1() + getLeaderStateStr(leaderState).c_str() + QString(" lastChangedLeaderState: ").toLatin1() + getLeaderStateStr(lastChangedLeaderState).c_str(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 2000) * (IS_RIGHT ? -1 : 1), QString("MessiState: ").toLatin1() + getMessiStateStr().c_str(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-1200) * (IS_RIGHT ? -1 : 1), QString("passVel: %1").arg(passVel).toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(leaderPos, QString("LeaderPos").toLatin1(), COLOR_CYAN);
    GDebugEngine::Instance()->gui_debug_msg(receiverPos, QString("receiverPos").toLatin1(), COLOR_CYAN);
    GDebugEngine::Instance()->gui_debug_msg(passTarget, QString("PassTarget").toLatin1(), COLOR_PURPLE);
    GDebugEngine::Instance()->gui_debug_msg(shootTarget, QString("ShootTarget").toLatin1(), COLOR_PURPLE);
    GDebugEngine::Instance()->gui_debug_msg(dribbleTarget, QString("DribbleTarget").toLatin1(), COLOR_PURPLE);
    GDebugEngine::Instance()->gui_debug_msg(weakSideTarget, QString("WeakSideTarget").toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(chipPassPos, QString("ChipPassPos").toLatin1(), COLOR_PURPLE)   ;
    GDebugEngine::Instance()->gui_debug_msg(chipReceive, QString("ChipReceive").toLatin1(), COLOR_PURPLE);

    // GDebugEngine::Instance()->gui_debug_arc(weakSideTarget, 100, 0, 360, COLOR_RED)   ;
    // GDebugEngine::Instance()->gui_debug_arc(weakSideTarget, 75, 0, 360, COLOR_RED)   ;
    // GDebugEngine::Instance()->gui_debug_arc(weakSideTarget, 50, 0, 360, COLOR_RED)   ;
    // GDebugEngine::Instance()->gui_debug_arc(freeKickFlatPosChosen, 100, 0, 360, COLOR_GREEN)   ;
    // GDebugEngine::Instance()->gui_debug_arc(freeKickFlatPosChosen, 75, 0, 360, COLOR_GREEN)   ;
    // GDebugEngine::Instance()->gui_debug_arc(freeKickFlatPosChosen, 50, 0, 360, COLOR_GREEN)   ;
    GDebugEngine::Instance()->gui_debug_msg(flatPassPos, QString("FlatPassPos").toLatin1(), COLOR_PURPLE);
    // GDebugEngine::Instance()->gui_debug_msg(goaliePassPos(), QString("GoaliePassPos").toLatin1(), COLOR_PURPLE);
    GDebugEngine::Instance()->gui_debug_msg(directPassTarget, QString("directPassTarget").toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(target, QString("Target").toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(pickupPos + CVector(100, 100), QString("Pickup").toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-1600) * (IS_RIGHT ? -1 : 1), QString("canShoot: %1 canPass: %2 canDribble %3 canDirectPass %4 canWeakPass %5").arg(canShoot).arg(canPass).arg(canDribble).arg(canDirectPass).arg(canWeakSidePass).toLatin1(), COLOR_GREEN);
    auto ball = pVision->ball();
    static CVector lastBallVel = ball.Vel();
    CVector ballAcc = (ball.Vel() - lastBallVel)*PARAM::Vision::FRAME_RATE;
    lastBallVel = ball.Vel();
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-1800) * (IS_RIGHT ? -1 : 1), QString("ball: %1 %2").arg(ball.Vel().mod(),3,'f',0).arg(ballAcc.mod(),3,'f',0).toLatin1(), COLOR_GREEN);
    if (weakSide == WeakSideArea::LEFTSIDE) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2 - 200, PARAM::Field::PITCH_WIDTH / 4) * (IS_RIGHT ? -1 : 1), QString("WeakSide: LEFT").toLatin1(), COLOR_GREEN);
    } else if (weakSide == WeakSideArea::RIGHTSIDE) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2 - 200, -PARAM::Field::PITCH_WIDTH / 4) * (IS_RIGHT ? -1 : 1), QString("WeakSide: RIGHT").toLatin1(), COLOR_GREEN);
    } else {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH / 5, 0) * (IS_RIGHT ? -1 : 1), QString("no WeakSide").toLatin1(), COLOR_GREEN);
    }
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-1800) * (IS_RIGHT ? -1 : 1), QString("leftFlag: %1").arg(leftFlag).toLatin1(), COLOR_GREEN);

    if(REF_DEBUG)
        RefereeBoxInterface::Instance()->showDebug();
        double VECTOR = IS_RIGHT ? -1 : 1;
        int curBotsNum = pVision->getValidNum() + (pVision->ourPlayer(goalieNum).Valid() ? 1 : 0);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint((-PARAM::Field::PITCH_LENGTH/2 + 2200)*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 200)*VECTOR), QString("                   InPlay: %1").arg(curBotsNum).toLatin1(), COLOR_GRAY);
        if(curBotsNum < RefereeBoxInterface::Instance()->getMaxPlayer()) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint((-PARAM::Field::PITCH_LENGTH/2 + 2200)*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 400)*VECTOR), "More bots allowed!!" ,COLOR_GREEN, 0, 130, 62);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -500), QString("FlatFreeKick %1").arg(freeKickFlatPass()).toLatin1(), 2);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -700), QString("KickOffdirect %1").arg(kickOffDirect()).toLatin1(), 2);
    if(isFlat)
        GDebugEngine::Instance()->gui_debug_line(pVision->ball().Pos(), target, COLOR_ORANGE);
    else if(!isFlat)
        GDebugEngine::Instance()->gui_debug_line(pVision->ball().Pos(), target, COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 3000), RECALCULATE::recomputeCondition.toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 2800), STATE::leaderChooseState.toLatin1(), 2);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 2800), QString("cycle %1").arg(cycle).toLatin1(), 2);
    // GDebugEngine::Instance()->gui_debug_msg(leaderWaitPos, QString("LeaderWaitPos").toLatin1(), COLOR_GREEN);
    if(DOUBLE_STRIKER){
        GDebugEngine::Instance()->gui_debug_msg(LautaroWaitPos, QString("LautaroWaitPos").toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_arc(LautaroWaitPos , 600, 0, 360, 4, 0);
    }
    if(vision->getCurrentRefereeMsg() == "OurDirectKick" || vision->getCurrentRefereeMsg() == "OurIndirectKick") {
        GDebugEngine::Instance()->gui_debug_line(freeKickFlatPosChosen, pVision->ball().Pos(), COLOR_PURPLE);
    }
    if(SIDE_COUNTER){
        string attackMode = attackState == AttackStates::counterAttack ? "CounterAttack" : "SuppressiveAttack";
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 1800), QString("AttackState: ").toLatin1() + attackMode.c_str(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(middlePickupPos, QString("MPOS").toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(sideCounterRunPos, QString("SIDEPOS").toLatin1(), COLOR_GREEN);
    }
    GDebugEngine::Instance()->gui_debug_line(CGeoPoint(chipLine, -4500), CGeoPoint(chipLine, 4500), COLOR_ORANGE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4200, 2000), QString("meShoot %1").arg(meShoot).toLatin1(), COLOR_GREEN);
    if(NO_SHOOT){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 400), QString("Man, Are You Fucking Using NoShoot in Match?????????????????????????").toLatin1(), COLOR_GREEN);
    }
    if(shootingTheirFace){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(leaderPos.x() + 200, leaderPos.y() + 200), QString("shooting their face!!").toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 4200), QString("shooting their face %1").arg(shootingTheirFace).toLatin1(), COLOR_GREEN);
    }
    for (int i = 0; i < 6; i++) {
        GDebugEngine::Instance()->gui_debug_msg(otherPos[i], QString("OtherPos %1").arg(i).toLatin1(), COLOR_WHITE);
    }

    if (USE_SCREEN_BLOCK && screenShootValid) {
        GDebugEngine::Instance()->gui_debug_x(screenReceiverTarget, COLOR_PURPLE);
        GDebugEngine::Instance()->gui_debug_msg(screenReceiverTarget, QString("screen R:%1 E:%2 lock:%3").arg(screenBlockReceiver).arg(screenBlockEnemy).arg(std::max(0, SCREEN_BLOCK_LOCK_CYCLE - (cycle - screenBlockLockCycle))).toLatin1(), COLOR_PURPLE);
        if(screenBlockReceiver >= 0 && screenBlockReceiver < PARAM::Field::MAX_PLAYER && pVision->ourPlayer(screenBlockReceiver).Valid()) GDebugEngine::Instance()->gui_debug_line(pVision->ourPlayer(screenBlockReceiver).Pos(), screenReceiverTarget, COLOR_PURPLE);
        if(screenBlockEnemy >= 0) GDebugEngine::Instance()->gui_debug_line(screenReceiverTarget, pVision->theirPlayer(screenBlockEnemy).Pos(), COLOR_PURPLE);
    }
}

string CMessiDecisionNew::getLeaderStateStr(LeaderState leaderState)
{
    string state;
    switch (leaderState) {
    case Shoot:
        state = "Shoot";
        if(canKickNow){
            state = "DirectShoot";
        }
        // if(passVel < shootVelLimit){
        //     passVel = shootVelLimit;
        // }
        break;
    case Pass:
        state = "Pass";
        if(canDirectPass){
            state = "DirectPass";
        }
        if (canWeakSidePass){
            state = "WeakSidePass";
        }
        break;
    case Dribble:
        state = "Dribble";
        break;
    default:
        state = "none";
        break;
    }
    return state;
}

string CMessiDecisionNew::getMessiStateStr()
{
    string state;
    switch (messiState) {
    case MessiStates::Fix:
        state = "Fix";
        break;
    case MessiStates::Attack:
        state = "Attack";
        break;
    case MessiStates::Defend:
        state = "Defend";
        break;
    case MessiStates::Mess:
        state = "Mess";
        break;
    case MessiStates::Counter:
        state = "Counter";
        break;
    default:
        state = "none";
        break;
    }
    return state;
}

void CMessiDecisionNew::reset(){
    lastMessiState = MessiStates::Defend;
    messiState = MessiStates::Defend;
}

bool CMessiDecisionNew::freeKickFlatPass(){
    auto ballPlacement = pVision->getBallPlacementPosition();
    CGeoPoint nearPos = CGeoPoint(4600, 2600 * ((ballPlacement.y() > 0) ? 1 : -1));
    CGeoSegment passSeg(nearPos, ballPlacement);
    freeKickFlatPosChosen = nearPos;
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if (pVision->theirPlayer(i).Valid() && !Utils::InTheirPenaltyArea(pVision->theirPlayer(i).Pos(), 0)){
            auto enemyPos = pVision->theirPlayer(i).Pos();
            auto enemyProj = passSeg.projection(enemyPos);
            if (enemyProj.dist(enemyPos) < 2 * PARAM::Vehicle::V2::PLAYER_SIZE && passSeg.IsPointOnLineOnSegment(enemyProj)){
                return canFlatFree = false;
            }
        }
    }

    return canFlatFree = true;
    // if(pVision->ball().Pos().x() <= 200){
    //     return false;
    // }
    // // if(pVision->ball().Pos().x() >= PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH){
    // //     return false;
    // // }
    // freeKickFlatPosChosen = ZCUDAModule::instance()->getFreeKickFlatPos(); 
    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
    //     double dist = pVision->theirPlayer(i).Pos().dist(CGeoLine(freeKickFlatPosChosen, pVision->ball().Pos()).projection(pVision->theirPlayer(i).Pos()));
    //     if(dist <= 200){
    //         return false;
    //     }
    // }
    // if (fabs(Utils::Normalize((freeKickFlatPosChosen - pVision->ball().Pos()).dir() - pVision->ourPlayer(leaderNum).Dir())) < 5.0 / 180.0 * PARAM::Math::PI
    //     && fabs(Utils::Normalize((freeKickFlatPosChosen - pVision->ball().Pos()).dir() - (pVision->ball().Pos() - pVision->ourPlayer(leaderNum).Pos()).dir())) < 5.0 / 180.0 * PARAM::Math::PI) {
    //     return true;
    // }
    // return false;
}

void CMessiDecisionNew::generateFreekickDefPos(){
    freekickDefPos.clear();
    auto ballPlacement = pVision->getBallPlacementPosition();
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if (pVision->theirPlayer(i).Valid()){
            if (pVision->theirPlayer(i).Pos().dist(ballPlacement) < 500) {
                continue; // 距离球太近的敌人不考虑
            }
            CGeoPoint enemyPos = pVision->theirPlayer(i).Pos();
            CGeoPoint defPos = enemyPos + Utils::Polar2Vector(5 * PARAM::Vehicle::V2::PLAYER_SIZE, (enemyPos - ballPlacement).dir() + PARAM::Math::PI);
            freekickDefPos.push_back(std::make_pair(defPos, enemyPos.dist(CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2, 0))));
        }
    }
    std::sort(freekickDefPos.begin(), freekickDefPos.end(),
    [](const std::pair<CGeoPoint, double>& a, const std::pair<CGeoPoint, double>& b) {
        return a.second < b.second;
    });
}

// wang lijie add , for kickoff
bool CMessiDecisionNew::kickOffDirect(){

    double minDists[16];
    for(int i = 0; i <16; i++){
        minDists[i] = 1e4;
    }
    for(int i = 0; i < 16; i++){
        CGeoLine shootLine = CGeoLine(CGeoPoint(0, 0), CGeoPoint(PARAM::Field::PITCH_LENGTH/2, 800 - i * 100));
        for(int j = 0; j < PARAM::Field::MAX_PLAYER; j++){
            double dist = pVision->theirPlayer(j).Pos().dist(shootLine.projection(pVision->theirPlayer(j).Pos()));
            if(dist < minDists[i]){
                minDists[i] = dist;
            }
            if(dist <= 180){
                break;
            }
        }
    }
    int maxIndex = std::distance(minDists, std::max_element(minDists, minDists + 16));
    if(minDists[maxIndex] <= 180){
        kickOffPos = CGeoPoint(6000, 600);
        return false;
    }
    else{
        kickOffPos = CGeoPoint(PARAM::Field::PITCH_LENGTH/2, 800 - maxIndex * 100);
        return true;
    }
    kickOffPos = CGeoPoint(6000, 600);
}

//wang lijie add
void CMessiDecisionNew::judgeOneHighOneFast(){
    if(!DOUBLE_STRIKER){
        return;
    }
    else{
        CGeoPoint lastLautaroPos = LautaroWaitPos;
        if(LautaroNeedRun()){
            LautaroWaitPos = ZCUDAModule::instance()->getBestLautaroWaitPos();
            //wang lijie note, avoid distant running
            for(int i = 0; i < 10; i++){
                LautaroWaitPos = ZCUDAModule::instance()->getBestLautaroWaitPos();
                if(LautaroWaitPos.dist(lastLautaroPos) < 3200){
                    break;
                }
            }
            if(LautaroWaitPos.dist(lastLautaroPos) >= 3200){
                LautaroWaitPos = CGeoPoint(3800, -1800);
            }
        }
    }
}

//wang lijie add, 劳塔罗的跑位点
bool CMessiDecisionNew::LautaroNeedRun(){
    LautaroRound.setCenter(LautaroWaitPos);
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(pVision->theirPlayer(i).Valid()){
            CGeoPoint theirPlayerPos = pVision->theirPlayer(i).Pos();
            if(LautaroRound.inRound(theirPlayerPos) && pVision->ourPlayer(Lautaro).Pos().dist(LautaroWaitPos) < 300){
                return true;
            }
        }
        //wanglijie note, 避免重复跑位，空间压缩
        if(pVision->ourPlayer(i).Valid()){
            CGeoPoint ourPlayerPos = pVision->ourPlayer(i).Pos();
            if(ourPlayerPos.dist(pVision->ourPlayer(Lautaro).Pos()) < 500){
                return true;
            }
        }
    }
    if(cycle - lastLautaroRunCycle > LautaroRunThreshold){
        lastLautaroRunCycle = cycle;
        return true;
    }
    else{
        return false;
    }
}

//wang lijie add，选择边路
void CMessiDecisionNew::chooseSide(){
    bool inLeft = false;
    bool inRight = false;
    bool enemyInLeft = false;
    bool enemyInRight = false;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(i != leaderNum){
            if(divideArea(pVision->ourPlayer(i).Pos()) == middleSideWayArea){
                if(pVision->ourPlayer(i).Pos().x() > 0){
                    inRight = true;
                }
                else{
                    inLeft = true;
                }
            }
            if(divideArea(pVision->theirPlayer(i).Pos()) == middleSideWayArea || divideArea(pVision->theirPlayer(i).Pos()) == frontSideWayArea){
                if(pVision->theirPlayer(i).Pos().x() > 0){
                    enemyInRight = true;
                }
                else{
                    enemyInLeft = true;
                }
            }
        }
    }
    if(inLeft && inRight){
        if(enemyInLeft && !enemyInRight){
            sideWay = -1;
        }
        else if(enemyInRight && !enemyInLeft){
            sideWay = 1;
        }
        else{
            sideWay = leaderPos.y() > 0 ? -1 : 1;
        }
    }
    else if(inLeft && !inRight){
        sideWay = 1;
    }
    else if(!inLeft && inRight){
        sideWay = -1;
    }
    else{
        sideWay = leaderPos.y() > 0 ? -1 : 1;
    }
}

//判断边路反击点
void CMessiDecisionNew::judgeSideCounter(){
    if(pVision->getValidNum() <= 3){
        return;
    }
    // 不使用边路反击的情形，压制性进攻
    if(SIDE_COUNTER && attackState == AttackStates::counterAttack && messiState != MessiStates::Defend){
        //选一条边路
        chooseSide();
        //设置边路车辆的跑位点
        sideCounterRunPos = CGeoPoint(PARAM::Field::PITCH_LENGTH/4, -sideWay * PARAM::Field::PITCH_WIDTH * 7/18);
        //设置中路的车辆的接应点
        middlePickupPos = CGeoPoint(3700, 0);
        messiState = MessiStates::Counter;
        //选receiver
        double minDist  = 10000;
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
            if(pVision->ourPlayer(i).Valid()){
                double dist = pVision->ourPlayer(i).Pos().dist(sideCounterRunPos);
                if(dist < minDist){
                    sideCounterReceiver = i;
                    minDist = dist;
                }
            }
        }
    }
    lastCounterCycle = cycle;
    
}
//wang lijie add, 判断射对方脸
void CMessiDecisionNew::judgeShootFace(){
    shootingTheirFace = false;
    if(!SHOOT_THEIR_FACE || leaderPos.x() <= -PARAM::Field::PITCH_LENGTH /12 || vision->ball().Pos().x() <= -PARAM::Field::PITCH_LENGTH / 12 
    || leaderPos.x() >= PARAM::Field::PITCH_LENGTH / 6 || vision->ball().Pos().x() >= PARAM::Field::PITCH_LENGTH / 6){
        shootingTheirFace = false;
        return;
    }
    if(PASS::maxPassScore <= PASS::SHOOT_THEIR_FACE_THRESHOLD && PASS::selfPassScore <= PASS::SHOOT_THEIR_FACE_THRESHOLD && !canShoot && !canDirectPass){
        double closestDist = 10000;
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
            if(pVision->theirPlayer(i).Valid()){
                double dist = pVision->theirPlayer(i).Pos().dist(vision->ball().Pos());
                if(dist < closestDist){
                    closestDist = dist;
                    enemyFace = i;
                }
            }
        }
        if(closestDist <= 1000){
            shootingTheirFace = true;
        }
    }
}

void CMessiDecisionNew::chooseSubstitution()
{
    static int lastSubstituteCycle = -99990;
    if (cycle - lastSubstituteCycle < 5 * 73) {
        return;
    }
    lastSubstituteCycle = cycle;
    // int i = 0;
    // int temp = worstNum = RobotSensor::Instance()->getQualityRobot(i);
    // while (temp == leaderNum || temp == goalieNum || temp == receiverNum || TaskMediator::Instance()->isBack(temp)) {
    //     temp = RobotSensor::Instance()->getQualityRobot(++i);
    //     if (worstNum == goalieNum) {
    //         worstNum = temp;
    //     }
    // }
    // substituteNum = temp;
    
    bool _worse = false;
    for (int temp : RobotSensor::Instance()->problemQueue) {
        if(temp != goalieNum){
            worstNum = temp;
            _worse = true;
        }
        if (temp != leaderNum &&
            temp != goalieNum &&
            temp != receiverNum &&
            !TaskMediator::Instance()->isBack(temp)) {
            substituteNum = temp;
            return;
        }
    }

    std::vector<int> shuffledNormal = RobotSensor::Instance()->normalQueue;
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(shuffledNormal.begin(), shuffledNormal.end(), g);
    for (int temp : shuffledNormal) {
        if(!_worse && temp != goalieNum) worstNum = temp;
        if (temp != leaderNum &&
            temp != goalieNum &&
            temp != receiverNum &&
            !TaskMediator::Instance()->isBack(temp)) {
            substituteNum = temp;
            return;
        }
    }
    
    substituteNum = worstNum = 0;
}
