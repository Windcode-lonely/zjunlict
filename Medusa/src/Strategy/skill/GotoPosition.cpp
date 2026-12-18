
#include "GotoPosition.h"
#include <utils.h>
#include "skill/Factory.h"
#include <CommandFactory.h>
#include <VisionModule.h>
#include <RobotCapability.h>
#include <sstream>
#include <TaskMediator.h>
#include <ControlModel.h>
#include <robot_power.h>
#include <DribbleStatus.h>
#include "PlayInterface.h"
#include <GDebugEngine.h>
#include "DynamicsSafetySearch.h"
#include "CMmotion.h"
#include <fstream>
#include "parammanager.h"
#include "RobotSensor.h"
#include "ZJUmotion.h"
#include <QDateTime>
#include <fmt/format.h>
#include <iostream>
#include <string>
/************************************************************************/
/*                                                                      */
/************************************************************************/
namespace{
    // TestMove
    bool IsTestMove = false;
    ofstream outFile("move.txt");
    int tmp_flag = 0;
    int tmp_period = 0;
    float last_com_vx = 0,last_com_vy = 0, last_vision_vx=0, last_vision_vy = 0;
    float com_accX = 0,com_accY = 0,vision_accX = 0,vision_accY = 0;
    bool isSim = false;
    /// 调试开关
    bool DRAW_TARGET = false;
    bool DRAW_DEBUG_MSG = false;

    double MAX_DIST_NOT_STOP = 3000;
    double MIN_DIST_NOT_STOP = 600;

    /// 用于解决到点晃动的问题
    const double DIST_REACH_CRITICAL = 100;	// [unit : mm]
    bool useReverseVel = false;
    bool useSlowerDec = false;

    /// 底层运动控制参数 ： 默认增大平动的控制性能
    double MAX_TRANSLATION_SPEED = 4000;
    double MAX_TRANSLATION_ACC = 6000;
    double MAX_ROTATION_SPEED = 5;
    double MAX_ROTATION_ACC = 15;
    double MAX_TRANSLATION_DEC = 6500;

    double MAX_TRANSLATION_SPEED_NEW = 400*10;
    double MAX_TRANSLATION_ACC_NEW = 600*10;
    double MAX_TRANSLATION_DEC_NEW = 450*10;
    double MAX_ROTATION_SPEED_NEW = 5;
    double MAX_ROTATION_ACC_NEW = 15;

    const double TRANSLATION_ACC_LIMIT = 10000;
    double TRANSLATION_SPEED_LIMIT = 3500;
    double TRANSLATION_ROTATE_ACC_LIMIT = 200;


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

    bool TIME_DEBUG;
    double startTime[PARAM::ROBOTNUM];
    double realTime[PARAM::ROBOTNUM];
    double expectedTime[PARAM::ROBOTNUM];
    CGeoPoint targetPos[PARAM::ROBOTNUM];

    // 用于角度pid
    double ang_p;
    double ang_i;
    double ang_d;
    bool ang_pid_debug = false;
    bool USE_IMU;
    bool use_imu[PARAM::Field::MAX_PLAYER] = {};
    bool DIR_DEBUG;
    bool VISION_PID;
    bool rush_use_imu;
    bool USE_CHASSIS_SCURVE;
    double CHASSIS_SCURVE_PLANNER_DT;
    double CHASSIS_SCURVE_LATENCY;
    double CHASSIS_SCURVE_STOP_BUFFER;
}
using namespace PARAM::Vehicle::V2;

/// 构造函数 ： 参数初始化
CGotoPositionV2::CGotoPositionV2()
{
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    ZSS::ZParamManager::instance()->loadParam(DRAW_DEBUG_MSG,"CGotoPositionV2/Debug",false);
    ZSS::ZParamManager::instance()->loadParam(useReverseVel,"CGotoPositionV2/UseReverseVel",false);
    ZSS::ZParamManager::instance()->loadParam(useSlowerDec,"CGotoPositionV2/UseSlowerDec",false);
    ZSS::ZParamManager::instance()->loadParam(MAX_DIST_NOT_STOP,"CGotoPositionV2/MaxDistNotStop",60*10);
    ZSS::ZParamManager::instance()->loadParam(MIN_DIST_NOT_STOP,"CGotoPositionV2/MinDistNotStop",20*10);

    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_SPEED,"CGotoPositionV2/MNormalSpeed",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_ACC,"CGotoPositionV2/MNormalAcc",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_DEC,"CGotoPositionV2/MNormalDec",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_SPEED_BACK,"CGotoPositionV2/MBackSpeed",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_ACC_BACK,"CGotoPositionV2/MBackAcc",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_DEC_BACK,"CGotoPositionV2/MBackDec",450*10);

    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_SPEED_NEW,"CGotoPositionV2/MNormalSpeed_New",350*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_ACC_NEW,"CGotoPositionV2/MNormalAcc_New",450*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_DEC_NEW,"CGotoPositionV2/MNormalDec_New",450*10);
    if(isSim){
        ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_ACC_NEW,"CGotoPositionV2/MNormalAcc_Sim",450*10);
        ZSS::ZParamManager::instance()->loadParam(MAX_TRANSLATION_DEC_NEW,"CGotoPositionV2/MNormalDec_Sim",450*10);
    }
    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_SPEED_NEW,"CGotoPositionV2/RotationSpeed_New",15);
    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_ACC_NEW,"CGotoPositionV2/RotationAcc_New",50);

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
    ZSS::ZParamManager::instance()->loadParam(TIME_DEBUG, "CGotoPositionV2/TimeDebug",false);
    ZSS::ZParamManager::instance()->loadParam(TRANSLATION_SPEED_LIMIT,"CGotoPositionV2/NormalSpeedLimit",400*10); //下发速度最大限制，守门员、后卫除外
    ZSS::ZParamManager::instance()->loadParam(TRANSLATION_ROTATE_ACC_LIMIT,"CGotoPositionV2/RotateAccLimit",200); //下发角速度最大限制，守门员、后卫除外
    ZSS::ZParamManager::instance()->loadParam(USE_CHASSIS_SCURVE, "CGotoPositionV2/UseChassisSCurve", false);
    ZSS::ZParamManager::instance()->loadParam(CHASSIS_SCURVE_PLANNER_DT, "CGotoPositionV2/ChassisSCurvePlannerDt", 0.002);
    ZSS::ZParamManager::instance()->loadParam(CHASSIS_SCURVE_LATENCY, "CGotoPositionV2/ChassisSCurveLatency", 1.0 / PARAM::Vision::FRAME_RATE);
    ZSS::ZParamManager::instance()->loadParam(CHASSIS_SCURVE_STOP_BUFFER, "CGotoPositionV2/ChassisSCurveStopBuffer", 0.0);

    ZSS::ZParamManager::instance()->loadParam(rush_use_imu, "GetBall/rushUseIMU", false);
    ZSS::ZParamManager::instance()->loadParam(VISION_PID, "CGotoPositionV2/useAngPid", false);
    ZSS::ZParamManager::instance()->loadParam(ang_p, "CGotoPositionV2/angP", 4.5);//5
    ZSS::ZParamManager::instance()->loadParam(ang_i, "CGotoPositionV2/angI", 0.05);//0.05
    ZSS::ZParamManager::instance()->loadParam(ang_d, "CGotoPositionV2/angD", 9);//8
    ZSS::ZParamManager::instance()->loadParam(USE_IMU, "IMU/useIMU", true);
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        ZSS::ZParamManager::instance()->loadParam(use_imu[i], QString("IMU/use_imu%1").arg(i), false);
    }
    ZSS::ZParamManager::instance()->loadParam(DIR_DEBUG, "CGotoPositionV2/DirDebug", false);
    ang_pid.set_param(ang_p, ang_i, ang_d, -MAX_ROTATION_SPEED, MAX_ROTATION_SPEED);
}

/// 输出流 ： 参数显示
void CGotoPositionV2::toStream(std::ostream& os) const
{
    os << "Going to " << task().player.pos<<" angle:"<<task().player.angle;
}

/// 规划入口
void CGotoPositionV2::plan(const CVisionModule* pVision)
{
    return ;
}

/// 执行接口
CPlayerCommand* CGotoPositionV2::execute(const CVisionModule* pVision)
{
    /************************************************************************/
    /* 任务参数解析                                                         */
    /************************************************************************/
    const int vecNumber = task().executor;
    if(!RobotSensor::Instance()->IsIMUAvailable(vecNumber)){
        USE_IMU = false;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,400+task().executor*100),QString("ID:%1 IMU not available!!!!!!!!!!!!!!!!!!!!").arg(task().executor).toLatin1(),COLOR_GREEN);
    }
    const PlayerVisionT& self = pVision->ourPlayer(vecNumber);
    const CGeoPoint& vecPos = self.Pos();							// 小车的位置
    // if(self.Vel().mod() < 1) {
    //     int dy = 200;
    //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,2500-vecNumber*dy), QString("ID:%1 vel is zero!!!!!").arg(vecNumber).toLatin1(),COLOR_GREEN);
    // }
    CGeoPoint target = task().player.pos;							// 目标的位置
    playerFlag = task().player.flag;
    const bool needBreakRotate = (playerFlag & PlayerStatus::BREAK_THROUGH);
    nonZeroMode mode =  FAST;
    // nonZeroMode mode = ACCURATE;
    const bool isBack = TaskMediator::Instance()->isBack(vecNumber);
    const bool isGoalie = TaskMediator::Instance()->isGoalie(vecNumber);

    const bool avoidBallCircle = (WorldModel::Instance()->CurrentRefereeMsg() == "GameStop") || (playerFlag & PlayerStatus::AVOID_STOP_BALL_CIRCLE);
    /************************************************************************/
    /* 修正非法目标点输入                                                   */
    /************************************************************************/
    target = Utils::MakeInField(target, -800);
    if (isnan(target.x()) || isnan(target.y())) {
        target = self.Pos();
        cout << "Target Pos is NaN, vecNumber is : " << vecNumber << endl;
    }
    double arrivedDist = self.Vel().mod() * 0.12*10 + 0.1*10;

    //如果是后卫且距离禁区比较远，需要打开DSS避障，防止刚匹配的后卫发生碰撞
    //在禁区边的后卫允许撞车，否则容易被进球!!!
    if(isBack && !Utils::InOurPenaltyArea(vecPos, 40*10)) {
        playerFlag |= PlayerStatus::ALLOW_DSS;
    }

    double avoidLength = PARAM::Vehicle::V2::PLAYER_SIZE;
    double avoidTheirLength = avoidLength;
    if ((playerFlag & PlayerStatus::FREE_KICK)
        || WorldModel::Instance()->CurrentRefereeMsg() == "OurIndirectKick"
        || WorldModel::Instance()->CurrentRefereeMsg() == "GameStop") {
        avoidTheirLength += 30.0*10;
    }

    bool ignoreNotStop = false;
    target = avoidOurPenaltyArea(pVision, vecPos, target, avoidLength, vecNumber);
    target = avoidTheirPenaltyArea(pVision, vecPos, target, avoidTheirLength, vecNumber);
    // 记录当前的规划执行目标点
    if(task().player.vel.mod() > 1e-8) {
        GDebugEngine::Instance()->gui_debug_line(target, target + task().player.vel / 10, COLOR_WHITE);
    }
    /************************************************************************/
    /* 确定运动性能参数 确定只使用OmniAuto配置标签中的参数                       */
    /************************************************************************/
    /// 判断怎么走
    CCommandFactory* pCmdFactory = CmdFactory::Instance();					// 指向CommandFactoryV2的指针
    PlayerCapabilityT capability = setCapability(pVision);

    if(avoidBallCircle && !TaskMediator::Instance()->isBack(vecNumber)) {
        double buffer = PARAM::Vehicle::V2::PLAYER_SIZE;
        CGeoPoint ballPos = pVision->ball().Pos();
        target = Utils::MakeOutOfCircle(ballPos, stopBallAvoidDist, target, buffer);
        if(self.Pos().dist(ballPos) < stopBallAvoidDist + buffer){
            target = Utils::MakeOutOfCircle(self.Pos(), stopBallAvoidDist, target, buffer);
            capability.maxSpeed = 800;
        }
    }
    const CVector player2target = target - vecPos;
    const double dist = player2target.mod();
    const bool dribble = playerFlag & PlayerStatus::DRIBBLING;
    unsigned char dribblePower = 0;

    /************************************************************************/
    /* 确定初末状态 结合 选取的控制方式生成运动指令                  */
    /************************************************************************/
    /// 设定目标状态
    ///
    // bool use_dir = task().player.use_dir;
    bool use_dir = playerFlag & PlayerStatus::USE_DIR;
    bool use_ang_pid = VISION_PID && use_dir;//if (we use angle pid with vision info) and (get the usedir flag from above)
    // bool use_imu_flag = USE_IMU && use_imu[vecNumber] && use_dir;//if (we use imu) and (this car has a good imu) and (get the usedir flag from above)
    // bool use_imu_flag = USE_IMU && use_imu[vecNumber];
    bool isNew = ZSS::ZParamManager::instance()->value(QString::fromStdString(fmt::format("CommType/{:02d}_New?",vecNumber)), false).toBool();
    bool use_imu_flag = isNew;
    // GDebugEngine::Instance()->gui_debug_msg(vecPos+CVector(0,200), QString("use_dir:%1, USE_IMU:%2, use_imu[vecNumber]:%3").arg(use_dir).arg(USE_IMU).arg(use_imu[vecNumber]).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(vecPos, QString("use_dir:%1, use_ang_pid:%2, use_imu:%3").arg(use_dir).arg(use_ang_pid).arg(use_imu_flag).toLatin1());
    if(DIR_DEBUG){
        GDebugEngine::Instance()->gui_debug_arc(vecPos, 70, 0, 360, use_imu_flag ? COLOR_RED : use_ang_pid ? COLOR_CYAN : COLOR_WHITE);
    }

    PlayerPoseT final;
    final.SetPos(target);
    final.SetDir((playerFlag & (PlayerStatus::TURN_AROUND_FRONT)) ? self.Dir() : task().player.angle);
    if(needBreakRotate) {
        auto res = ZSkillUtils::instance()->holdBallDir(pVision, vecNumber, task().player.angle);
        double dir = res ? res.value() : task().player.angle;
        GDebugEngine::Instance()->gui_debug_line(vecPos,vecPos+Utils::Polar2Vector(300,dir),0);
        if(dir < 1e4){
            final.SetDir(dir);
            use_imu_flag = false;
        }
    }
    if((playerFlag&PlayerStatus::RUSH) && rush_use_imu && use_imu_flag) use_imu_flag = true;
    if((playerFlag&PlayerStatus::RUSH) && abs(Utils::Normalize(self.Dir() - final.Dir())) < PARAM::Math::PI/180 *5) {
        //GET BALL RUSH 状态先转动再加速
        // use_imu_flag = false;
        GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(100,-100), QString("rushrushrush").toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(100,-200), QString("final velocity: %1").arg(task().player.vel.mod()).toLatin1());
    }
    final.SetVel(task().player.vel);
    final.SetRotVel(task().player.rotvel);
    if(DRAW_TARGET){
        GDebugEngine::Instance()->gui_debug_x(target, TASK_TARGET_COLOR);
        GDebugEngine::Instance()->gui_debug_line(self.Pos(), target, TASK_TARGET_COLOR);
        GDebugEngine::Instance()->gui_debug_line(final.Pos(), final.Pos() + Utils::Polar2Vector(200, final.Dir()), 10, 255255);
        GDebugEngine::Instance()->gui_debug_line(self.Pos(), self.Pos() + Utils::Polar2Vector(200, final.Dir()), 10, 255255);
    }
    /// 调用控制方法
    CControlModel control;
    double usedtime = target.dist(self.Pos()) / capability.maxSpeed / 1.414;	// 单位：秒

    /// 进行轨迹生成并记录理想执行时间
    // New cars can delegate translational velocity ramping to robot.cpp's
    // jerk-limited S-curve planner. Parameters are read every frame so zss.ini
    // or the GUI panel can tune software prediction and hardware command limits
    // without reconstructing this task object.
    // const bool useChassisSCurve = ZSS::ZParamManager::instance()->value("CGotoPositionV2/UseChassisSCurve", QVariant(USE_CHASSIS_SCURVE)).toBool()
    //     && isNew && !isSim;
    const bool useChassisSCurve = false; //add by jq used for test, will open after test
    const double chassisAcc = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalAcc_New", QVariant(MAX_TRANSLATION_ACC_NEW)).toDouble();
    const double chassisDec = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalDec_New", QVariant(MAX_TRANSLATION_DEC_NEW)).toDouble();
    const double chassisJerk = ZSS::ZParamManager::instance()->value("CGotoPositionV2/JerkLimit", QVariant(1000*1000)).toDouble();
    const double chassisPlannerDt = ZSS::ZParamManager::instance()->value("CGotoPositionV2/ChassisSCurvePlannerDt", QVariant(CHASSIS_SCURVE_PLANNER_DT)).toDouble();
    const double chassisLatency = ZSS::ZParamManager::instance()->value("CGotoPositionV2/ChassisSCurveLatency", QVariant(CHASSIS_SCURVE_LATENCY)).toDouble();
    const double chassisStopBuffer = ZSS::ZParamManager::instance()->value("CGotoPositionV2/ChassisSCurveStopBuffer", QVariant(CHASSIS_SCURVE_STOP_BUFFER)).toDouble();

    if (useChassisSCurve) {
        // Give the chassis a step velocity target; Medusa only decides when to
        // switch from full-speed target to final target velocity.
        control.makeChassisSCurveTrajectory(self, final, capability,
                                            chassisAcc, chassisDec, chassisJerk,
                                            chassisAcc, chassisDec, chassisJerk,
                                            chassisPlannerDt,
                                            chassisLatency,
                                            chassisStopBuffer,
                                            use_imu_flag,
                                            false);
    } else {
        control.makeCmTrajectory(self, final, capability, mode, use_imu_flag, false);					// CMU 非零速到点
    }
    // if (useReverseVel && dist <= DIST_REACH_CRITICAL && !(playerFlag&PlayerStatus::RUSH)) {
    //     PlayerVisionT newme = self;
    //     newme.SetVel(self.Vel().rotate(PARAM::Math::PI));
    //     control.makeCmTrajectory(newme, final, capability, mode, use_imu_flag);					// CMU 非零速到点
    
    // }
    // static bool checkVel[16];
    // if(dist > 500)checkVel[vecNumber] = false;
    // if (!checkVel[vecNumber] && dist <= 500 && !(playerFlag&PlayerStatus::RUSH)) {
    //     PlayerVisionT newme = self;
    //     newme.SetVel(self.RawVel());
    //     control.makeCmTrajectory(newme, final, capability, mode, use_imu_flag);					// CMU 非零速到点
    //     checkVel[vecNumber] = true;
    // }

    // bool decSlower = target.dist(self.Pos()) < 500 ? true : false; //快到点时减小加速度，以确保朝向闭环
    // if (useSlowerDec && decSlower){
    //     PlayerCapabilityT slowCapability = capability;
    //     slowCapability.maxAccel = capability.maxAccel * 0.5;
    //     slowCapability.maxDec = capability.maxDec * 0.5;
    //     control.makeCmTrajectory(self, final, capability, mode, use_imu_flag);					// CMU 非零速到点
    // }

    usedtime = useChassisSCurve
        ? predictedTimeChassisSCurve(self, final.Pos(), final.Vel(), capability,
                                     chassisAcc, chassisDec, chassisJerk,
                                     chassisAcc, chassisDec, chassisJerk,
                                     chassisPlannerDt, chassisLatency, chassisStopBuffer)
        : predictedTime(self, final.Pos(), final.Vel());

    if(TIME_DEBUG){
        if(final.Pos().dist(targetPos[vecNumber])>90){
            targetPos[vecNumber] = final.Pos();
            expectedTime[vecNumber] = usedtime;
            QDateTime UTC(QDateTime::currentDateTimeUtc());
            startTime[vecNumber] = UTC.toMSecsSinceEpoch();
            realTime[vecNumber] = 0;
        }
        else if(self.Pos().dist(targetPos[vecNumber])>90){
            QDateTime UTC(QDateTime::currentDateTimeUtc());
            realTime[vecNumber] = (UTC.toMSecsSinceEpoch() - startTime[vecNumber])/1000.0;
        }
        GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(100,0),QString("uT: %1, eT: %2, bias: %3").arg(realTime[vecNumber],3).arg(expectedTime[vecNumber],3).arg(expectedTime[vecNumber]-realTime[vecNumber],3).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(100,100),QString("eTotal: %1, eNow: %2").arg(realTime[vecNumber]+usedtime,3).arg(usedtime,3).toLatin1());
    }

    CVector globalVel = control.getNextStep().Vel();

//    CZJUmotion planner;
//    planner.goto_point(self, final, capability, use_dir, usedtime);
//    globalVel = planner.nextPose.Vel();
    /************************************************************************/
    /* 调用动态避障模块（DSS），对轨迹生成模块运动指令进行避碰检查	*/
    /************************************************************************/
    // 获取轨迹生成模块在全局坐标系中的速度指令
    int priority = 0;
    if (playerFlag & PlayerStatus::ALLOW_DSS) {

        CVector tempVel = DynamicSafetySearch::Instance()->SafetySearch(vecNumber, globalVel, pVision, priority, target, task().player.flag, usedtime, task().player.max_acceleration);
        if (WorldModel::Instance()->CurrentRefereeMsg() == "GameStop" && tempVel.mod() > 140*10) { // 不加这个在stop的时候车可能会冲出去
        }
        else {
//            GDebugEngine::Instance()->gui_debug_msg(self.Pos(), QString("%1").arg(task().player.max_acceleration).toLatin1(),COLOR_BLUE);
            if(DRAW_DEBUG_MSG) {
                GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(1000, 800), QString("orgCalcuVel: (%1, %2)").arg(globalVel.x()).arg(globalVel.y()).toLatin1());
                GDebugEngine::Instance()->gui_debug_line(self.Pos(),self.Pos() +globalVel,COLOR_RED);
                GDebugEngine::Instance()->gui_debug_msg(self.Pos()+globalVel,"GlbVel",COLOR_RED);
                GDebugEngine::Instance()->gui_debug_line(self.Pos(),self.Pos() +tempVel,COLOR_GREEN);
                GDebugEngine::Instance()->gui_debug_msg(self.Pos()+tempVel,"DSSVel",COLOR_GREEN);
            }
            globalVel = tempVel;
        }
    }

    /************************************************************************/
    /* 处理最后的指令                                                       */
    /************************************************************************/
    // 靠近系数调整，用于解决到点晃动的问题 [7/2/2011 cliffyin]
    double alpha = 1.0;
    // In chassis S-curve mode, applying alpha would reintroduce an upper-layer
    // velocity ramp and make the braking decision inconsistent with robot.cpp.
    double decayRatio = 0.5;
    if (!useChassisSCurve && dist <= DIST_REACH_CRITICAL && !(playerFlag&PlayerStatus::RUSH)) {
        // alpha *= (dist / DIST_REACH_CRITICAL) * (dist / DIST_REACH_CRITICAL) * (dist / DIST_REACH_CRITICAL);  //modified by lhc 2024.4.19  used to be sqrt(dist / DIST_REACH_CRITICAL)
        if(dist >= (DIST_REACH_CRITICAL * decayRatio)) alpha = dist / DIST_REACH_CRITICAL; // 同样，新车在上述衰减下会有静差 mly, 6.21
        else if(dist <= DIST_REACH_CRITICAL * decayRatio * 0.1) alpha = 0.0; 
        else alpha = decayRatio;
    }

    CVector localVel = (globalVel*alpha).rotate(-self.Dir());		// 车自己坐标系里面的速度
    if((playerFlag&PlayerStatus::RUSH) && abs(Utils::Normalize(self.Dir() - final.Dir())) > PARAM::Math::PI/180 *20) {
        CGeoLine finalLine = CGeoLine(final.Pos(), final.Pos()+(-CVector(cos(final.Dir()), sin(final.Dir()))*100));
        CVector RushPay = finalLine.projection(self.Pos()) - self.Pos();
        RushPay = RushPay.mod() > 100 ? RushPay.unit()*100: RushPay;
        //GET BALL RUSH 状态先转动再加速
//        localVel = localVel + RushPay.rotate(-self.Dir());
        localVel = localVel*0.95;
        GDebugEngine::Instance()->gui_debug_line(self.Pos(), self.Pos()+RushPay, 5);
        GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(100,0), QString("slowdown").toLatin1());
    }
    double rotVel;// 旋转速度
    if (use_ang_pid && abs(Utils::Normalize(self.Dir() - final.Dir())) > PARAM::Math::PI/180 *10) {
        rotVel = ang_pid.control(Utils::Normalize(final.Dir() - self.Dir()));
    }
    else {
        rotVel = control.getNextStep().RotVel();	
        if ((fabs(Utils::Normalize(final.Dir() - self.RawDir())) <= PARAM::Math::PI * 10 / 180) && !isGoalie) {
            //用前者会小幅抖动，用后三句会很稳
            rotVel /= 2;
        }
    }
    // static CGeoPoint lastPos[PARAM::ROBOTNUM];
    // static bool _init = true;
    // if(_init){
    //         for(int j = 0; j < PARAM::ROBOTNUM; j++){
    //             lastPos[j] = CGeoPoint(0,0);
    //         }
    //     _init = false;
    // }
    // CVector compVel;
    // // rotVel = 8;
    // // localVel = CVector(5000,0);

    // double w = self.RawRotVel();
    // static double theta_last = 0;
    // // static double comp_last = w/PARAM::Vision::FRAME_RATE/2;
    // double theta = theta_last + w/PARAM::Vision::FRAME_RATE;
    // theta = self.Dir();//-(target-self.Pos()).dir();
    // double comp = theta + w/PARAM::Vision::FRAME_RATE/2; 
    // // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -2000), QString("theta_last: %1").arg(theta_last).toLatin1(),COLOR_YELLOW);
    // // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -2200), QString("theta: %1").arg(theta).toLatin1(),COLOR_YELLOW);
    // // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -2400), QString("comp_last: %1").arg(comp_last).toLatin1(),COLOR_YELLOW);
    // // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -2400), QString("comp: %1").arg(comp).toLatin1(),COLOR_YELLOW);

    bool isLeader = TaskMediator::Instance()->isLeader(vecNumber);
    // isLeader = true;
    if(isLeader)GDebugEngine::Instance()->gui_debug_line(self.Pos(),self.Pos() +localVel.rotate(self.Dir()),COLOR_YELLOW);
    // // if(isLeader)GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(0, 200), QString("rawRotVel: %1").arg(self.RawRotVel()).toLatin1(),COLOR_YELLOW);
    // CVector realVel = (self.Pos() - lastPos[vecNumber])*PARAM::Vision::FRAME_RATE;
    if(isLeader)GDebugEngine::Instance()->gui_debug_line(self.Pos(),self.Pos()+self.RawVel(),COLOR_PURPLE);
    
    // double velDirDiff = Utils::Normalize(localVel.rotate(-self.RawRotVel()/PARAM::Vision::FRAME_RATE/2).rotate(self.Dir()).dir() - realVel.dir());
    // // if(isLeader)GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(0, 400), QString("dirdiff: %1").arg(velDirDiff).toLatin1(),COLOR_YELLOW);
    // if(abs(Utils::Normalize(realVel.dir() - localVel.rotate(self.Dir()).dir()))+abs(velDirDiff) >= PARAM::Math::PI){
    //     velDirDiff = std::copysign(PARAM::Math::PI - abs(velDirDiff), velDirDiff);
    // }
    // bool isnear = false;
    // if(dist<=500) isnear = true;
    // // compVel = localVel.rotate((-/*self.RawRotVel()*/rotVel/PARAM::Vision::FRAME_RATE/2 /*+ velDirDiff/2*/));
    // compVel = localVel.rotate(-comp);
    // if(isnear || USE_IMU)compVel = localVel;
    // compVel = localVel;
    // // if(isLeader)GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(0, 500), QString("compvel: %1,%2").arg(compVel.x()).arg(compVel.y()).toLatin1(),COLOR_YELLOW);
    // // if(isLeader)GDebugEngine::Instance()->gui_debug_line(self.Pos(),self.Pos() +localVel.rotate(-self.RawRotVel()/PARAM::Vision::FRAME_RATE/2).rotate(self.Dir()),COLOR_BLUE);
    // // if(isLeader)GDebugEngine::Instance()->gui_debug_line(self.Pos(),self.Pos() +compVel.rotate(self.Dir()),COLOR_GREEN);
    // // 精确地讲，不应该用目标角速度去补偿，但是因为除了角速度外仍然需要补偿，所以干脆以现在朝向差，即目标角速度，去补偿
    // lastPos[vecNumber] = self.Pos();
    // theta_last = theta;
    // // comp_last = comp;

    bool writeFile = false;
    CVector target_dir = (target - self.RawPos());
    double target_angle_l = target_dir.dir();
    if(writeFile){
        if(isSim){
            std::ofstream outFile("go2pos_vel_sim", std::ios::out | std::ios::app); 
            QDateTime UTC(QDateTime::currentDateTimeUtc());
            long long int nowTime = UTC.toMSecsSinceEpoch();
            CVector lastCom = VisionModule::Instance()->previousLocalCommand(task().executor,1);
            CVector realVel = pVision->ourPlayer(vecNumber).RawVel();
           
            double comX = lastCom*target_dir.unit();
            double realX = realVel*target_dir.unit();
            outFile << nowTime << std::endl;
            outFile << comX << " " << realX << std::endl;
            double comY = lastCom*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            double realY = realVel*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            outFile << comY << " " << realY << std::endl;
            outFile << comY << " " << realY << std::endl;
            CVector dist = target - pVision->ourPlayer(vecNumber).RawPos();
            double distX = dist*target_dir.unit();
            double distY = dist*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            outFile << distX << " " << distY << std::endl;
            outFile.close();
        }else{
            std::ofstream outFile("go2Pos_vel_real", std::ios::out | std::ios::app); // 追加模式
            QDateTime UTC(QDateTime::currentDateTimeUtc());
            long long int nowTime = UTC.toMSecsSinceEpoch();
            CVector lastCom = VisionModule::Instance()->previousLocalCommand(task().executor,1);
            CVector realVel = pVision->ourPlayer(vecNumber).Vel().rotate(-self.Dir());
            CVector realVelRaw = pVision->ourPlayer(vecNumber).RawVel().rotate(-self.Dir());
            double comX = lastCom.x();
            double realX = realVel.x();
            double realRawX = realVelRaw.x();
            //  GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(0,-500),QString("ComVelX: %1, RealVelX: %2,RealVelRawX: %3").arg(comX).arg(realX).arg(realRawX).toLatin1());
            outFile << nowTime << std::endl;
            outFile << comX << " " << realRawX << std::endl;
            double comY = lastCom.y();
            double realY = realVel.y();
            double realRawY = realVelRaw.y();
            outFile << comY << " " << realRawY << std::endl;
            CVector dist = target - pVision->ourPlayer(vecNumber).RawPos();
            double distX = dist*target_dir.unit();
            double distY = dist*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            outFile << distX << " " << distY << std::endl;
            double comDir = Utils::Normalize(task().player.angle + pVision->ourPlayer(vecNumber).ImuDirBias());
            double Dir = Utils::Normalize(pVision->ourPlayer(vecNumber).Dir());
            outFile << comDir << " " << Dir << std::endl;
            outFile.close();
        }
    }

    // if(DRAW_DEBUG_MSG) {
    //     // GDebugEngine::Instance()->gui_debug_msg(self.Pos() + CVector(-1000, 20*10), QString("finalVel: (%1, %2)").arg(globalVel.x()).arg(globalVel.y()).toLatin1());
    //     // GDebugEngine::Instance()->gui_debug_msg(self.Pos() + CVector(-1000, 40*10), QString("deltaVel: %1").arg(globalVel.mod() - self.Vel().mod()).toLatin1());
    //     // GDebugEngine::Instance()->gui_debug_msg(self.Pos() + CVector(-1000, 60*10), QString("acc: %1").arg(capability.maxAccel).toLatin1());
    //     CVector org_v_local = self.Vel().rotate(-self.Dir());
    //     GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(-1000, 1100), QString("org VelL: (%1, %2)  %3, rotv:%4").arg(org_v_local.x()).arg(org_v_local.y()).arg(org_v_local.mod()).arg(self.RotVel()).toLatin1());
    //     GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(-1000, 1000), QString("org VelG: (%1, %2)  %3, ang:%4").arg(self.Vel().x()).arg(self.Vel().y()).arg(self.Vel().mod()).arg(self.Dir()).toLatin1());
    //     GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(-1000, 900), QString("T Vel: (%1, %2) dir: %3 rolv: %4").arg(task().player.vel.x()).arg(task().player.vel.y()).arg(final.Dir()).arg(task().player.rotvel).toLatin1());
    //     GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(-1000, 800), QString("T Pos: (%1, %2)").arg(target.x()).arg(target.y()).toLatin1());
    //     GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(-1000, 700), QString("next velL: (%1, %2)  %3").arg(localVel.x()).arg(localVel.y()).arg(localVel.mod()).toLatin1());
    //     GDebugEngine::Instance()->gui_debug_msg(self.Pos()+ CVector(-1000, 600), QString("next velG: (%1, %2)  %3, rotv:%4").arg(globalVel.x()).arg(globalVel.y()).arg(globalVel.mod()).arg(rotVel).toLatin1());
    // }
    // 控球
    unsigned char set_power = DribbleStatus::Instance()->getDribbleCommand(vecNumber);

    if (set_power > 0) {
        dribblePower = set_power;
    }
    else {
        dribblePower = DRIBBLE_DISABLED;
    }

    // if (dribble) {
    //     dribblePower = DRIBBLE_NORAML;
    // }
    
//    // TestMove
//    if (IsTestMove)
//    {
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-200),QString("tsk.p.max:%1").arg(task().player.max_acceleration).toLatin1(),COLOR_RED);

//        if (task().player.pos.dist(CGeoPoint(-1000,1000)) < 10)
//        {
//            outFile << "reset!!!!!!!!!!!!!!!!!!!" << endl;
//        }

//        outFile << "player: " << vecNumber << endl;
//        outFile << "task().player.max_acceleration: " << task().player.max_acceleration << endl;
//        com_accX = (localVel.x() - last_com_vx) , com_accY = (localVel.y() - last_com_vy);
//        vision_accX = (self.VelX() - last_vision_vx), vision_accY = (self.VelY() - last_vision_vy);

//        outFile << "real_dir:" << self.Dir() << ", target_dir:" << task().player.angle <<", com_vx:"<< localVel.x() << ", com_vy:" << localVel.y()<< ", vision_vx:" << self.VelX() << ", vision_vy:" << self.VelY() << ", com_accX:"<< com_accX<<", com_accY:"<< com_accY<<", vision_accX:"<<vision_accX<<", vision_accY:"<<vision_accY<< endl;
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,200),QString("vision_vel_x: %1").arg(self.VelX()).toLatin1(),COLOR_RED);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,400),QString("vision_vel_y: %1").arg(self.VelY()).toLatin1(),COLOR_RED);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,600),QString("com_vel_x: %1").arg(localVel.x()).toLatin1(),COLOR_RED);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,800),QString("com_vel_y: %1").arg(localVel.y()).toLatin1(),COLOR_RED);
//        last_com_vx = localVel.x(), last_com_vy = localVel.y();
//        last_vision_vx = self.VelX() , last_vision_vy = self.VelY();
//        outFile << "-------------------" << endl;
//    }
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), QString("%1, %2").arg(task().player.use_dir).arg(task().player.use_dir).toLatin1(),COLOR_BLUE);
    use_imu_flag =true;
    double commandangle = use_imu_flag? Utils::Normalize(task().player.angle + pVision->ourPlayer(vecNumber).ImuDirBias()) : rotVel;
    // GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(0, -100), QString("cmd angle: %1").arg(commandangle).toLatin1(), COLOR_ORANGE);
    // GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(0, -200), QString("player angle: %1").arg(Utils::Normalize(task().player.angle)).toLatin1(), COLOR_ORANGE);
    // GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(0, -300), QString("imu bias: %1").arg(pVision->ourPlayer(vecNumber).ImuDirBias()).toLatin1(), COLOR_ORANGE);
    /// 生成并返回控制指令
    CVector globalAcc = control.getNextStep().Acc();
    CVector localAcc = globalAcc.rotate(-self.Dir());
//    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNumber, locmmcalVel.x(), localVel.y(), rotVel, dribblePower));
    //    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNumber, 0, 0, rotVel, dribblePower));
    if(vecNumber == 11) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1800, -4700), QString("vx:%1, vy%2").arg(localVel.x()).arg(localVel.y()).toLatin1(), COLOR_ORANGE);
        return pCmdFactory->newCommand(CPlayerSpeedV2(vecNumber,
                                                      localVel.x(),
                                                      localVel.y(),
                                                      commandangle/*Utils::Normalize(2 - task().player.dirBias)*/,
                                                      use_imu_flag,
                                                      dribblePower,
                                                      0, NULL, NULL, NULL, false,
                                                      localAcc.x(),
                                                      localAcc.y()));
        // return pCmdFactory->newCommand(CPlayerSpeedV2(vecNumber,
        //                                                 0,
        //                                                 -1000,
        //                                                 0/*Utils::Normalize(2 - task().player.dirBias)*/,
        //                                                 false,
        //                                                 dribblePower));
}

PlayerCapabilityT CGotoPositionV2::setCapability(const CVisionModule *pVision) {
    const int vecNumber = task().executor;
    const bool isGoalie = (vecNumber == TaskMediator::Instance()->goalie());
    const bool isBack = TaskMediator::Instance()->isBack(vecNumber);

    const int playerFlag = task().player.flag;
    PlayerCapabilityT capability;

    bool isNew = ZSS::ZParamManager::instance()->value(QString::fromStdString(fmt::format("CommType/{:02d}_New?",vecNumber)), false).toBool();

    // Traslation 确定平动运动参数
    if (isNew){
        capability.maxSpeed = MAX_TRANSLATION_SPEED_NEW;
        capability.maxAccel = MAX_TRANSLATION_ACC_NEW;
        capability.maxDec = MAX_TRANSLATION_DEC_NEW;
        // Rotation 确定转动运动参数
        capability.maxAngularSpeed = MAX_ROTATION_SPEED_NEW;
        capability.maxAngularAccel = MAX_ROTATION_ACC_NEW;
        capability.maxAngularDec = MAX_ROTATION_ACC_NEW;
    }
    else if (vecNumber == TaskMediator::Instance()->goalie()) {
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
        // Rotation	  确定转动运动参数cmm
        capability.maxAngularSpeed = MAX_ROTATION_SPEED;
        capability.maxAngularAccel = MAX_ROTATION_ACC;
        capability.maxAngularDec = MAX_ROTATION_ACC;
    }



    if (task().player.max_acceleration > 1e-8) {
        capability.maxAccel = task().player.max_acceleration > TRANSLATION_ACC_LIMIT ? TRANSLATION_ACC_LIMIT : task().player.max_acceleration;
        if(isGoalie || isBack)
            capability.maxAccel = task().player.max_acceleration;
        if(task().player.max_deceleration > 1e-8){
            capability.maxDec = task().player.max_deceleration;
        }
        else{
            capability.maxDec = capability.maxAccel;
        }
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

CGeoPoint CGotoPositionV2::avoidOurPenaltyArea(const CVisionModule* pVision, const CGeoPoint &startPos, const CGeoPoint &targetPos, const double avoidLength, const int vecNumber) {
    CGeoPoint target = targetPos;
    const int goalieNum = TaskMediator::Instance()->goalie();
    const bool isGoalie = (vecNumber == goalieNum);

    if (!(playerFlag & PlayerStatus::NOT_AVOID_PENALTY) && !isGoalie) target = Utils::MakeInField(target, -2*avoidLength);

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
    return target;
}
CGeoPoint CGotoPositionV2::avoidTheirPenaltyArea(const CVisionModule* pVision, const CGeoPoint &startPos, const CGeoPoint &targetPos, const double avoidLength, const int vecNumber) {
    CGeoPoint target = targetPos;
    const int goalieNum = TaskMediator::Instance()->goalie();
    const bool isGoalie = (vecNumber == goalieNum);

    if (!(playerFlag & PlayerStatus::NOT_AVOID_PENALTY) && !isGoalie) target = Utils::MakeInField(target, -2*avoidLength);

    // 所有车都不能进对方禁区
    double alpha = 2.0; // fix the bug that robot stuck at the edge of the penalty area by yz 2024.5.13
    bool isMeInTheirPenaltyArea = Utils::InTheirPenaltyArea(startPos, avoidLength);
    bool isTargetInTheirPenaltyArea = Utils::InTheirPenaltyArea(target, avoidLength);
    if (!(playerFlag & PlayerStatus::NOT_AVOID_PENALTY)){      //非放球状态下
        if (isMeInTheirPenaltyArea == true) {
            target = Utils::MakeOutOfTheirPenaltyArea(startPos, avoidLength*alpha);
        }
        //modified by Wang in 2018/4/3
        else if (isTargetInTheirPenaltyArea) {
            double extraOutDist = avoidLength;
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