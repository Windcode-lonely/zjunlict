#ifndef BallModelV2_H
#define BallModelV2_H

#include "geometry.h"
#include "parammanager.h"
#include "VisionModule.h"
#include "singleton.hpp"
class CBallModelV2{
    public:
        bool isRolling;
        bool usKicked; //现在是否己方出球
        bool _initFlag;
        // 出球位置、平动速度、转速
        CGeoPoint initPos;
        CVector initVel;
        CVector criticalVel;
        CGeoPoint criticalPos;
        double initW;
        const double DefaultW = 20*1000; //单位：0.001rad/s
        
        CBallModelV2();
        void run(const CVisionModule* pVision);
        CGeoPoint getFinalPos(const CVisionModule* pVision);
        bool isBallControlled(const CVisionModule* pVision);    //判断球是否被己方或敌方控制
        void initStatus();  //初始化
        bool ballArrivingTime(const CVisionModule* pVision, const CGeoPoint& pos, double &time); //计算球到达某点的时间
        double flatMoveDist(const CVector initVel, const double time);
        double flatMoveVel(const double initVel, const double time);
        double flatPassVel(const CVisionModule *pVision, CGeoPoint passPos, int receiver, double bufferTime, double angleError);
};
typedef Singleton <CBallModelV2> BallModelV2;
#endif