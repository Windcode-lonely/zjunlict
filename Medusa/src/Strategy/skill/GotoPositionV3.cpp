#include "GotoPositionV3.h"
#include <utils.h>
#include "skill/Factory.h"
#include <CommandFactory.h>
#include <VisionModule.h>
#include <RobotCapability.h>
#include <sstream>
#include <TaskMediator.h>
#include <robot_power.h>
#include <DribbleStatus.h>
#include "PlayInterface.h"
#include <GDebugEngine.h>
#include "DynamicsSafetySearch.h"
#include <fstream>
#include <QDateTime>
#include "parammanager.h"
#include "RobotSensor.h"
#include "ZJUmotion.h"
/************************************************************************/
/*                                                                      */
/************************************************************************/
namespace{
    /// 调试开关
    bool DRAW_TARGET = true;
    bool DRAW_DEBUG_MSG = false;

    double MAX_DIST_NOT_STOP = 3000;
    double MIN_DIST_NOT_STOP = 600;

    /// 用于解决到点晃动的问题
    const double DIST_REACH_CRITICAL = 150;	// [unit : mm]

    /// 底层运动控制参数 ： 默认增大平动的控制性能
    double MAX_TRANSLATION_SPEED = 4000;
    double MAX_TRANSLATION_ACC = 6000;
    double MAX_ROTATION_SPEED = 5;
    double MAX_ROTATION_ACC = 15;
    double MAX_TRANSLATION_DEC = 6500;

    const double TRANSLATION_ACC_LIMIT = 5000;
    double TRANSLATION_SPEED_LIMIT = 3500;
    const double TRANSLATION_ROTATE_ACC_LIMIT = 50;


    double stopBallAvoidDist = 500;
    /// 守门员专用
    double MAX_TRANSLATION_SPEED_GOALIE;
    double MAX_TRANSLATION_ACC_GOALIE;
    double MAX_TRANSLATION_DEC_GOALIE;
    double MAX_ROTATION_ACC_GOALIE;
    double MAX_ROTATION_SPEED_GOALIE;

    /// 后卫专用
    double MAX_TRANSLATION_SPEED_BACK;
    double MAX_TRANSLATION_ACC_BACK;
    double MAX_TRANSLATION_DEC_BACK;
    double MAX_ROTATION_ACC_BACK;
    double MAX_ROTATION_SPEED_BACK;

    /// 底层控制方法参数
    int TASK_TARGET_COLOR = COLOR_CYAN;
    int SAO_ACTION;

    double Y_COMPENSATE_K;
    double Y_COMPENSATE_B;
    bool save_command;
}
using namespace PARAM::Vehicle::V2;

/// 构造函数 ： 参数初始化
CGotoPositionV3::CGotoPositionV3()
{
    ZSS::ZParamManager::instance()->loadParam(MAX_DIST_NOT_STOP,"CGotoPositionV2/MaxDistNotStop",60*10);
    ZSS::ZParamManager::instance()->loadParam(MIN_DIST_NOT_STOP,"CGotoPositionV2/MinDistNotStop",20*10);

    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_SPEED,"CGotoPositionV2/MNormalSpeed",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_ACC,"CGotoPositionV2/MNormalAcc",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_DEC,"CGotoPositionV2/MNormalDec",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_SPEED_BACK,"CGotoPositionV2/MBackSpeed",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_ACC_BACK,"CGotoPositionV2/MBackAcc",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_DEC_BACK,"CGotoPositionV2/MBackDec",450*10);

    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_ACC_BACK,"CGotoPositionV2/MBackRotateAcc",15);
    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_SPEED_BACK,"CGotoPositionV2/MBackRotateSpeed",15);

    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_SPEED_GOALIE,"CGotoPositionV2/MGoalieSpeed",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_ACC_GOALIE,"CGotoPositionV2/MGoalieAcc",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_DEC_GOALIE,"CGotoPositionV2/MGoalieDec",450*10);

    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_ACC_GOALIE,"CGotoPositionV2/MGoalieRotateAcc",15);
    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_SPEED_GOALIE,"CGotoPositionV2/MGoalieRotateSpeed",15);

    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_SPEED,"CGotoPositionV2/RotationSpeed",15);
    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_ACC,"CGotoPositionV2/RotationAcc",15);
    ZSS::ZParamManager::instance()->loadParam(DRAW_TARGET,"Debug/TargetPos",false);
    ZSS::ZParamManager::instance()->loadParam(SAO_ACTION,"Alert/SaoAction",0);
    ZSS::ZParamManager::instance()->loadParam(Y_COMPENSATE_K,"CGotoPositionV2/YCompensateK",0.0035);
    ZSS::ZParamManager::instance()->loadParam(Y_COMPENSATE_B,"CGotoPositionV2/YCompensateB",-0.1042);

    ZSS::ZParamManager::instance()->loadParam(TRANSLATION_SPEED_LIMIT,"CGotoPositionV2/NormalSpeedLimit",400*10); //下发速度最大限制，守门员、后卫除外
}

/// 输出流 ： 参数显示
void CGotoPositionV3::toStream(std::ostream& os) const
{
    os << "Going to " << task().player.pos<<" angle:"<<task().player.angle;
}

/// 规划入口
void CGotoPositionV3::plan(const CVisionModule* pVision)
{
    return ;
}

/// 执行接口
CPlayerCommand* CGotoPositionV3::execute(const CVisionModule* pVision)
{
    /************************************************************************/
    /* 任务参数解析                                                         */
    /************************************************************************/
    const int vecNumber = task().executor;
    const PlayerVisionT& self = pVision->ourPlayer(vecNumber);
    const CGeoPoint& vecPos = self.Pos();							// 小车的位置
    CGeoPoint target = task().player.pos;							// 目标的位置
    playerFlag = task().player.flag;
    const bool needBreakRotate = (playerFlag & PlayerStatus::BREAK_THROUGH);
    const bool isBack = TaskMediator::Instance()->isBack(vecNumber);

    const bool avoidBallCircle = (WorldModel::Instance()->CurrentRefereeMsg() == "GameStop") || (playerFlag & PlayerStatus::AVOID_STOP_BALL_CIRCLE);
    /************************************************************************/
    /* 修正非法目标点输入                                                   */
    /************************************************************************/
    if (isnan(target.x()) || isnan(target.y())) {
        target = self.Pos();
        cout << "Target Pos is NaN, vecNumber is : " << vecNumber << endl;
    }

    //如果是后卫且距离禁区比较远，需要打开DSS避障，防止刚匹配的后卫发生碰撞
    //在禁区边的后卫允许撞车，否则容易被进球!!!
    if(isBack && !Utils::InOurPenaltyArea(vecPos, 40*10)) {
        playerFlag |= PlayerStatus::ALLOW_DSS;
    }

    double avoidLength = PARAM::Vehicle::V2::PLAYER_SIZE;
    if ((playerFlag & PlayerStatus::FREE_KICK)) {
        avoidLength += 20.0*10;
    }

    target = avoidPenaltyArea(pVision, vecPos, target, avoidLength, vecNumber);

    // 记录当前的规划执行目标点
    if(task().player.vel.mod() > 1e-8) {
        GDebugEngine::Instance()->gui_debug_line(target, target + task().player.vel / 10, COLOR_WHITE);
    }
    if(avoidBallCircle) {
        double buffer = PARAM::Vehicle::V2::PLAYER_SIZE;
        CGeoPoint ballPos = pVision->ball().Pos();
        target = Utils::MakeOutOfCircle(ballPos, stopBallAvoidDist, target, buffer);
        if(self.Pos().dist(ballPos) < stopBallAvoidDist + buffer)
            target = Utils::MakeOutOfCircle(self.Pos(), stopBallAvoidDist, target, buffer);
    }
    const bool dribble = playerFlag & PlayerStatus::DRIBBLING;
    unsigned char dribblePower = 0;
    CCommandFactory* pCmdFactory = CmdFactory::Instance();					// 指向CommandFactoryV2的指针
    PlayerCapabilityT capability = setCapability(pVision);

    /************************************************************************/
    /* 确定初末状态 结合 选取的控制方式生成运动指令                  */
    /************************************************************************/
    bool use_dir = true;
    PlayerPoseT final;
    final.SetPos(target);
    final.SetDir((playerFlag & (PlayerStatus::TURN_AROUND_FRONT)) ? self.Dir() : task().player.angle);
    final.SetVel(task().player.vel);
    final.SetRotVel(task().player.rotvel);

    CGeoPoint P1(task().player.speed_x, task().player.speed_y);
    CGeoPoint P2(task().ball.pos);

    zjumotion->BeziertoPoint(self, final, capability, use_dir, vecNumber, P1, P2);
    CVector globalVel = zjumotion->nextPose[vecNumber]->Vel();

    double rotVel = zjumotion->nextPose[vecNumber]->RotVel();           // 旋转速度
    CVector localVel = zjumotion->Getlocalvelocity(vecNumber);

    unsigned char set_power = DribbleStatus::Instance()->getDribbleCommand(vecNumber);

    if (set_power > 0) {
        dribblePower = set_power;
    }
    else {
        dribblePower = DRIBBLE_DISABLED;
    }

    if (dribble) {
        dribblePower = DRIBBLE_NORAML;
    }
    double commandangle = globalVel.dir();
    /// 生成并返回控制指令
    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNumber, localVel.x(), localVel.y(), 0, 0, dribblePower));
}

PlayerCapabilityT CGotoPositionV3::setCapability(const CVisionModule *pVision) {
    const int vecNumber = task().executor;
    const bool isGoalie = (vecNumber == TaskMediator::Instance()->goalie());
    const bool isBack = TaskMediator::Instance()->isBack(vecNumber);

    const int playerFlag = task().player.flag;
    PlayerCapabilityT capability;

    // Traslation 确定运动参数
    if (vecNumber == TaskMediator::Instance()->goalie()) {
        capability.maxSpeed = MAX_TRANSLATION_SPEED_GOALIE;
        capability.maxAccel = MAX_TRANSLATION_ACC_GOALIE;
        capability.maxDec = MAX_TRANSLATION_DEC_GOALIE;
        // Rotation	  确定转动运动参数
        capability.maxAngularSpeed = MAX_ROTATION_SPEED_GOALIE;
        capability.maxAngularAccel = MAX_ROTATION_ACC_GOALIE;
        capability.maxAngularDec = MAX_ROTATION_ACC_GOALIE;
    }
    else if (TaskMediator::Instance()->isBack(vecNumber)) {
        capability.maxSpeed = MAX_TRANSLATION_SPEED_BACK;
        capability.maxAccel = MAX_TRANSLATION_ACC_BACK;
        capability.maxDec = MAX_TRANSLATION_DEC_BACK;
        // Rotation	  确定转动运动参数
        capability.maxAngularSpeed = MAX_ROTATION_SPEED_BACK;
        capability.maxAngularAccel = MAX_ROTATION_ACC_BACK;
        capability.maxAngularDec = MAX_ROTATION_ACC_BACK;
    }
    else {
        capability.maxSpeed = MAX_TRANSLATION_SPEED;
        capability.maxAccel = MAX_TRANSLATION_ACC;
        capability.maxDec = MAX_TRANSLATION_DEC;
        // Rotation	  确定转动运动参数
        capability.maxAngularSpeed = MAX_ROTATION_SPEED;
        capability.maxAngularAccel = MAX_ROTATION_ACC;
        capability.maxAngularDec = MAX_ROTATION_ACC;
    }



    if (task().player.max_acceleration > 1e-8) {
        capability.maxAccel = task().player.max_acceleration > TRANSLATION_ACC_LIMIT ? TRANSLATION_ACC_LIMIT : task().player.max_acceleration;
        if(isGoalie || isBack)
            capability.maxAccel = task().player.max_acceleration;
        capability.maxDec = capability.maxAccel;
    }
    if (task().player.max_speed > 1e-8) {
        capability.maxSpeed = task().player.max_speed > TRANSLATION_SPEED_LIMIT ? TRANSLATION_SPEED_LIMIT : task().player.max_speed;
    }

    if (task().player.max_rot_acceleration > 1e-8) {
        capability.maxAngularAccel = task().player.max_rot_acceleration > TRANSLATION_ROTATE_ACC_LIMIT ? TRANSLATION_ROTATE_ACC_LIMIT : task().player.max_rot_acceleration;
        capability.maxAngularDec = capability.maxAngularAccel;
    }

    if (task().player.max_rot_speed > 1e-8) {
        capability.maxAngularSpeed = task().player.max_rot_speed;
    }

    if (WorldModel::Instance()->CurrentRefereeMsg() == "GameStop") {
        capability.maxSpeed = 140*10;
    }
    return capability;
}

CGeoPoint CGotoPositionV3::avoidPenaltyArea(const CVisionModule* pVision, const CGeoPoint &startPos, const CGeoPoint &targetPos, const double avoidLength, const int vecNumber) {
    CGeoPoint target = targetPos;
    const int goalieNum = TaskMediator::Instance()->goalie();
    const bool isGoalie = (vecNumber == goalieNum);

    if (!(playerFlag & PlayerStatus::NOT_AVOID_PENALTY) && !isGoalie) target = Utils::MakeInField(target, -avoidLength);

    bool isMeInOurPenaltyArea = Utils::InOurPenaltyArea(startPos, PARAM::Vehicle::V2::PLAYER_SIZE);
    bool isTargetInOurPenaltyArea = Utils::InOurPenaltyArea(target, PARAM::Vehicle::V2::PLAYER_SIZE);
    if (!(playerFlag & PlayerStatus::NOT_AVOID_PENALTY) && !isGoalie ) {	// 非自动放球状态下，非门将队员在禁区里面 : 离开禁区
        if (isMeInOurPenaltyArea) {//我在禁区
            target = Utils::MakeOutOfOurPenaltyArea(startPos, avoidLength * 1.5);
        }
        else if (isTargetInOurPenaltyArea) {//目标在禁区
                double extra_out_dist = avoidLength * 1.5;
                while (extra_out_dist < 100*10) {
                    target = Utils::MakeOutOfOurPenaltyArea(target, extra_out_dist);
                    bool checkOk = true;
                    for (int teammate = 0; teammate < PARAM::Field::MAX_PLAYER; teammate++) {
                        if (teammate != vecNumber) {
                            if (pVision->ourPlayer(teammate).Pos().dist(target) < avoidLength) {
                                checkOk = false;
                                break;
                            }
                        }
                    }
                    if (checkOk == true)
                        break;
                    extra_out_dist += avoidLength;
                }
        }
    }
     // 所有车都不能进对方禁区
    bool isMeInTheirPenaltyArea = Utils::InTheirPenaltyArea(startPos, avoidLength);
    bool isTargetInTheirPenaltyArea = Utils::InTheirPenaltyArea(target, avoidLength);
    if (!(playerFlag & PlayerStatus::NOT_AVOID_PENALTY)){      //非放球状态下
        if (isMeInTheirPenaltyArea == true) {
            target = Utils::MakeOutOfTheirPenaltyArea(startPos, avoidLength * 1.5);
        }
        //modified by Wang in 2018/4/3
        else if (isTargetInTheirPenaltyArea) {
            double extraOutDist = avoidLength * 1.5;
            while (extraOutDist < 100*10) {
                target = Utils::MakeOutOfTheirPenaltyArea(target, extraOutDist);
                bool checkOk = true;
                for (int teammate = 0; teammate < PARAM::Field::MAX_PLAYER; teammate++) {
                    if (teammate != vecNumber) {
                        if (pVision->ourPlayer(teammate).Pos().dist(target) < avoidLength) {
                            checkOk = false;
                            break;
                        }
                    }
                }
                if (checkOk == true)
                    break;
                extraOutDist += avoidLength;
            }
        }
    }
    return target;
}
