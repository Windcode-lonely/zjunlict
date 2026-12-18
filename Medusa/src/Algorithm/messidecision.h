#ifndef MESSIDECISION_H
#define MESSIDECISION_H
#include "VisionModule.h"
#include "singleton.h"
#include "WorldModel.h"
#include "runpos.h"
#include "newrunpos.h"
#include "mullerrun.h"
#include "RefereeBoxIf.h"

class CMessiDecision {
  public:
    CMessiDecision();
    void generateAttackDecision(const CVisionModule* pVision);
    bool messiRun() {
        return _messiRun;
    }
    int leaderNum() {
        return _leader;
    }
    int receiverNum() {
        return _receiver;
    }
    //wsadd
    void fixedReceiver(bool fixed_flag) {
        fixedReceiver_flag = fixed_flag;
    }
    string nextState() {
        return _state;
    }
    string leaderState() {
        return _leaderState;
    }
    CGeoPoint passPos() {
        return _passPos;
    }
    CGeoPoint flatPassPos() {
        return _flatPassPos;
    }
    CGeoPoint flatShootPos() {
        return _flatShootPos;
    }
    CGeoPoint chipPassPos() {
        return _chipPassPos;
    }
    CGeoPoint chipShootPos() {
        return _chipShootPos;
    }
    CGeoPoint freeKickPos();
    CGeoPoint receiverPos() {
        return _receiverPos;
    }
    CGeoPoint leaderPos() {
        return _leaderPos;
    }
    CGeoPoint leaderWaitPos() {
        return _leaderWaitPos;
    }
    CGeoPoint otherPos(int i) {
        return _otherPos[i - 1];
    }
    CGeoPoint goaliePassPos();
    bool isFlat() {
        return  _isFlat;
    }
    bool needKick() {
        return _canKick;
    }
    bool needChip() {
        return !_isFlat;
    }
    bool kickNow() {
        return _canKickNow;
    }
    double passVel() {
        return _passVel;
    }
    bool needSubstitute() {
        return _needSubstitute;
    }
    void setKeeper(const int& keeperNum) {
        RefereeBoxInterface::Instance()->setKeeper(keeperNum);
    }
    CGeoPoint freeKickWaitPos();
    bool canDirectKick();
    bool theyCanDirectKick();
    void reset();
    // add chip predict api in messi, gh
    CGeoPoint chipPredictPos();
    bool chipBallState();
    // chip predict api
private:
    int _leader;
    int _receiver;
    int _cycle;
    int _lastRecomputeCycle;
    int _lastChangeReceiverCycle;
    int _lastChangeLeaderCycle;
    int _lastUpdateRunPosCycle;
    int _lastBallInZbackCycle;  //zak add
    int _lastCalculatePassCycle;
    int _timeToGetResult;
    int inValidPassCnt;
    int inValidShootCnt;
    int otherPosChangeCnt;
    double _passVel;
    bool _messiRun;
    bool _isFlat;
    bool _canKick;
    bool _canKickReceiver;
    bool _canShoot;
    bool _canKickNow;
    bool fixedReceiver_flag;
    bool _zbackJudgeFlag;
    bool _needSubstitute;
    string _state;
    string _laststate;
    string _leaderState;
    CGeoPoint _passPos;
    CGeoPoint _receiverPos;
    CGeoPoint _leaderPos;
    CGeoPoint _leaderWaitPos;
    CGeoPoint _otherPos[6];
    CGeoPoint _flatPassPos;
    CGeoPoint _flatShootPos;
    CGeoPoint _chipPassPos;
    CGeoPoint _chipShootPos;
    const CVisionModule* _pVision;
    void judgeState();
    void judgeLeaderState();
    void generateLeaderPos();
    void confirmLeader();
    bool needReceivePos();
    bool needRunPos();
    void generateReceiverAndPos();
    void getPassPos();
    void generateOtherRunPos();
    bool canShootGuard();
    bool _saoActionSwitch = false;
    bool showRefMsg = false;
//move to worldModule
//    int getEnemyAmountInArea(CGeoPoint center, int radius);
//    int getEnemyAmountInArea(int x1, int x2, int y1, int y2);
};
typedef NormalSingleton<CMessiDecision> MessiDecision;
#endif // MESSIDECISION_H
