#ifndef PASSPOSEVALUATE_H
#define PASSPOSEVALUATE_H
#include <vector>
#include "geometry.h"
#include "singleton.hpp"
#include "areadividing.h""
enum EvaluateMode{
    PASS = 1,
    SHOOT = 2,
    FREE_KICK = 3,
    SUPPORT = 4,
    BACK = 5,
    SUPPORT_CHIP = 6,
    BACK_CHIP = 7,
    SHOOT_CHIP = 8,
    SELF_PASS = 9,
    TRANSITION = 10,
    FREE_KICK_FLAT = 11, // wang lijie add 
    LAUTARO_WAIT = 12,  // wang lijie add
    PASS_CHIP = 13, // Liu Hanchuan add
    WEAK_SIDE_PASS = 14, // Liu Hanchuan add
    DIRECT_PASS = 15, // Liu Hanchuan add
    // 我也要add吗
    COUNTER_PASS = 16,
    SUPPRESSIVE_PASS = 17,
    
};
class CPassPosEvaluate {
public:
    CPassPosEvaluate();
    std::vector<float> evaluateFunc(CGeoPoint candidate,CGeoPoint leaderPos, EvaluateMode mode);
    std::vector<CGeoPoint> generateFreeKickPoints();
    std::vector<CGeoPoint> generateFreeKickPoints_static();
    std::vector<CGeoPoint> generateFreeKickFlatPoints(CGeoPoint ballPos); // wang lijie add
    std::vector<CGeoPoint> generateLautaroWaitPoints(CGeoPoint LukakuStancePos); // wang lijie add
    std::vector<CGeoPoint> generatePointsInRectangle(CGeoPoint p1, CGeoPoint p2, CGeoPoint p3, CGeoPoint p4, int numPoints); //wang lijie add
    bool passBack(CGeoPoint candidate,CGeoPoint leaderPos, bool isFlat);
    bool pass2lowThreat(CGeoPoint candidate,CGeoPoint leaderPos);
    bool passTooClose(CGeoPoint candidate,CGeoPoint leaderPos,bool selfPass);
    bool chipInvalid(CGeoPoint candidate,CGeoPoint leaderPos);
    bool passAcrossPenalty(CGeoPoint candidate,CGeoPoint leaderPos);
    bool validPass(CGeoPoint candidate,CGeoPoint leaderPos,bool flat);
    bool validSelfPass(CGeoPoint candidate,CGeoPoint leaderPos);
    bool canTouch(const CGeoPoint &candidate,const CGeoPoint &leaderPos, const CGeoPoint &ballPos);
    bool passBlocked(const CGeoPoint &candidate,const CGeoPoint &leaderPos);
    // float evaluateSelfPass(CGeoPoint candidate, CGeoPoint neymarPos, float neymarDir, float rotVel, CGeoPoint finalPos);
};
typedef Singleton<CPassPosEvaluate> PassPosEvaluate;
#endif // PASSPOSEVALUATE_H