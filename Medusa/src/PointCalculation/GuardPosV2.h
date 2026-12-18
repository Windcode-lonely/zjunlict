#ifndef CGUARDPOSV2_H
#define CGUARDPOSV2_H

#include "singleton.h"
#include <VisionModule.h>
#include "staticparams.h"
#include <geometry.h>
#include <vector>

class CGuardPosV2
{
public:
    CGuardPosV2();
    void updateVision(const CVisionModule* pVision, int totalGuardNum);
    CGeoPoint backPos(int index);
    CGeoPoint backPosVec(int index);
    bool isShooting(const CVisionModule* pVision);
    int isPassing(const CVisionModule* pVision);
    int missingBack() {
        return _missingBack;
    };
    bool isGateBack(int index);

private:
    void NextPos(CGeoPoint basePos, CGeoPoint& nextPos, double dist, bool moveLeft);
    void generateGatePos(const CVisionModule* pVision);
    void generateGuardPos(CGeoPoint shootPos, CGeoPoint& leftPos, CGeoPoint& rightPos);
    void generateGuardPos(CGeoSegment leftshoot, CGeoSegment rightshoot, CGeoPoint& leftPos, CGeoPoint& rightPos);
    void generateCenterPos(CGeoPoint& leftPos, CGeoPoint& rightPos, int centerNum);
    void checkValid(CGeoPoint& guardPos);
    int _cycle;
    bool updated;
    int _totalGuardNum;
    int _missingBack;
    CGeoPoint _backPos[PARAM::ROBOTNUM];
    std::vector<CGeoPoint> _backPosVector;

};
typedef NormalSingleton<CGuardPosV2> GuardPosV2;
#endif // CGUARDPOSV2_H
