#ifndef MESSIDECISIONNEW_H
#define MESSIDECISIONNEW_H
#include "VisionModule.h"
#include "geometry.h"
#include "staticparams.h"
#include "singleton.h"
#include "VisionModule.h"
#include "singleton.h"
#include "WorldModel.h"
#include "runpos.h"
#include "newrunpos.h"
#include "mullerrun.h"
#include "RefereeBoxIf.h"
#include <vector>
class CMessiDecisionNew
{
public:
    typedef int MessiState;
    typedef int LeaderState;
    typedef int AttackState;
    typedef enum {
        Init = 0,
        Attack,
        Defend,
        Fix,
        Mess,
        Counter,
        TuchelAttack,  // 由守转攻准备态：先前提接应点，再决定是否正式进入进攻
        KloppDefense,   // 由攻转守准备态：先部分回防/压迫，再决定是否正式进入防守
    }MessiStates;
    typedef enum {
        None = 0,
        Shoot,
        Pass,
        Chip,
        Dribble
    }LeaderStates;
    typedef enum {
        NoAttack = 0,
        suppressiveAttack,//压制性进攻
        counterAttack,//防守反击
    }AttackStates;

    CMessiDecisionNew();
    double getPassVel() {return passVel;}
    void registerVision(const CVisionModule* pVision) {this->pVision = pVision;}
    void updateCycle() {cycle = pVision->getCycle();}
    void generateAttackDecision();
    void showDebug();
    void reset();
    void setKeeper(const int& keeperNum) {RefereeBoxInterface::Instance()->setKeeper(keeperNum);}
    bool getNeedSubstitute(){return needSubstitute;};
    bool getIsFlat(){return isFlat;}
    bool getCanKick(){return canKick;} //wang lijie add 3.29, flag
    bool getCanKickNow(){return canKickNow;} //wang lijie add 3.29, flag
    bool getCanWeakSidePass(){return canWeakSidePass;} //liu hanchuan add 2025.3.7, flag
    bool getCanFlatFree(){return canFlatFree;} //wang lijie add 2025.3.7, flag
    bool canDirectKick();
    bool canSelfPass(){return canDribble;}
    bool freeKickFlatPass();
    bool kickOffDirect(); // wang lijie add
    bool getMeShoot(){return meShoot;}
    bool getdefendzzx(){return defendzzx;}
    int getLeaderNum() {return leaderNum;}
    int getReceiverNum() {return receiverNum;}
    int getSubstituteNum() {return substituteNum;}
    int getWorstNum() {return worstNum;}
    int getLeaderState() {return leaderState;}
    int getMessiState() {return messiState;}
    int getAttackState(){return attackState;}
    CGeoPoint getTarget() {return target;}
    CGeoPoint getOtherPos(int i) {return otherPos[i - 1];}
    CGeoPoint getFreekickDefPos(int i) {return freekickDefPos[i - 1].first;}
    CGeoPoint getDribbleTarget() {return dribbleTarget;}
    CGeoPoint getLeaderPos() {return leaderPos;}
    CGeoPoint getReceiverPos() {return receiverPos;}
    CGeoPoint getLeaderWaitPos() {return leaderWaitPos;}
    CGeoPoint goaliePassPos();
    CGeoPoint freeKickPos();
    CGeoPoint getFinalSelfPassPos(); //wanglijie add used by zattacknew
    CGeoPoint getMessCenter(){return messCenter;}
    CGeoPoint getPickupPos(){return pickupPos;}
    CGeoPoint getSideChipPos(int i){return sideChipPos[i - 1];}
    CGeoPoint getFreeKickFlatPassPos(){return freeKickFlatPosChosen;}
    CGeoPoint getKickOffPos(){return kickOffPos;}
    CGeoPoint getShootTarget(){return shootTarget;}
    CGeoPoint getLautaroWaitPos(){return LautaroWaitPos;}
    CGeoPoint getSideCounterRunPos(){return sideCounterRunPos;}
    CGeoPoint getMiddlePickupPos(){return middlePickupPos;}



    bool getScreenShootValid() {return screenShootValid;}
private:
    void judgeState();
    void judgeTransitionState();
    void processGCCommand();
    void chooseLeader();
    void chooseSubstitution();
    void judgeAttackState(); // wang lijie add 2023.1.5 计算进攻的状态，压制性进攻还是防守反击
    void generateShootInfo();
    void generatePassInfo();
    void generateDribbleInfo();
    void generateTarget();
    void generateReceiverTime();
    void judgeLeaderState();
    void generateReceiverAndTarget();  //wang lijie add 
    void generateOtherRunPos();
    void updateLeaderWaitPos();
    void judgeChaoticSituation(); //wanglijie add
    void judgeBackGetBall();
    void judgeOneHighOneFast();
    void chooseSide();
    void judgeSideCounter(); //wang lijie add, 边路反击
    void judgeShootFace();
    void generateFreekickDefPos();
    bool needRunPosUpdate();   
    bool needRunPos();
    bool LautaroNeedRun();
    double getPosSafeDist(CGeoPoint candidate);
    string getLeaderStateStr(LeaderState leaderState);
    string getMessiStateStr();
    CGeoPoint judgeSideChipPos();
    CGeoPoint judgePickUpPos();
    CGeoPoint judgeMessPickUpPos();
    CVector lastBallVel;
    const CVisionModule* pVision;
    int leaderNum;
    int receiverNum;
    int substituteNum;
    int worstNum;
    int goalieNum;
    int cycle;
    int lastRecomputeCycle;
    int lastCalculatePassCycle;
    int lastCalculateDribbleCycle;
    int lastChangeReceiverCycle;
    int lastChangeLeaderCycle;
    int lastUpdateRunPosCycle;
    int lastBallInZbackCycle;
    int lastMessTime; //wang lijie add 2023.1.5
    int lastShootCycle;
    int lastPassCycle;
    int lastDribbleCycle;
    int lastLautaroRunCycle;
    int lastDirectCycle;
    int lastWeakSideCycle;
    int lastCounterCycle;
    int lastShootTheirFaceCycle;
    int messTime; //wang lijie add 2023.1.5
    int messCycle;
    int inValidPassCnt;
    int inValidShootCnt;
    int lastReceiverNum;
    int leftFlag; //wang lijie 
    int Lukaku;            // wang lijie add 2024.6.1
    int Lautaro;           // wang lijie add 2024.6.1
    int sideWay;          // wang lijie add, for side counter, 1 or -1 represent left or right
    int getBallMode;
    int enemyFace;
    int sideCounterReceiver;
    int sideMessLine;
    int messWaitTime;
    bool shootingTheirFace;
    bool DEBUG_SWITCH;
    bool USE_CHIP_SOLVER;
    bool CHIP_SOLVER_DEBUG;
    bool needSubstitute;
    bool canShoot; //wang lijie add 2023.1.5
    bool canPass;
    bool canDirectPass;
    bool canWeakSidePass;
    bool canDribble;
    bool canKick;
    bool canKickNow;
    bool canFlatFree;
    bool keepLeaderState;
    bool isFlat; 
    bool meShoot;
    bool zbackJudgeFlag;
    bool normalCanKick;
    bool backGetBall;
    bool changeLeader;
    bool isTouching;
    bool forceChip;
    bool defendzzx;
    double passVel;
    double dribbleDistance;
    double shootVelLimit;  //射门球速上限
    double FIX_RATIO;
    double buffer; //wanglijiea add 3.23 for finalselfpasspos
    double shootVel;
    double normalPassVel;
    double directPassVel;
    double weakSidePassVel;
    MessiState messiState;
    MessiState lastMessiState;
    LeaderState leaderState;
    LeaderState lastLeaderState;
    LeaderState lastChangedLeaderState;
    AttackState attackState;//wanglijie add 判断进攻状态，压制性进攻or防守反击
    CGeoPoint shootTarget;
    CGeoPoint passTarget;
    CGeoPoint directPassTarget;
    CGeoPoint weakSideTarget;
    CGeoPoint target;
    CGeoPoint otherPos[11];
    std::vector<std::pair<CGeoPoint, double>> freekickDefPos;
    CGeoPoint sideChipPos[5];  //wang lijie add
    CGeoPoint leaderPos;
    CGeoPoint leaderWaitPos;
    CGeoPoint receiverPos;
    CGeoPoint flatPassPos;   //wang lijie add normally pass
    CGeoPoint chipPassPos;
    CGeoPoint flatShootPos;  //wang lijie add shoot
    CGeoPoint chipShootPos;
    CGeoPoint dribbleTarget; //wang lijie add drilble pos
    CGeoPoint messCenter; //wang lijie add 2024.4.15
    CGeoPoint pickupPos;
    CGeoPoint freeKickFlatPosChosen;
    CGeoPoint kickOffPos;
    CGeoPoint LukakuStancePos;
    CGeoPoint LautaroWaitPos;
    CGeoPoint sideCounterRunPos;
    CGeoPoint middlePickupPos;
    CGeoRound bigBallRound;
    CGeoRound smallBallRound;
    CGeoRound LautaroRound;
    vector<CGeoPoint> finalSelfPassPosCandidates; 

    bool selfpassTestMode;

    bool screenShootValid; // mly, 6.2
    int screenBlockEnemy;
    CGeoPoint screenReceiverTarget;
    bool screenBlockLocked;
    int screenBlockLockCycle;
    int screenBlockReceiver;
    int screenBlockLockedEnemy;
    CGeoPoint screenBlockLockedTarget;

};

typedef NormalSingleton<CMessiDecisionNew> MessiDecisionNew;
#endif // CMESSIDECISIONNEW_H
