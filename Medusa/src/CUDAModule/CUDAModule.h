/**************************************
* CUDA C acceleration module
* Author: Wang Yun Kai
* Created Date: 2019/3/17
**************************************/
#ifndef __CUDA_MODULE_H__
#define __CUDA_MODULE_H__

#include "singleton.hpp"
#include "VisionModule.h"
#include <MultiThread.h>
#include "geometry.h"
#include <QMutex>

typedef struct {
    float x, y;
} Vector;

typedef struct {
    float x, y;
} Point;

typedef struct {
    Point Pos;
    Vector Vel;
    bool isValid;
    float dir;
} Player;

typedef struct {
    Point interPos;
    float interTime;
    float Vel;
    float dir;
    int playerIndex;
    float deltaTime;
    float Q;
} rType;

typedef struct {
    Point interPos;
    bool isValid;
    float interTime;
    float Vel;
    float dir;
    int playerIndex;
    float deltaTime;
    float Q;
} nType;

class CUDAModule {
  public:
    CUDAModule();
    ~CUDAModule();
    void initialize(const CVisionModule *);
    ZSS_THREAD_FUNCTION void run();
    ZSS_THREAD_FUNCTION void calculateFreeKickPos();
    ZSS_THREAD_FUNCTION void drawScore();
    ZSS_THREAD_FUNCTION void calculateLautaroWaitPos();
//    CGeoPoint getBestPosition(int i);
    CGeoPoint getBestFreeKickPos(){ return bestFreeKickPos; }
    CGeoPoint getFreeKickFlatPos(){ return freeKickFlatPos; }
    CGeoPoint getBestFlatPass(){ return bestFlatPassPos; }
    CGeoPoint getBestChipPass(){ return bestChipPassPos; }
    CGeoPoint getBestFlatShoot(){ return  bestFlatShootPos; }
    CGeoPoint getBestChipShoot(){ return bestChipShootPos;}
    CGeoPoint getBestSelfPass(){ return bestSelfPassPos;}
    CGeoPoint getSelfPassFinalPos(){ return selfPassFinalPos;}
    CGeoPoint getBestDirectPoint(){ return bestDirectPoint;}
    CGeoPoint getBestLautaroWaitPos(){ return bestLautaroWaitPos;}
    CGeoPoint getBestWeakSidePos(){ return bestWeakSidePos;}
    float getBestSelfPassQ(){ return bestSelfPassQ; }
    float getBestFlatPassQ(){ return bestFlatPassQ; }
    float getBestChipPassQ(){ return bestChipPassQ; }
    float getBestFlatShootQ(){ return bestFlatShootQ; }
    float getBestChipShootQ(){ return bestChipShootQ; }
    float getBestDirectQ(){ return bestDirectQ; }
    float getBestWeakSideQ(){ return bestWeakSideQ; }
//    CGeoPoint getBestRunPos(int areaNum);
    int getBestFlatPassNum(){ return bestFlatPassNum; }
    int getBestChipPassNum(){ return  bestChipPassNum; }
    int getBestFlatShootNum(){ return bestFlatShootNum; }
    int getBestChipShootNum(){ return bestChipShootNum; }
    int getBestFreePassNum(){ return bestFreePassNum; }
    int getBestDirectNum(){ return bestDirectNum; }
    int getBestWeakSideNum(){ return bestWeakSideNum; }
    float getBestFlatPassVel() { return bestFlatPassVel; }
    float getBestFlatShootVel(){ return bestFlatShootVel;}
    float getBestDirectVel(){ return bestDirectVel;}  //* 0.78
    float getBestWeakSideVel(){ return bestWeakSideVel;}
    std::vector<float> getPassParameters(){return passParameters;}
    float getBestChipPassVel() {
        float time = 2 * bestChipPassVel * sin(54.29 / 180 * PARAM::Math::PI)/1000/9.8;
        float length = 1.0 / 2 * 9.8 * time *time / tan(54.29 / 180 * PARAM::Math::PI);
        return length*1000;}
    float getBestChipShootVel(){
        float time = 2 * bestChipShootVel * sin(54.29 / 180 * PARAM::Math::PI)/1000/9.8;
        float length = 1.0 / 2 * 9.8 * time *time / tan(54.29 / 180 * PARAM::Math::PI);
        return length*1000;}
    float calRotateTime(CGeoPoint candi);
    void calculateBestPass();
    void calculateDirectPass();
    void calculateSelfPass();
    void calculateWeakSidePass();
//    void calculateBestPosition();
    void setLeader(int _leader) { leader = _leader; }
    void setLeaderPos(CGeoPoint leaderPos){ this->leaderPos = leaderPos; }
    void setReceiver(int _receiver) { receiver = _receiver; }
    void setNeymar(int _neymar) { neymar = _neymar; }
    void setNeymarPos(CGeoPoint neymarPos) { selfPassFinalPos = neymarPos;}
    void reset();
    bool IsTurnTooMuch(CGeoPoint candi);
    bool posAcrossPenalty(CGeoPoint candi);
    bool posTowardOutField(CGeoPoint candi);
    bool posCollideTeammate(CGeoPoint candi);
    bool routeSafeCheck(CGeoPoint candi);

private:
    CGeoPoint bestFlatPassPos;
    CGeoPoint bestChipPassPos;
    CGeoPoint bestFlatShootPos;
    CGeoPoint bestChipShootPos;
    CGeoPoint bestFreeKickPos;
    CGeoPoint bestSelfPassPos;
    CGeoPoint selfPassFinalPos;
    CGeoPoint bestDirectPoint;
    CGeoPoint bestWeakSidePos;
    CGeoPoint freeKickFlatPos; // wang lijie add 2024/5/8
    CGeoPoint bestLautaroWaitPos; //wang lijie add 2024/6/1
    float bestSelfPassQ;
    float bestFlatPassQ;
    float bestChipPassQ;
    float bestFlatShootQ;
    float bestChipShootQ;
    float bestDirectQ;
    float bestWeakSideQ;
    CGeoPoint bestScorePosition[16];
    int bestFlatPassNum;
    int bestChipPassNum;
    int bestFlatShootNum;
    int bestChipShootNum;
    int bestFreePassNum;
    int bestDirectNum;
    int bestWeakSideNum;
    float bestFlatPassVel;
    float bestChipPassVel;
    float bestFlatShootVel;
    float bestChipShootVel;
    float bestDirectVel;
    float bestWeakSideVel;
    int leader;
    CGeoPoint leaderPos;
    int receiver;
    int neymar;
    Player *players;
    Player *enemy;
    Point *ball;
    float* rollingFraction;
    float* slidingFraction;
    const CVisionModule* pVision;
    std::vector<float> passParameters;
    std::vector<nType> passPoints;
    std::vector<nType> chipPoints;
    std::vector<nType> selfPassPoints;
    std::vector<float> flatPassInfo;
    std::vector<float> chipPassInfo;
    std::vector<float> flatShootInfo;
    std::vector<float> chipShootInfo;
//    bool canRunDirect(const CGeoPoint start, const CGeoPoint end, float avoidDist);
//    float rotateTime(float initDir, float finalDir);

    QMutex mutex;
};
typedef Singleton<CUDAModule> ZCUDAModule;
#endif //__CUDA_MODULE_H__
