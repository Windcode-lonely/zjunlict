#ifndef ZJUMOTION_H
#define ZJUMOTION_H
#include <WorldDefine.h>
#include "singleton.h"
#include "VisionModule.h"
#include "BezierTracking.h"
class CZJUmotion{
    // Vt = 0 V0 < 0 max dec to stop -> V0 >= 0 -> trapezoid;   Vx Vy independent
    // Vt > 0 V0 < 0  max dec to stop -> V0 >= 0 -> trapezoid;   Time synchronization
    // Vt < 0 -> local planner

    //target system

public:
    CZJUmotion();
    //fastest to reach targetpos
    bool compute_1d(double distance, double V0, double acc, double dec, double maxSpeed, double& nextspeed, double& expectedTime,  double delta_T, bool is_X);
    double compute_rot(double dir_now, double dir_target, double rotvel_now, double rotvel_target, double acc, double dec, double maxspeed, double& expectedTime);
    double compute_rot(double dir_now, double dir_target, double rotvel_now, double acc, double dec, double maxspeed, bool isClock);
    double GetExpectedTime(int Vecnum);
    PlayerPoseT* nextPose[PARAM::ROBOTNUM];
    CVector SlidePayBack(int VecNum, CVector, CGeoPoint, double);
    CVector Getlocalvelocity(int VecNum);
    void Generatelocalvelocity(CVector, int VecNum, double);
    double DistancetoTrajectory(int VecNum, CGeoPoint nowPos, bool NonZero, CVector velocityNow);
    double DistancetoTrajectory(int VecNum, CGeoPoint nowPos, CVector velocityNow);
    void BeziertoPoint(const PlayerPoseT start, const PlayerPoseT target, const PlayerCapabilityT capability, bool needComputeDir, int Vecnum, CGeoPoint, CGeoPoint);
    bool CheckBezierPath();

private:
    CGeoPoint* startPoint[PARAM::ROBOTNUM];
    CVector localVelocity[PARAM::ROBOTNUM];
    double startDir[PARAM::ROBOTNUM];
    CGeoPoint* destination[PARAM::ROBOTNUM];
    double expectedTime[PARAM::ROBOTNUM];
    double startTime[PARAM::ROBOTNUM];
    double usedTime[PARAM::ROBOTNUM];
    BezierTracking* BezierCurve[PARAM::ROBOTNUM];
};
typedef NormalSingleton<CZJUmotion> CZJUMotion;
#endif // ZJUMOTION_H
