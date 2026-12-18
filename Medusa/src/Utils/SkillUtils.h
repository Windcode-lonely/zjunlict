/**************************************
* Skill 通用函数模块
* Author: Wang
* Created Date: 2018/5/2
**************************************/
#ifndef _SKILL_UTILS_
#define _SKILL_UTILS_
#include <optional>
#include "VisionModule.h"
#include <CMmotion.h>
#include <iostream>
#include "utils.h"
#include "singleton.hpp"
namespace ZBallState {
enum {
    Our = 0,
    Their = 1,
    Both = 2,
    OurHolding = 3,
    TheirHolding = 4,
    BothHolding = 5
};
const std::string toStr[6] = {"Our", "Their", "Both", "OurHolding", "TheirHolding", "BothHolding"};
}
typedef int BallStateVar;
namespace {
    typedef enum {
        WAIT_TOUCH,
        STATIC,
        INTER_TOUCH,
        INTER,
        CHASE,
        RUSH,
        CHIP,
        ROBBERY,
        DANGER,
        RETREAT
    } GetBallModes;
    typedef enum {
        NONESIDE = 0,
        LEFTSIDE = 1,
        RIGHTSIDE = 2,
    } WeakSideArea;
}
class SkillUtils {
  public:
    SkillUtils();
    ~SkillUtils();

    bool isSimulation;

    //摩擦
    double FRICTION;

    //判断球是否能走那么远距离
    bool IsBallReachable(double ballVel, double length, double friction); 

    //获得我方车的截球时间
    double getOurInterTime(int);

    //获得敌方车的截球时间
    double getTheirInterTime(int);

    //获得我方车的截球点
    CGeoPoint getOurInterPoint(int);

    //获得敌方车的截球点
    CGeoPoint getTheirInterPoint(int);

    //
    double getOurChaseTime(int num) { return ourChaseTime[num]; }

    //
    double getTheirChaseTime(int num) { return theirChaseTime[num]; }

    //
    CGeoPoint getOurChasePoint(int num) { return ourChasePoint[num]; }

    //
    CGeoPoint getTheirChasePoint(int num) { return theirChasePoint[num]; }

    // whether ball is in fly time(chipsolver must calculate the result first!)
    bool isInFlyTime();

    // whether can use chipsolver's result
    bool canGetChipResult();

    //compute chip inter time and inter point
    bool predictedChipInterTime(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime, CGeoPoint secondPoint, CVector3 chipKickVel,double firstChipTime,double RestChiptime, double responseTime);

    // reset compute chip inter time and inter point into invalid value
    void resetChipInterMessage();

    // get chip inter time
    double getChipInterTime(int);

    // get chip inter point
    CGeoPoint getChipInterPoint(int);

    //假设自己以ballVel速度射出球到target点，计算是否有对方车能截到球
    bool isSafeShoot(const CVisionModule* pVision, double ballVel, CGeoPoint target);

    //从射门点以ballVel速度射出球到target点，计算是否有对方车能截到球
    bool validShootPos(const CVisionModule* pVision, CGeoPoint shootPos, double ballVel, CGeoPoint target, double &interTime, const double responseTime=0, double ignoreCloseEnemyDist=-9999, bool ignoreTheirGoalie=false, bool ignoreTheirGuard=false, bool DEBUG_MODE=false);

    //从射门点以ballVel速度射出球到target点，计算是否有对方车能截到球
    bool validChipPos(const CVisionModule* pVision, CGeoPoint shootPos, double ballVel, CGeoPoint target, const double responseTime=0, /*double ignoreCloseEnemyDist=-9999, */bool ignoreTheirGuard=false, bool DEBUG_MODE=false);

    //获得敌方车预测截球时间
    double getPredictTime(int);

    //获得敌方车预测截球点
    CGeoPoint getPredictPoint(int);

    //计算截球信息和预测信息
    void run(const CVisionModule* pVision);

    //计算某辆车的截球时间和截球点,返回true代表能截球，返回false代表无法截球,responseTime为车截球缓冲时间，默认为0
    bool predictedInterTime(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime, double responseTime = 0);

    //计算敌方某辆车的截球时间和截球点
    bool predictedTheirInterTime(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime, double responseTime = 0);

    //
    double getOurBestInterTime();

    //
    double getTheirBestInterTime();

    //
    int getOurBestPlayer();

    //
    int getTheirBestPlayer();

    //
    int getTheirGoalie();
    
    //return their player most likely holding ball
    int getTheirHoldingPlayer();

    std::string getBallStatus() {
        return ZBallState::toStr[ballState];
    }

    std::string getFilteredBallStatus() {
        return ZBallState::toStr[filteredBallState];
    }

    int getTheirInterSequence(int pri){
        return theirInterSequence[pri].first;
    }

    CGeoPoint getTheirPredictPos(int robotNum) { return theirPredictPos[robotNum]; }

    //计算immortalRush时间
    double getImmortalRushTime(const CVisionModule* pVision, int robotNum, CGeoPoint targetPos, double targetDir = 0);

    //计算marking 阻挡跑位点
    CGeoPoint getMarkingPoint(CGeoPoint markingPos, CVector markingVel, double aMax, double dMax, double aRotateMax, double vMax, CGeoPoint protectPos);

    //计算多车包夹时转身角度
    std::optional<double> holdBallDir(const CVisionModule* pVision, int robotNum, double targetAngle);

    bool predictedInterTimeV2(const CVector ballVel, const CGeoPoint ballPos, const PlayerVisionT me, CGeoPoint& interceptPoint, double& interTime, double responseTime=0);

    //返回zmarking的点
    CGeoPoint getZMarkingPos(const CVisionModule* pVision, const int robotNum, const int enemyNum, const int pri, const int flag=0);

    //粗糙判断运动是否经过障碍物（我方车，敌方车，禁区）估算添加的时间
    double ObsTimeOffset(const CVisionModule* pVision, int playerNum, CGeoPoint start, CGeoPoint end, double r, bool checkTeammate);

    // predict their pos
    bool predictTheirPos(const CVisionModule* pVision, int robotNum, CGeoPoint& predictPos, double predictTime);

    //
    void generateChaseInformation(const CVisionModule* pVision);

    //
    bool predictedChaseTime(const CVisionModule* pVision, int robotNum, CGeoPoint& chasePoint, double& chaseTime, double responseTime);

    //
    bool predictedTheirChaseTime(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime);

    //
    double detourCost(const CVisionModule* pVision, int robotNum, bool reverse=false);

    int judgeOurGetBallMode(const CVisionModule* pVision, const int vecNum, const CGeoPoint targetPoint, const int lastGetBallState, bool chip, bool needkick, bool wait_touch=false, bool rushMode=true, bool safeMode=true);

    int calculateWeakSideArea(const CVisionModule* pVision);

    int getWeakSide() { return weakSide; }

    bool isInWeakSideArea(CGeoPoint pos);
    
    int judgeSide(CGeoPoint pos);
    
    //预测球反弹点和反弹速度
    bool predictBounceBall(const CVisionModule* pVision, const CGeoPoint targetPoint, CGeoPoint& bouncePoint, CVector& bounceVel);

    double predictBallArriveTime(double ballVel, CGeoPoint ballPos, CGeoPoint testpoint, double maxBallVel, const double rollFriction);
    double predictMeArriveTime(const PlayerVisionT& me, CGeoPoint targetPoint);

    bool solveBackCenterArcByBackwardRays(const CGeoPoint& startPos, double startDir, const CGeoPoint& endPos, double endDir, CGeoPoint& center, double& radius, double minRadius = 150.0, double maxRadius = 2500.0, double radiusErr = 30.0);
  
  private:
    void calculateBallBelongs(const CVisionModule* pVision);

    //每帧获取inter有关的信息
    void generateInterInformation(const CVisionModule* pVision);

    //生成预测截球的有关信息
    void generatePredictInformation(const CVisionModule* pVision);

    void generatePredictPos(const CVisionModule* pVision);

    // check their goalie
    void updateTheirGoalie(const CVisionModule* pVision);
    //帧数
    int _lastCycle = 0;

    //所有我方车的截球点
    CGeoPoint ourInterPoint[PARAM::Field::MAX_PLAYER];

    //所有我方截球时间
    double ourInterTime[PARAM::Field::MAX_PLAYER];

    //所有敌方车的截球点
    CGeoPoint theirInterPoint[PARAM::Field::MAX_PLAYER];

    //所有敌方截球时间
    double theirInterTime[PARAM::Field::MAX_PLAYER];

    //
    CGeoPoint ourChasePoint[PARAM::Field::MAX_PLAYER];

    //
    double ourChaseTime[PARAM::Field::MAX_PLAYER];

    //
    CGeoPoint theirChasePoint[PARAM::Field::MAX_PLAYER];

    //
    double theirChaseTime[PARAM::Field::MAX_PLAYER];

    std::pair<int, double> theirInterSequence[PARAM::Field::MAX_PLAYER];

    //预测静止球以最大速度射出、敌方车最大速度加速的截球时间
    double predictTheirInterTime[PARAM::Field::MAX_PLAYER];

    //预测静止球以最大速度射出、敌方车最大速度加速的截球点
    CGeoPoint predictTheirInterPoint[PARAM::Field::MAX_PLAYER];

    // chip inter point
    CGeoPoint chipInterPoint[PARAM::Field::MAX_PLAYER];

    // chip inter time
    double chipInterTime[PARAM::Field::MAX_PLAYER];

    // preditcted position
    CGeoPoint theirPredictPos[PARAM::Field::MAX_PLAYER];

    // record enemies' acceleration, for the calculation of jerk
    CVector theirLastAcc[PARAM::Field::MAX_PLAYER];

    // whether ball is in chip fly, include first chip fly and second chip fly
    bool _isInFlyTime;

    // judge whether in first chip fly, if true, can get chipsolver's predict resultsss
    bool firstChipState;
    // judge whether in second chip fly
    bool secondChipState;

    void judgeChipResult(const CVisionModule* pVision);

    void iteratePredictTime(const CVisionModule* pVision, CGeoPoint pos, CVector vel, double offset);

    int ourBestInterRobot, theirBestInterRobot, theirGoalie, holdBallEnemy, ourBestRobot, theirBestRobot, ourBestRobot_holding;
    double ourBestTime, theirBestTime;
    int ourBestMode, theirBestMode;
    int weakSide;

    int ourLastBestRobot;

    BallStateVar ballState, lastBallState, filteredBallState;

    bool useInterceptTest;

    bool INTER_DEBUG;
    int INTER_DEBUG_ROBOT_NUM;
    bool USE_NEW_INTERPREDICT;
    double MIN_ARRIVE_TIME_THRESHOLD;
    double MAX_ARRIVE_TIME_THRESHOLD;
    bool meArrive_validDebug;
};
typedef Singleton<SkillUtils> ZSkillUtils;
#endif
