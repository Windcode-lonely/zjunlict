#include "FreeKickoff.h"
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
#include "staticparams.h"
#include "ballmodel.h"
#include "parammanager.h"
#include "kickregulation.h"

namespace  {
    const double radius = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    const double kick_angle_thread = 0.04;
    double SHOOT_ACCURACY = 5.0;       //射门精度，角度制
    double PASS_ACCURACY = 3.0;       //射门精度，角度制
    const bool show_freekickoff_msg = false;
    const bool show_freekickoff_plot = true;
}

CFreeKickoff::CFreeKickoff()
{
    ballPos_valid = CGeoPoint(9999,9999);
    stopPos = CGeoPoint(9999,9999);
    ZSS::ZParamManager::instance()->loadParam(SHOOT_ACCURACY, "GetBall/ShootAccuracy", 5.0);
    ZSS::ZParamManager::instance()->loadParam(PASS_ACCURACY, "GetBall/PassAccuracy", 3.0);
}

void CFreeKickoff::plan(const CVisionModule* pVision)
{
    TaskT myTask(task());
    const int robotNum = task().executor;
    const CGeoPoint passPos = task().player.pos;
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    bool needkick = task().player.flag & PlayerStatus::KICK;//是否需要射出球
    bool needchip = task().player.flag & PlayerStatus::CHIP;//是否挑射
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    if (ball.Valid()) ballPos_valid = ball.Pos();
    CVector me_dir = Utils::Polar2Vector(1, me.Dir());
    double precision = task().player.kickprecision;
    bool shootGoal = Utils::InTheirPenaltyArea(passPos, 0);
    // 传球精度控制
    precision = task().player.kickprecision > 0 ? task().player.kickprecision
                                                       : shootGoal ? (SHOOT_ACCURACY) : PASS_ACCURACY;
    double power = task().player.kickpower;
//    power = KickRegulation::instance()->regulateCheck(robotNum, power, (passPos-me.Pos()).dir(), needchip, precision*1.5*PARAM::Math::PI/180.0, 0);
//    if (power == 0) power = 3300;

//     if (!frared) // slowly get close
//     {
//         myTask.player.dribble_power = 1; //dribble_power
//         CVector ball2stop = Utils::Polar2Vector(0.8*radius, (me.RawPos()-ballPos_valid).dir());
//         stopPos = CGeoPoint(ballPos_valid + ball2stop);
//         myTask.player.pos = stopPos; //stop_point
//         GDebugEngine::Instance()->gui_debug_msg(stopPos,QString("StopPos").toLatin1());
//         myTask.player.angle = (ball.Pos()-me.RawPos()).dir();  //dir
//         myTask.player.use_dir = 0; //usedir
//         myTask.player.style = 1; //style
//         myTask.player.vel = CVector(0,0); //vclose
//         myTask.player.max_speed = 2000;
//     }
//     else //turn and kick
//     {
//         myTask.player.pos = ballPos_valid; //center
// //        myTask.player.angle = 1.25*radius; //radius
//         myTask.player.rotate_radius = ballPos_valid.dist(me.RawPos());
//         myTask.player.use_dir = 0; //usedir
//         myTask.player.style = 2; //style
//         myTask.player.dribble_power = 1; //dribble_power
//         myTask.player.speed_x = 0; //vx_offset
//         myTask.player.angle = (passPos-me.RawPos()).dir(); //circle_out_angle
//         myTask.player.max_rot_speed = 2;
//         if (fabs(me_dir.theta(passPos-me.RawPos())) < kick_angle_thread && fabs(me.RotVel())<0.3 && me.RotVel()*me_dir.theta(passPos-me.RawPos())<0)
//         {
//             if (needkick) KickStatus::Instance()->setKick(robotNum, power);
//             if (needchip) KickStatus::Instance()->setChipKick(robotNum, power);
//         }
//     }
    myTask.player.dribble_power = 1; //dribble_power
    CVector ball2stop = Utils::Polar2Vector(0.8*radius, (me.RawPos()-ballPos_valid).dir());
    stopPos = CGeoPoint(ballPos_valid + ball2stop);
    myTask.player.pos = stopPos; //stop_point
    GDebugEngine::Instance()->gui_debug_msg(stopPos,QString("StopPos").toLatin1());
    myTask.player.angle = (ball.Pos()-me.RawPos()).dir();  //dir
    myTask.player.use_dir = 0; //usedir
    myTask.player.style = 1; //style
    myTask.player.vel = CVector(0,0); //vclose
    myTask.player.max_speed = 2000;
    myTask.player.specify_path_plan_area = true; //don't avoid penalty and outfield
    if (needkick) KickStatus::Instance()->setKick(robotNum, power);
    if (needchip) KickStatus::Instance()->setChipKick(robotNum, power);

    if (show_freekickoff_msg)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,-1400),QString("flag: %1").arg(task().player.flag).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,-1800),QString("KICK: %1").arg(PlayerStatus::KICK).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,-1600),QString("CHIP: %1").arg(PlayerStatus::CHIP).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,1800),QString("needkick: %1").arg(needkick).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,1600),QString("needchip: %1").arg(needchip).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,1400),QString("ballPos_valid.x(): %1").arg(ballPos_valid.x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,1200),QString("ballPos_valid.y(): %1").arg(ballPos_valid.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,1000),QString("deltheta_ball: %1").arg(fabs(me_dir.theta(ballPos_valid-me.RawPos()))).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,800),QString("deltheta_kick: %1").arg(fabs(me_dir.theta(passPos-me.RawPos()))).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,600),QString("power: %1").arg(power).toLatin1());
    }
    if (show_freekickoff_plot)
    {   
        GDebugEngine::Instance()->gui_debug_line(me.RawPos(), me.RawPos() + Utils::Polar2Vector(1000, me.Dir()), COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_line(me.RawPos(), passPos, COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_x(stopPos);
        GDebugEngine::Instance()->gui_debug_x(passPos, 2);
    }
    setSubTask(TaskFactoryV2::Instance()->CircleMoveV2(myTask));
    CStatedTask::plan(pVision);
}

CPlayerCommand* CFreeKickoff::execute(const CVisionModule* pVision)
{
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}

