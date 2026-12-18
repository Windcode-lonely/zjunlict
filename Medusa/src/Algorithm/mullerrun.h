#ifndef MULLERRUN_H
#define MULLERRUN_H
#include "singleton.h"
#include "geometry.h"
#include "VisionModule.h"
#include <vector>
#include <algorithm>

namespace Muller_Run_PARAM {
// 各项峰值
const float maxDistToGoal = sqrt(pow(PARAM::Field::PITCH_LENGTH, 2) + pow(PARAM::Field::PITCH_WIDTH, 2));
const float maxShootAngle = PARAM::Math::PI / 2;
const float maxDistToBall = 4500;
const float maxAngle2Goal = PARAM::Math::PI / 4;
const float maxDist2Enemy = 1500;
const float maxDist2Teammate = 1500;
const float maxGuardTime  = 2.0;
const float maxSectorDir  = PARAM::Math::PI / 180 * 17;
const float maxSectorDist = 15000;
// 评估函数各项的权重
const float weight1 = 10;// 1.距离对方球门的距离
const float weight2 =  5;// 2.射门有效角度
const float weight3 = 10;// 3.跟球的距离
const float weight4 =  5;// 4.angle to goal
const float weight5 =  10;// 5.dist to enemy
const float weight6 = 10;// 6.their guard time
const float weight7 = 15;// 7.sector behind enemy
const float weight8 = 15;
// 场地参数简称
const float pitchl = PARAM::Field::PITCH_LENGTH;//场地长
const float pitchw = PARAM::Field::PITCH_WIDTH;//场地宽
}

struct mullerRunProperties{
    CGeoPoint pos;
    CGeoPoint backupPos;
    int areaNum;
    float score = 0;
    bool isValid = true;
    int posCatagory = 1;
};


class MullerRun
{
public:
    MullerRun();
    void generateRunPos(const CVisionModule* pVision, const CGeoPoint& avoidPos, const CGeoPoint& avoidPos2);
    std::vector<float> evaluateFunc(const CVisionModule* pVision, const CGeoPoint& candidate);
    CGeoPoint runPos(int index) {return _runPos[index].pos;}

private:
    mullerRunProperties _runPos[6];
    const CVisionModule* _pVision;

    CGeoPoint _ballPos;
    CGeoPoint _receiverPos;
    CGeoPoint _leaderPos;

//    bool supportMode;
//    bool backPassMode;

    void adjustAreas();
    void selectBestPoint(int areaNum);
    bool isInRangeOfPos(CGeoPoint& _pos1, CGeoPoint& _pos2, float threshold);
    bool isInStripZone(CGeoPoint& testPos, CGeoPoint& _pos1, CGeoPoint& _pos2, float threshold);
    void selectBestArea();
    bool judgeAreaValid(int areaNum);
};

typedef NormalSingleton<MullerRun> MullerRunModule;
#endif // MULLERRUN_H
