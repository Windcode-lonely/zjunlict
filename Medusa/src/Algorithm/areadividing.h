#ifndef AREADIVIDING_H
#define AREADIVIDING_H
#include"geometry.h"
#include<math.h>
#include "staticparams.h"
#include "Global.h"
#include "ShootRangeList.h"
#include "RefereeBoxIf.h"
#include "parammanager.h"
#include "CUDAModule.h"
#define backSideWayArea 1
#define middleSideWayArea 2
#define frontSideWayArea 3
#define backMidWayArea 4
#define middleMidWayArea 5
#define frontMidWayArea 6
//wanglijie add 2023/11/20
const double length = PARAM::Field::PITCH_LENGTH / 2;                 // 场地长
const double width = PARAM::Field::PITCH_WIDTH / 2;                   // 场地宽
//区域匹配的枚举
enum AreaMatchResult{
    matchFailure = 0,
    oneTotwo = 1,
    oneTofive = 2,
    twoTotwo = 3,
    twoTofive = 4,
    twoTosix = 5,
    twoTothree = 6,
    threeTosix = 7,
    threeTotwo = 8,
    fourTotwo = 9,
    fourTofive = 10,
    fiveTotwo = 11,
    fiveTosix = 12,
    sixTothree = 13,
    sixTotwo = 14,
    sixTofive = 15,
    sixTosix = 16,
};

double calculateAngle(CGeoPoint leaderPos, CGeoPoint p0);//计算leader位置与p0候选点之间的连线与水平方向的夹角
int divideArea(CGeoPoint leaderPos);//区域划分
int areaMatch(CGeoPoint leaderpos, CGeoPoint p);//leader位置与候选点之间位置的匹配
double calculateAreaMatchWeight(int matchNum); //根据区域匹配的结果进行权重划分，以表示我们鼓励哪些区域之间的传球
int calculateAreaEnemyNum(int AreaNum); //计算某个区域内敌方车辆个数

#endif