#ifndef _SHOOT_MODULE_
#define _SHOOT_MODULE_

#include <VisionModule.h>

// #define NEW_COMPENSATE	false

class CShootModule{
public:
    CShootModule();


    void generateShootInfo(const CVisionModule *pVision);
    bool theyCanShoot(const CVisionModule *pVision, const CGeoPoint &shootPos, const double &buffer=0.0);
    bool canShootFrom(const CVisionModule *pVision, const CGeoPoint &shootPos, double &interTime);
    //返回最佳射门点，无论是否能射门
    CGeoPoint getCurrentShootPos(const CVisionModule *pVision, const CGeoPoint &pos, const int playerNum = -1);
    //判断以当前球员状态直接射门是否可行, 传入power为期望球速，传出power为应该踢出的球速
    bool canShootNow(const CVisionModule *pVision, const int &playerNum, double &power, CGeoPoint &target);

    //从球的位置能否射门
    bool canShoot(){
        return keepedCanShoot;
    }
    //从leader的位置能否射门
    bool leaderCanShoot(){
        return _leaderCanShoot;
    }
    //返回从球的位置的最佳射门点
    CGeoPoint getBestTarget(){
        return keepedBestTarget;
    }
    //返回从leader的位置的最佳射门点
    CGeoPoint leaderBestTarget(){
        return _leaderBestTarget;
    }

private:
    void reset();
    double calculateTime(const CVisionModule *pVision, const bool isLeader, const CGeoPoint &shootPos = CGeoPoint(-9999,-9999));
    bool isBlocked(const CVisionModule *pVision, const CGeoPoint &shootPos, const CGeoPoint &target, double &buffer);

//----------避免一帧以内重复计算----
    // int lastCycle;
    // bool isCalculated;
    bool keepedCanShoot;
    bool _leaderCanShoot;
    double keepedTimeDiff;
    double _leaderTimeDiff;
    CGeoPoint keepedBestTarget;
    CGeoPoint _leaderBestTarget;

//     bool  _kick_valid;			// 判断能否踢球，即路线是否被完全封堵
//     CGeoPoint _kick_target;		// 需要踢到的点
//     double _raw_kick_dir;		// 希望球传出的角度，或者射门的最佳角度
// //----------补偿相关参数----------
//     bool  _is_compensated;		// 小车方向是否需要补偿
//     double _compensate_factor;  // 根据速度调整的补偿因子,预留讨论
//     double _compensate_value;	// 补偿角度

//     double rawdir;//原始待补偿的球速线和车到目标点的夹角
//     double shoot_speed;//原始速度
//     double shoot_dir;//原始角度
// //----------对外接口----------
//     double _real_kick_dir;		// 经过角度补偿，小车实际需要摆出的角度
//     double _needBallVel;        //经过角度补偿，小车实际需要射出的速度
//----------算法所需参数----------
    double tolerance;
    double minAngle;
    double stepSize;    //度数步长 弧度制
    double responseTime;
    double agressiveresponseTime;
    double suddenShootTime;
};

typedef NormalSingleton< CShootModule > ShootModule;

#endif // _SHOOT_MODULE_
