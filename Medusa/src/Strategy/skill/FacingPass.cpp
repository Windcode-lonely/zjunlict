#include "FacingPass.h"
#include "GDebugEngine.h"
#include <VisionModule.h>
#include "skill/Factory.h"
#include <utils.h>
#include <DribbleStatus.h>
#include "BallSpeedModel.h"
#include <RobotSensor.h>
#include <KickStatus.h>
#include "KickDirection.h"
#include "PlayInterface.h"
#include "TaskMediator.h"
#include "CMmotion.h"
#include "SkillUtils.h"
#include "Compensate.h"
#include "ShootModule.h"
#include "kickregulation.h"
#include <algorithm>
#include "staticparams.h"
#include "parammanager.h"
#include <fmt/format.h>
#include <CommandFactory.h>

namespace {
    bool IF_DEBUG = true;
    double CAN_PASS_DIS = PARAM::Vehicle::V2::DRIBBLE_SIZE;
    double CAN_PASS_DIR = PARAM::Vehicle::V2::DRIBBLE_ANGLE;
    int DRIBBLE_POWER_P = 0;
    int DRIBBLE_POWER_R = 3;
}

CFacingPass::CFacingPass():_state(BREAK){
    _lastCycle = 0;
}

void CFacingPass::plan(const CVisionModule* pVision) {
    int robotNum = task().executor;//当前车号
    int passerNum = task().player.player_a;//用于传入持球车号的接口
    int receiverNum = task().player.player_b; //用于传入接球车号的接口

    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    auto& passer = pVision->ourPlayer(passerNum);
    auto& receiver = pVision->ourPlayer(receiverNum);
    CVector passer2receiver = receiver.RawPos() - passer.RawPos();
    CVector receiver2passer = passer.RawPos() - receiver.RawPos();
    const MobileVisionT& ball = pVision->ball();
    auto ball_valid = ball.Valid();
    auto ball_pos = ball_valid ? pVision->ball().RawPos() : pVision->ball().Pos();
    CVector receiver2ball = ball_pos - receiver.RawPos();
    CVector passer2ball = ball_pos - passer.RawPos();
    CVector ball2receiver = receiver.RawPos() - ball_pos;
    double dis = (receiver.RawPos() - ball_pos).mod();
    double dir = fabs(Utils::Normalize(passer2receiver.dir() - passer.Dir()));
    bool frared = RobotSensor::Instance()->IsInfraredOn(receiverNum);
    fraredOn = RobotSensor::Instance()->fraredOn(receiverNum);

    if (pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1) {
        _state = CFacingPass::BREAK;
        dribblePoint = CGeoPoint(-9999*10,-9999*10);
    }
    if(dis < CAN_PASS_DIS+20 /*&& dir < CAN_PASS_DIR*/ &&fraredOn > 20 && frared){
        _state = CFacingPass::PASS;
    }
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-450 * 10, -180 * 10), QString("fraredOn: %1").arg(fraredOn).toLatin1(), 0);
    if (IF_DEBUG) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-450 * 10, -160 * 10), QString("passerNum: %1, receiverNum: %2")
                                            .arg(passerNum)
                                            .arg(receiverNum)
                                            .toLatin1(), 0);}
    if(_state == CFacingPass::BREAK){
        if(robotNum == passerNum){
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5), "Wait for passing", COLOR_YELLOW);
            const CGeoPoint passTarget = MessiDecisionNew::Instance()->getTarget();
            DribbleStatus::Instance()->setDribbleCommand(robotNum, DRIBBLE_POWER_R); 
            TaskT passerTask(task());
            // passerTask.player.pos = ball.RawPos();
            // passerTask.player.angle = passer.Dir();
            // setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(passerTask));

            // setSubTask(PlayerRole::makeItStop(robotNum));     //for test!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

            // double precision = -1;
            // setSubTask(PlayerRole::makeItZBreak(robotNum, passTarget, power, kick_flag, precision));
            if((dribblePoint-RobotSensor::Instance()->dribblePoint(robotNum)).mod()>0.1){
                dribblePoint = RobotSensor::Instance()->dribblePoint(robotNum);
            }
            // if(receiver2passer.mod() < 300){
            //     passerTask.player.angle = passer2receiver.dir();
            // }
            passerTask.player.angle = passer2receiver.dir();
            passerTask.player.flag = PlayerStatus::DRIBBLING | PlayerStatus::BREAK_THROUGH;
            passerTask.player.max_acceleration = 1500;
            passerTask.player.max_deceleration = 1500;
            passerTask.player.max_speed = 1500;
            passerTask.player.max_rot_acceleration = 20;
            passerTask.player.max_rot_speed = 20;
            passerTask.player.path_plan_in_circle = true;
            passerTask.player.path_plan_circle_center = dribblePoint;
            passerTask.player.path_plan_circle_radius = 100*10; // 防止挤出去
            passerTask.player.use_dir = false;
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(passerTask));
            if(receiver2ball.mod()<300){
                setSubTask(PlayerRole::makeItStop(robotNum)); 
            }
        }
        else if(robotNum == receiverNum){
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5), "Go for receiving", COLOR_YELLOW);
            TaskT receiverTask(task());
            // CVector receive_vec = Utils::Polar2Vector(2*PARAM::Vehicle::V2::DRIBBLE_SIZE, passer.Dir());//1.以持球车为目标
            // receiverTask.player.pos = passer.RawPos() + receive_vec;    
            // receiverTask.player.angle = receiver2passer.dir();

            CVector receive_vec = Utils::Polar2Vector(PARAM::Vehicle::V2::DRIBBLE_SIZE-20, passer2ball.dir());//2.以球为目标
            receiverTask.player.pos = ball_pos + receive_vec;    
            receiverTask.player.angle = receiver2ball.dir();
            receiverTask.player.flag |= PlayerStatus::DRIBBLING;
            // if(receiver2ball.mod()<150){
            //     DribbleStatus::Instance()->setDribbleCommand(robotNum, DRIBBLE_POWER_R); 
            // }
            // setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(receiverTask));
            setSubTask(PlayerRole::makeItGoto(robotNum, receiverTask.player.pos, receiverTask.player.angle, receiverTask.player.flag));
        }
        else{
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5), "Num Error!!!", COLOR_RED);
        }
    }
    if(_state == CFacingPass::PASS){
        if(robotNum == passerNum){
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5), "Facing Pass", COLOR_YELLOW);
            DribbleStatus::Instance()->setDribbleCommand(robotNum, DRIBBLE_POWER_P); 
            TaskT passerTask(task()); 
            passerTask.player.pos = receiver.RawPos() + Utils::Polar2Vector(6*PARAM::Vehicle::V2::DRIBBLE_SIZE, passer.Dir());
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(passerTask));
            // setSubTask(PlayerRole::makeItStop(robotNum));  
        }
        else if(robotNum == receiverNum){
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5), "Facing Receive", COLOR_YELLOW);
            DribbleStatus::Instance()->setDribbleCommand(robotNum, DRIBBLE_POWER_R); 
            TaskT receiverTask(task()); 

            CVector receive_vec = Utils::Polar2Vector(PARAM::Vehicle::V2::DRIBBLE_SIZE, ball2receiver.dir());//2.以球为目标
            receiverTask.player.pos = ball_pos;    
            receiverTask.player.angle = receiver2ball.dir();
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(receiverTask));

            if(fraredOn > 300 && frared){
                //for test!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
                CVector receive_vec = Utils::Polar2Vector(6*PARAM::Vehicle::V2::DRIBBLE_SIZE, -receiver.Dir());
                receiverTask.player.pos = receiver.RawPos() + receive_vec;
                receiverTask.player.angle = receiver2passer.dir();
                receiverTask.player.max_acceleration = 500;
                receiverTask.player.max_deceleration = 500;
                receiverTask.player.max_speed = 1500;
                receiverTask.player.max_rot_acceleration = 20;
                receiverTask.player.max_rot_speed = 20;
                setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(receiverTask));

            }
        }
        else{
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5), "Num Error!!!", COLOR_RED);
        }
    }
    
    _lastCycle = pVision->getCycle();
    CStatedTask::plan(pVision);
}

CPlayerCommand* CFacingPass::execute(const CVisionModule *pVision)
{
    if(subTask()) return subTask()->execute(pVision);
    return nullptr;
}