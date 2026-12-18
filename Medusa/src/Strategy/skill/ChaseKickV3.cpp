#include "ChaseKickV3.h"
#include "GDebugEngine.h"
#include <VisionModule.h>
#include "skill/Factory.h"
#include <utils.h>
#include <ControlModel.h>
#include <cornell/Trajectory.h>
#include <RobotCapability.h>
#include <CMmotion.h>
#include <RobotSensor.h>
#include "utils.h"
#include "ShootRangeList.h"
#include <CommandFactory.h>
#include "TouchKickPos.h"
#include "BallSpeedModel.h"
#include "ballmodel.h"
#include <GDebugEngine.h>
#include "PlayInterface.h"
#include "KickStatus.h"
#include "WorldModel.h"
#include "parammanager.h"
#include "NormalPlayUtils.h"
#include "SkillUtils.h"
namespace
{ 
    // taskMode tag
    const int CHASEBALL = 0;
    const int TRACKBALL = 1;
    const int CHASE_TOUCH = 2;
    const int STATIC_TOUCH = 3;
    const int AVOIDBALL = 4;

    const double chaseDist = 900;
    const double touchDist = 200;

    const double DEBUG_TEXT_HIGH = 50*10;

    // switch
    bool verbose = true;
    bool ONLY_TRACK = true;
    bool IS_SIMULATION = true;

    // threshold
    const double DIST_THRES = 50;
    const double DIR_THRES = PARAM::Math::PI/7;
    const double CAN_KICK_THRES = 3;
    const double EDGE_THRES = 100;

    const double TOUCH_VEL = 1700;

    // pid controller
    QString output_path_x = "trans_x.txt";
    QString output_path_y = "trans_y.txt";
    QString output_path_rot = "rot.txt";

    // for simulation
    double rot_p = 6.0;
    double rot_i = 0.0;
    double rot_d = 2.0;
    double rot_limit = 25;

    // for real robot
    // double rot_p = 4.0;
    // double rot_i = 0.5;
    // double rot_d = 1.0;
    // double rot_limit = 25;

    // for simulation
    double trans_p = 0.6;
    double trans_i = 0.4;   // 0.4
    double trans_d = 0.5;   // 0.5
    double trans_limit = 1400;

    // for real robot
    // double trans_p = 2.5;
    // double trans_i = 0.4;   // 0.4
    // double trans_d = 0.1;   // 0.5
    // double trans_limit = 1400;
}

CChaseKickV3::CChaseKickV3()
{
    rotVelController.set_param(rot_p, rot_i, rot_d, -rot_limit, rot_limit);
    rotVelController.enable_file_output(true, output_path_rot);
    transVelControllerX.set_param(trans_p, trans_i, trans_d, -trans_limit, trans_limit);
    transVelControllerX.enable_file_output(true, output_path_x);
    transVelControllerY.set_param(trans_p, trans_i, trans_d, -trans_limit, trans_limit);
    transVelControllerY.enable_file_output(true, output_path_y);

    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION, "Alert/IsSimulation", false);

    canKickCnt = 0;
    touchCnt = 0;
}

void CChaseKickV3::plan(const CVisionModule* pVision)
{
    /* -------------------------------------- Step 1: process basic informations -------------------------------------- */

    // receive task
    const int robotNum = task().executor;
    const CGeoPoint targetPoint = task().player.pos;
    const double power = task().player.rotdir;
    const int kick_flag = task().player.kick_flag;
    bool needkick = kick_flag & PlayerStatus::KICK;//是否需要射出球
    bool needforcekick = kick_flag & PlayerStatus::FORCE_KICK;//是否需要强射
    bool isChip = kick_flag & PlayerStatus::CHIP;//是否挑射
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 1000), QString("power:%1").arg(power).toLatin1(), COLOR_RED);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 1200), QString("needkick:%1").arg(needkick).toLatin1(), COLOR_RED);

    // process frared information
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    int fraredOn = RobotSensor::Instance()->fraredOn(robotNum);
    int fraredOff = RobotSensor::Instance()->fraredOff(robotNum);

    // process vision information
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    const CVector me2ball = ball.RawPos() - me.RawPos();
    const CVector me2target = targetPoint - me.RawPos();
    const CVector ball2target = targetPoint - ball.RawPos();
    CGeoPoint touchPos = ball.Pos()+Utils::Polar2Vector(touchDist, Utils::Normalize(PARAM::Math::PI+ball2target.dir()));
    Utils::MakeInField(touchPos,EDGE_THRES);
    if(Utils::InOurPenaltyArea(touchPos,EDGE_THRES))
        touchPos = Utils::MakeOutOfOurPenaltyArea(touchPos,EDGE_THRES);
    if(Utils::InTheirPenaltyArea(touchPos,EDGE_THRES))
        touchPos = Utils::MakeOutOfTheirPenaltyArea(touchPos,EDGE_THRES);

    // process intercept information
    CGeoPoint interPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);

    /* -------------------------------------- Step 2: judge taskMode -------------------------------------- */

    if(me2ball.mod() >= chaseDist/*  && me.Vel().mod() >= ball.Vel().mod() * 0.5 */) {
        taskMode = CHASEBALL;
    }
    else if (fabs(Utils::Normalize(me2ball.dir() - ball.Vel().dir()) > PARAM::Math::PI / 1.6)) {
        taskMode = AVOIDBALL;
    }
    else {
        taskMode = TRACKBALL;
    }

    double touchDistErr = (touchPos - me.Pos()).mod();
    double touchDirErr = fabs(Utils::Normalize(me2ball.dir() - me.Dir()));

    double dist_thres_factor = lastTaskMode == CHASE_TOUCH ? 5 : 1.0;
    if(touchDistErr < DIST_THRES * dist_thres_factor && touchDirErr < DIR_THRES) canKickCnt++;
    else canKickCnt = 0;

    if(canKickCnt >= CAN_KICK_THRES || lastTaskMode == CHASE_TOUCH) {
        taskMode = CHASE_TOUCH;
    }

    if(ONLY_TRACK) taskMode = TRACKBALL;

    /* -------------------------------------- Step 3: kinematic calculations -------------------------------------- */
    CVector trackVel = ball.Vel()*1.1;  // sim 0.9
    CVector targetVel = ball.Vel();
    double targetAcc = ball.Acc().mod();

    // pid control: transvel compensation and rotation
    double transErrX = touchPos.x() - me.Pos().x();
    double transErrY = touchPos.y() - me.Pos().y();
    double rotErr = Utils::Normalize(ball2target.dir() - me.Dir());
    double transXComp = transVelControllerX.control(transErrX, touchPos.x());
    double transYComp = transVelControllerY.control(transErrY, touchPos.y());
    double rotVel = rotVelController.control(rotErr, ball2target.dir());

    // relative touch vel
    double relaTouchVelX = TOUCH_VEL * cos(me2ball.dir());
    double relaTouchVelY = TOUCH_VEL * sin(me2ball.dir());


    double trackVelX = trackVel.x() + transXComp;
    double trackVelY = trackVel.y() + transYComp;
    world2robot(trackVelX, trackVelY, me.Dir());

    if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*2.2, -PARAM::Math::PI/1.5), QString("my vel:%1").arg(me.Vel().mod()).toLatin1(), COLOR_RED);

    /* -------------------------------------- Step 4: set subtask -------------------------------------- */

    switch (taskMode) {
        case CHASEBALL: {
            setSubTask(PlayerRole::makeItGoto(robotNum, touchPos, me2target.dir(), ball.Vel()*2.2, 0, task().player.flag));
            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "ChaseBall", COLOR_RED);
        } break;

        case TRACKBALL: {
            if(targetVel.mod() >= 0) {
                setSubTask(PlayerRole::makeItOpenRun(robotNum, trackVelX, trackVelY, rotVel, targetAcc, 0, task().player.flag, touchPos, 0));
                if(verbose) {
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "TrackBall", COLOR_RED);
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*1.3, -PARAM::Math::PI/1.5), QString("error:%1, %2").arg(transErrX).arg(transErrY).toLatin1(), COLOR_RED);
                    // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*1.5, -PARAM::Math::PI/1.5), QString("trans:%1, rot:%2").arg(transXComp).arg(transYComp).toLatin1(), COLOR_RED);
                    // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*1.5, -PARAM::Math::PI/1.5), QString("x:%1, y:%2").arg(newVelX_world).arg(newVelY_world).toLatin1(), COLOR_RED);
                    GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+ball.Vel(), COLOR_GREEN);
                    GDebugEngine::Instance()->gui_debug_line(me.Pos(), targetPoint, COLOR_GREEN);
                    GDebugEngine::Instance()->gui_debug_x(touchPos, COLOR_GREEN);
                    double robot_v = sqrt(trackVelX*trackVelX + trackVelY*trackVelY);
                    double vel_comp = sqrt(transXComp*transXComp + transYComp*transYComp);
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*1.6, -PARAM::Math::PI/1.5), QString("track_v:%1,v:%2,comp:%3,w:%4").arg(trackVel.mod()).arg(robot_v).arg(vel_comp).arg(rotVel).toLatin1(), COLOR_RED);
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH*1.9, -PARAM::Math::PI/1.5), QString("canKickCnt:%1").arg(canKickCnt).toLatin1(), COLOR_RED);
                }
            }
            else {
                setSubTask(PlayerRole::makeItGoto(robotNum, touchPos, ball2target.dir(), task().player.flag));
            }
        } break;

        case CHASE_TOUCH: {
            double touchVelX = trackVelX + relaTouchVelX;
            double touchVelY = trackVelY + relaTouchVelY;
            world2robot(touchVelX, touchVelY, me.Dir());
            // setSubTask(PlayerRole::makeItOpenRun(robotNum, touchVelX, touchVelY, rotVel, 0, 0, task().player.flag, touchPos, 0));

            double predict_t = (me2ball.mod() - PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER) / touchDist;  // sim /10 * 1.6
            CGeoPoint ballFuturePos = ball.Pos() + Utils::Polar2Vector(BallModel::instance()->flatMoveDist(ball.Vel(), predict_t), ball.Vel().dir());
            setSubTask(PlayerRole::makeItGoto(robotNum, ballFuturePos, (ballFuturePos - me.Pos()).dir(), ball.Vel()*1.7, 0, task().player.flag));

            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "ChaseTouch", COLOR_RED);
        } break;

        case AVOIDBALL: {
            CGeoPoint detourPose_1 = ball.Pos() + Utils::Polar2Vector(200, ball.Vel().dir() + PARAM::Math::PI/1.7);
            CGeoPoint detourPose_2 = ball.Pos() + Utils::Polar2Vector(200, ball.Vel().dir() - PARAM::Math::PI/1.7);
            CGeoPoint avoidPos = (detourPose_1.dist(me.Pos()) < detourPose_2.dist(me.Pos())) ? detourPose_1 : detourPose_2;

            setSubTask(PlayerRole::makeItGoto(robotNum, avoidPos, me2target.dir(), ball.Vel()*1.5, 0, task().player.flag));

            if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "AvoidBall", COLOR_RED);
        }

        default:
            break;
    }

    if(needforcekick) KickStatus::Instance()->setKick(robotNum, power);

    if(needkick && taskMode == CHASE_TOUCH) {
        if(power > 0.1) {
            if(!isChip) {
                KickStatus::Instance()->setKick(robotNum, power);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 1400), QString("Kick:%1").arg(power).toLatin1(), COLOR_RED);
            }
            else if(fraredOn > 2){
                KickStatus::Instance()->setChipKick(robotNum, power);
            }
        }
    }


    // process after main task
    lastTaskMode = taskMode;
	CStatedTask::plan(pVision);
}

CPlayerCommand* CChaseKickV3::execute(const CVisionModule* pVision)
{
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}

void CChaseKickV3::world2robot(double &x, double &y, double angle)
{
    double temp = x;
    x = x * cos(angle) + y * sin(angle);
    y = -temp * sin(angle) + y * cos(angle);
}
