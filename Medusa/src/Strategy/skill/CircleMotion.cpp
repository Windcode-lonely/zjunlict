#include "CircleMotion.h"
#include "CommandFactory.h"
#include "VisionModule.h"
#include "WorldDefine.h"
#include "Factory.h"
#include "utils.h"
#include "GDebugEngine.h"

namespace  {
    const double TransAcc = 50;
    double maxfriction = 0;
    bool DEBUG = true;
    double nextVel = 0;
}

CCircleMotion::CCircleMotion()
{

}

void CCircleMotion::plan(const CVisionModule *pVision){}

CPlayerCommand* CCircleMotion::execute(const CVisionModule *pVision){
    const int vecNum = task().executor;
    const CGeoPoint center = task().player.pos;
    const double radius = task().player.angle;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    const double SpeedNow = me.Vel().mod();
    const CVector toCenter = me.Pos() - center;
    const bool usedir = task().player.ispass;
    CGeoPoint targetPos = center + toCenter.unit()*radius;
    double radiusNow = me.Pos().dist(center);
    CCommandFactory* pCmdFactory = CmdFactory::Instance();
    double targetDir = Utils::Normalize(toCenter.dir());
    if(radiusNow <= radius+200){
        nextVel += TransAcc/PARAM::Vision::FRAME_RATE;
        if(SpeedNow*SpeedNow/radiusNow > maxfriction) maxfriction = SpeedNow*SpeedNow/radiusNow;
    }
    double rotVel = nextVel / radiusNow + Utils::Normalize(targetDir - me.Dir())*10;
    if(usedir) rotVel = M_PI;
    CVector nextSpeed = toCenter.rotate(M_PI/2.0).unit()*nextVel;
    CVector payback = (targetPos - me.Pos())*2.0;
    payback = payback.mod() > 800? payback.unit()*800:payback;
    nextSpeed = (nextSpeed + payback).unit()*nextSpeed.mod();
    nextSpeed = nextSpeed.rotate(-me.Dir());
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_arc(center, radius, 0, 360, 5);
        GDebugEngine::Instance()->gui_debug_x(targetPos, 4);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+toCenter.rotate(M_PI/2.0).unit()*nextVel, 3);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+payback, 6);
        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(100,0), QString("friction: %1").arg(maxfriction).toLatin1());
    }
    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNum, nextSpeed.x(), nextSpeed.y(), rotVel, usedir, 0));
}
