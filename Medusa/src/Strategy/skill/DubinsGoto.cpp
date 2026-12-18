#include "DubinsGoto.h"
#include "CommandFactory.h"
#include "VisionModule.h"
#include "WorldDefine.h"
#include "Factory.h"
#include "utils.h"
#include "GDebugEngine.h"
#include <math.h>
#include "Global.h"
#include "CircleMotionV2.h"
#include "RobotSensor.h"
#include "DubinsCurve.h"
#include "staticparams.h"

namespace  {
    const double m_car = 3.6;
    const double ffmax = 10*1000; //kg*mm/s^2
    const double radius = 200;
    bool isSim = false;
}

CDubinsGoto::CDubinsGoto()
{
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);

}

void CDubinsGoto::clearParams()
{

}

void CDubinsGoto::plan(const CVisionModule* pVision)
{
    TaskT myTask(task());
    const int robotNum = task().executor;
    myTask.executor = robotNum;
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    CGeoPoint pcenter1(0,0), pcenter2(0,0), p1(0,0), p2(0,0);
    int isAntiCircle1 = 0, isAntiCircle2 = 0;
    DubinsCurve(me.Pos(), me.Dir(), task().player.pos, task().player.angle, radius, pVision, PARAM::Vehicle::V2::PLAYER_SIZE*2, pcenter1, p1, isAntiCircle1, pcenter2, p2, isAntiCircle2);
}

CPlayerCommand* CDubinsGoto::execute(const CVisionModule *pVision){
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}


