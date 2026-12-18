
#ifndef NEWRUNPOS_2_H
#define NEWRUNPOS_2_H
#include "singleton.h"
#include "geometry.h"
#include "VisionModule.h"
#include <vector>
#include <algorithm>

/*************************************************/
/*            calculate run pos module           */
/*************************************************/

namespace NEW_RUNPOS_PARAM_2 {
// 各项峰值
const float maxDistToGoal = sqrt(pow(PARAM::Field::PITCH_LENGTH, 2) + pow(PARAM::Field::PITCH_WIDTH, 2));
const float maxShootAngle = PARAM::Math::PI / 2;
const float maxDistToBall = 4500;
const float maxAngle2Goal = PARAM::Math::PI / 4;
const float maxDist2Enemy = 1800;
const float maxGuardTime  = 1.5;
const float maxSectorDir  = PARAM::Math::PI / 180 * 17;
const float maxSectorDist = 15000;
const float maxDist2Us = 1500;
// 评估函数各项的权重
const float weight1 = 40;// 1.距离对方球门的距离
const float weight2 = 10;// 2.射门有效角度
const float weight3 = 10;// 3.跟球的距离
const float weight4 =  5;// 4.angle to goal
const float weight5 = 10;// 5.dist to enemy
const float weight6 = 20;// 6.their guard time
const float weight7 = 15;// 7.sector behind enemy
const float weight8 = 15;// 8.dist to our player
const float weight9 = 15;// 9.pass line dist
const float weight10 = 20;// 10.shoot dir
}

struct NewrunPosProperties_2 {
    CGeoPoint pos;
    int areaNum;
    int areaIndex;
    int numofpoints;
    float score = 0;
    bool isValid = true;
};

class NewRunPos_2
{
public:
    NewRunPos_2();
    CGeoPoint runPos(int index) { return _runPos[index].pos; }
//    CGeoPoint freeKickWaitPos();
    void generateRunPos(const CVisionModule* pVision, const CGeoPoint& avoidPos, const CGeoPoint& avoidPos2);
    void generateRunPos_Fan(const CVisionModule* pVision, const CGeoPoint& avoidPos, const CGeoPoint& avoidPos2);
    void generateNewZone(const CVisionModule* pVision, const CGeoPoint& avoidPos, const CGeoPoint& avoidPos2);
    std::vector<float> evaluateFunc(const CVisionModule* pVision, const CGeoPoint& candidate);
private:
    NewrunPosProperties_2 _runPos[8];
    const CVisionModule* _pVision;
    CGeoPoint _avoidPos;
    CGeoPoint _avoidPos2;
    CGeoPoint _ballPos;
    bool _pos2Switch = true;
    void generateBroad();
    void selectAreaBestPoint(int areaNum);
    void selectAreaBestPoint_Fan(std::vector<CGeoPoint>& sample_list,int areaNum);
    void judgeRunPosValid();
    void judgeRunPosValid_Fan();
    void judgeRunPosValid_Fan_New();
    void saoAction(const CVisionModule* pvision);
    bool _saoSwitch = false;
    bool attack_Fieldsense(const CVisionModule* pVision);
    std::vector<CGeoPoint> sampling(int x, int y, int threshold_x, int threshold_y);
    std::vector<CGeoPoint> sample_Fan(double r_gap, double t_gap, std::vector<CGeoPoint>& sample_list);
    bool isInRangeOfPos(CGeoPoint& _pos1, CGeoPoint& _pos2, float threshold);
    bool isInStripZone(CGeoPoint& testPos, CGeoPoint& _pos1, CGeoPoint& _pos2, float threshold);
};
typedef NormalSingleton<NewRunPos_2> NewRunPosModule_2;
#endif // RUNPOS_H
