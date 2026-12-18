#ifndef BallModel_H
#define BallModel_H

#include "geometry.h"
#include "parammanager.h"
#include "VisionModule.h"
#include "singleton.hpp"
class CBallModel
{

public:
    CBallModel();
    double flatSlideDist(double startVel);
    double flatRollDist(double startVel);
    double flatSlideTime(double startVel);
    double flatRollTime(double startVel);
    double flatStopTime(double startVel);
    // 计算球的速度
    double flatMoveVel(const double initVel, const double time);
    // 计算球移动的距离
    double flatMoveDist(const CVector initVel, const double time);
    CGeoPoint flatPos(CGeoPoint currentPos, CVector startVel, double t);
    double chipToTargetTime(double chipPower, double distToTarget); //chipPower == first jump dist
    double chipSecondJumpDist(double chipPower);
    double chipJumpTime(double chipPower);
    // 计算平射传球力度
    double flatPassVel(const CVisionModule* pVision, CGeoPoint passPos, int receiver, double bufferTime=0, double angleError=0);
    double flatPassVel(CGeoPoint ballPos, CGeoPoint passPos, CGeoPoint receiverPos, CVector receiverVel, double bufferTime = 0.4, double angleError = 2); // for lua
    // 计算挑射传球力度
    double chipPassVel(const CVisionModule* pVision, CGeoPoint passPos);
    double chipPassVel(CGeoPoint ballPos, CGeoPoint passPos); // for lua
    // seperate flat model to only roll
    double rollVel(const double initVel, const double time);
    double rollDist(const double initVel, const double time);
};
typedef Singleton <CBallModel> BallModel;

#endif // BallModel_H
