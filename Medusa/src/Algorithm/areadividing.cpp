#include"areadividing.h"
#include<math.h>
#include "staticparams.h"
#include "Global.h"
#include "ShootRangeList.h"
#include "RefereeBoxIf.h"
#include "parammanager.h"
#include "CUDAModule.h"

//wanglijie add 2023/11/20
double calculateAngle(CGeoPoint leaderPos, CGeoPoint p0){
    double dy = fabs(leaderPos.y() - p0.y());
    double dx = fabs(leaderPos.x() - p0.x());
    double angle = 0;
    if(dx == 0){
        angle = 0;
    }
    if(dy == 0){
        angle = PARAM::Math::PI / 2;
    }
    if(dx != 0 && dy != 0){
        angle = atan2(dy, dx);
    }
    return angle;
}
//划分场上的区域
int divideArea(CGeoPoint leaderPos){
    double x = leaderPos.x();
    double y = leaderPos.y();
    if(fabs(y) >= width * 4 / 9 && x <= -length * 2 / 3){
        return backSideWayArea;
    }
    if(fabs(y) >= width * 4 / 9 && x > -length * 2 / 3 && x <= length * 5 / 12){
        return middleSideWayArea;
    }
    if(fabs(y) >= width * 4 / 9 && x > length * 5 / 12){
        return frontSideWayArea;
    }
    if(fabs(y) < width * 4 / 9 && x <= -length * 2 / 3){
        return backMidWayArea;
    }
    if(fabs(y) < width * 4 / 9 && x > -length * 2 / 3 && x <= -length / 6){
        return middleMidWayArea;
    }
    if(fabs(y) < width * 4 / 9 && x > -length / 6){
        return frontMidWayArea;
    }  
}
//根据leader和候选点p0的位置进行传接球的区域匹配
int areaMatch(CGeoPoint leaderpos, CGeoPoint p){
    int leaderMode = divideArea(leaderpos);
    int p0Mode = divideArea(p);
    switch (leaderMode)
    {
    case backSideWayArea:
        if(p0Mode == middleSideWayArea){
            if(leaderpos.y() * p.y() < 0){//avoid passing across
                return matchFailure;
            }
            else{
                return oneTotwo;
            }
        } 
        if(p0Mode == middleMidWayArea){
            return oneTofive;
        }
        else{
            return matchFailure;
        }

    case middleSideWayArea:
        if(p0Mode == middleSideWayArea){
            if(p.y() * leaderpos.y() < 0){//avoid passing across
                return matchFailure;
            }
            else{
                return twoTotwo;
            }
        }
        if(p0Mode == middleMidWayArea){
            return twoTofive;
        }
        if(p0Mode == frontMidWayArea){
            return twoTosix;
        }
        if(p0Mode == frontSideWayArea){
            if(p.y() * leaderpos.y() < 0){//avoid passing across
                return matchFailure;
            }
            else{
                return twoTothree;
            }
        }

    case frontSideWayArea:
        if(p0Mode == frontMidWayArea){
            return threeTosix;
        }
        if(p0Mode == middleSideWayArea){
            if(p.y() * leaderpos.y() < 0){//avoid passing across
                return matchFailure;
            }
            else{
                return threeTotwo;
            }
        }
        else{
            return matchFailure;
        }

    case backMidWayArea:
        if(p0Mode == middleSideWayArea){
            return fourTotwo;
        }
        if(p0Mode == middleMidWayArea){
            return fourTofive;
        }
        else{
            return matchFailure;
        }
        
    case middleMidWayArea:
        if(p0Mode == middleSideWayArea){
            return fiveTotwo;
        }
        if(p0Mode == middleMidWayArea){
            return fiveTosix;
        }
        else{
            return matchFailure;
        }
    case frontMidWayArea:
        if(p0Mode == frontSideWayArea){
            return sixTothree;
        }
        if(p0Mode == middleMidWayArea){
            return sixTofive;
        }
        if(p0Mode == middleSideWayArea){
            return sixTotwo;
        }
        if(p0Mode == frontMidWayArea){
            return sixTosix;
        }
        else{
            return matchFailure;
        }
    }
}
//根据区域匹配的结果进行权重划分，以表示我们鼓励哪些区域之间的传球
double calculateAreaMatchWeight(int matchNum){
    double MatchWeight = 0.0;
    switch (matchNum)
    {
    case matchFailure:
       return MatchWeight;
    case oneTotwo:
       MatchWeight = 1.0;
       return MatchWeight;
    case oneTofive:
       MatchWeight = 0.7;
       return MatchWeight;
    case twoTotwo:
       MatchWeight = 0.5;
       return MatchWeight;
    case twoTofive:
       MatchWeight = 0.9;
       return MatchWeight;
    case twoTosix:
       MatchWeight = 1.0;
       return MatchWeight;
    case twoTothree:
       MatchWeight = 1.0;
       return MatchWeight;
    case threeTosix:
       MatchWeight = 0.8;
       return MatchWeight;
    case threeTotwo:
       MatchWeight = 0.9;
       return MatchWeight;
    case fourTotwo:
       MatchWeight = 0.9;
       return MatchWeight;
    case fourTofive:
       MatchWeight = 0.6;
       return MatchWeight;
    case fiveTotwo:
       MatchWeight = 0.8;
       return MatchWeight;
    case fiveTosix:
       MatchWeight = 0.7;
       return MatchWeight;
    case sixTothree:
       MatchWeight = 0.9;
       return MatchWeight;
    case sixTotwo:
       MatchWeight = 0.7;
       return MatchWeight;
    case sixTofive:
       MatchWeight = 0.9;
       return MatchWeight;
    case sixTosix:
       MatchWeight = 0.7;
       return MatchWeight;
    }
}
// 计算某个区域内的敌方d车辆的数量
int calculateAreaEnemyNum(int AreaNum){
    int Num = 0;
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->theirPlayer(i).Valid())
            continue;
        if(divideArea(vision->theirPlayer(i).Pos()) == AreaNum)
            Num++;
    }
    return Num;
}
// double calculateBackWeight(CGeoPoint leaderPos, CGeoPoint p0){
//     int leaderAreaNum = divideArea(leaderPos);
//     int p0AreaNum = divideArea(p0);
//     AreaMatchResult matchMode;
//     double angle = calculateAngle(leaderPos, p0);
//     double backWeight = 0;
//     switch (matchMode)
//     {
//     case matchFailure:
//         backWeight = -99999;
//         return backWeight;
//     case oneTotwo:
        
//         return backWeight;
//     case oneTofive:
        
//         return backWeight;
//     case twoTotwo:
        
//         return backWeight;
//     case twoTofive:
        
//         return backWeight;
//     case twoTosix:
        
//         return backWeight;
//     case twoTothree:
        
//         return backWeight;
//     case threeTosix:
        
//         return backWeight;
//     case threeTotwo:
        
//         return backWeight;
//     case fourTotwo:
        
//         return backWeight;
//     case fourTofive:
        
//         return backWeight;
//     case fiveTotwo:
        
//         return backWeight;
//     case fiveTosix:
        
//         return backWeight;
//     case sixTothree:
        
//         return backWeight;
//     case sixTotwo:
        
//         return backWeight;
//     case sixTofive:
        
//         return backWeight;
//     case sixTosix:
        
//         return backWeight;
//     }
// }

// double calculateSideWeight(CGeoPoint leaderPos, CGeoPoint p0){//考虑计算球在边路之间传递与向边路发展的潜力
//     int leaderAreaNum = divideArea(leaderPos);
//     int p0AreaNum = divideArea(p0);
//     AreaMatchResult matchMode;
//     double angle = calculateAngle(leaderPos, p0);
//     double sideWeight = 0;
//     switch (matchMode)
//     {
//     case matchFailure:
//         sideWeight = -99999;
//         return sideWeight;
//     case oneTotwo:
//         sideWeight = 1.0;
//         return sideWeight;
//     case oneTofive:
//         sideWeight = 0;
//         return sideWeight;
//     case twoTotwo:
//         sideWeight = 1.0 * fabs(leaderPos.x() - p0.x()) / 7500;
//         return sideWeight;
//     case twoTofive:
//         sideWeight = 1.0 - 2 * angle / PARAM::Math::PI;
//         return sideWeight;
//     case twoTosix:
//         sideWeight = 1.0 - 2 * angle / PARAM::Math::PI;
//         return sideWeight;
//     case twoTothree:
//         sideWeight = 1.0;
//         return sideWeight;
//     case threeTosix:
        
//         return sideWeight;
//     case threeTotwo:
        
//         return sideWeight;
//     case fourTotwo:
        
//         return sideWeight;
//     case fourTofive:
        
//         return sideWeight;
//     case fiveTotwo:
        
//         return sideWeight;
//     case fiveTosix:
        
//         return sideWeight;
//     case sixTothree:
        
//         return sideWeight;
//     case sixTotwo:
        
//         return sideWeight;
//     case sixTofive:
        
//         return sideWeight;
//     case sixTosix:
        
//         return sideWeight;
//     }
// }
