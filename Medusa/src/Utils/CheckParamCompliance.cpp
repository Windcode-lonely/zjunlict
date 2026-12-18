#include "CheckParamCompliance.h"
#include "parammanager.h"
#include "GDebugEngine.h"

CParamCompliance::CParamCompliance()
{
    addCheck("Alert/ConnectToGC", false);
    addCheck("Alert/IsSimulation", false);
    addCheck("Alert/SaveCommand", false);
    addCheck("Alert/SaveRecMsg", false);
    addCheck("Alert/SendWifiEvenly", false);
    addCheck("Alert/ShowPassLines", false);
    addCheck("Alert/ShowPassPoints", false);
    addCheck("Alert/ShowRefMsg", true);
    addCheck("Alert/ShowRunPos", false);
    addCheck("Alert/USE_LEVEL_OF_KICK", true);
    addCheck("Alert/USE_PID_TEST", false);
    addCheck("Alert/UseVisionFrared", false);
    addCheck("Alert/local_referee", true);
    addCheck("Alert/z_remoteADebugger", true);
    addCheck("AlertFusion/DealBallDebug", false);
    addCheck("CGotoPositionV2/Debug", false);
    addCheck("CGotoPositionV2/DirDebug", false);
    // Chassis S-curve parameters must be registered here so the compliance
    // checker keeps them in zss.ini / the runtime parameter panel. They are
    // used both by Medusa-side prediction and by CommandInterface protobuf
    // forwarding toward the hardware.
    addCheck("CGotoPositionV2/PRM_DEBUG", false);
    addCheck("CGotoPositionV2/PRM_ENABLE", false);
    addCheck("CGotoPositionV2/TimeDebug", false);
    addCheck("CGotoPositionV2/UseChassisSCurve", false);
    addCheck("CGotoPositionV2/UseReverseVel", false);
    addCheck("CGotoPositionV2/UseSlowerDec", false);
    addCheck("CGotoPositionV2/drawRrtTree", false);
    addCheck("CGotoPositionV2/force_DIR_PID", true);
    addCheck("CGotoPositionV2/testPID", false);
    addCheck("CGotoPositionV2/useAngPid", false);
    addCheck("CGotoPositionV2/velRatio", true);
    addCheck("CSmoothGoto/Debug", true);
    addCheck("CUDA/ShowResultInfo", false);
    addCheck("CircleMotion/Debug", false);
    addCheck("CircleMotion/DebugBackShift", true);
    addCheck("CircleMotion/DebugMsg", true);
    addCheck("CircleMotion/DebugPlot", true);
    addCheck("CircleMotion/DebugState", true);
    addCheck("CircleMotion/use_expert_pid", true);
    // addCheck("CommType/00_New%3F", true);
    // addCheck("CommType/01_New%3F", true);
    // addCheck("CommType/02_New%3F", true);
    // addCheck("CommType/03_New%3F", true);
    // addCheck("CommType/04_New%3F", true);
    // addCheck("CommType/05_New%3F", true);
    // addCheck("CommType/06_New%3F", true);
    // addCheck("CommType/07_New%3F", true);
    // addCheck("CommType/08_New%3F", true);
    // addCheck("CommType/09_New%3F", true);
    // addCheck("CommType/10_New%3F", true);
    // addCheck("CommType/11_New%3F", true);
    // addCheck("CommType/12_New%3F", true);
    // addCheck("CommType/13_New%3F", true);
    // addCheck("CommType/14_New%3F", true);
    // addCheck("CommType/15_New%3F", true);
    addCheck("DSS/DSS_DRAW_DEBUG_MSG", false);
    addCheck("Debug/A_LuaDebug", true);
    addCheck("Debug/BallLog", false);
    addCheck("Debug/ChaseTime", false);
    addCheck("Debug/ComdReceiveTime", false);
    addCheck("Debug/ComdSendTime", false);
    addCheck("Debug/CommandDebug", true);
    addCheck("Debug/DefenceSequence", true);
    addCheck("Debug/DeviceMsg", true);
    addCheck("Debug/DischargeTime", true);
    addCheck("Debug/DrawObst", false);
    addCheck("Debug/GamepadControl", false);
    addCheck("Debug/InterPlot", false);
    addCheck("Debug/InterTimeDisplay", false);
    addCheck("Debug/InterTimeRobot0", false);
    addCheck("Debug/KickRegulation", false);
    addCheck("Debug/Messi", false);
    addCheck("Debug/ONLY_DEFEND_ZABCK", false);
    addCheck("Debug/OtherPos", false);
    addCheck("Debug/PASS_EVALUATE_DEBUG", false);
    addCheck("Debug/RoleMatch", false);
    addCheck("Debug/RoleOutput", false);
    addCheck("Debug/RoleOutput_long", false);
    addCheck("Debug/RotationLimit", false);
    addCheck("Debug/SiuuuBack", false);
    addCheck("Debug/TargetPos", true);
    addCheck("Debug/TimePredict", false);
    addCheck("Debug/ZAttackNew", false);
    addCheck("Debug/ZBack", false);
    addCheck("Debug/ZBreak", true);
    addCheck("Debug/ZDrag", false);
    addCheck("Debug/ZGet", true);
    addCheck("Debug/ZGoalie", true);
    addCheck("Debug/ZMarking", true);
    addCheck("Debug/defenceSquence", false);
    addCheck("Debug/vision_info", true);
    addCheck("FreeKick/DEBUG", false);
    addCheck("FreeKick/onlyFar", true);
    addCheck("FreeKick/onlyStick", false);
    addCheck("FreeKick/stickSwitch", true);
    addCheck("General/ZHelper", false);
    addCheck("GetBall/ForceAvoid", true);
    addCheck("GetBall/NewRush", true);
    addCheck("GetBall/OriginPredict", true);
    addCheck("GetBall/TouchDebug", false);
    addCheck("GetBall/USE_FAST_APPROACH", false);
    addCheck("GetBall/USE_INTER_TOUCH", true);
    addCheck("GetBall/USE_MILD_RUSH", false);
    addCheck("GetBall/USE_NEW_INTER", true);
    addCheck("GetBall/USE_NEW_STATIC", false);
    addCheck("GetBall/USE_NONZERO_INTER", false);
    addCheck("GetBall/USE_RUSH", true);
    addCheck("GetBall/UseFakeInfrared", false);
    addCheck("GetBall/WeakDribbleFetch", false);
    addCheck("GetBall/rushUseIMU", true);
    addCheck("GetBall/twoSegFric", false);
    addCheck("GetBall/useBallModelV2", false);
    addCheck("GetBall/useRushForceAcc", false);
    addCheck("GetBall/InterceptOnly", false);
    addCheck("GetBall/USE_NEW_INTERPREDICT", true);
    addCheck("HeatMap/Show", false);
    addCheck("HeatMap/ShowFreeKickPos", false);
    addCheck("HeatMap/ShowOtherPos", false);
    addCheck("HeatMap/ShowOtherPos2", false);
    addCheck("HeatMap/ShowShootPos", false);
    addCheck("HeatMap/ShowSupportPos", false);
    addCheck("IMU/IMUDebug", false);
    addCheck("IMU/useIMU", true);
    addCheck("IMU/use_imu0", true);
    addCheck("IMU/use_imu1", true);
    addCheck("IMU/use_imu10", true);
    addCheck("IMU/use_imu11", true);
    addCheck("IMU/use_imu12", true);
    addCheck("IMU/use_imu13", true);
    addCheck("IMU/use_imu14", true);
    addCheck("IMU/use_imu15", true);
    addCheck("IMU/use_imu2", true);
    addCheck("IMU/use_imu3", true);
    addCheck("IMU/use_imu4", true);
    addCheck("IMU/use_imu5", true);
    addCheck("IMU/use_imu6", true);
    addCheck("IMU/use_imu7", true);
    addCheck("IMU/use_imu8", true);
    addCheck("IMU/use_imu9", true);
    addCheck("KickRegulation/Debug", true);
    addCheck("KickRegulation/reguTestMode", false);
    addCheck("Messi/AGGRESSIVE_DEF", true);
    addCheck("Messi/AGGRESSIVE_SHOOT", false);
    addCheck("Messi/Debug", true);
    addCheck("Messi/FORCE_SHOOT", false);
    addCheck("Messi/IGNORE_THEIR_GUARD", false);
    addCheck("Messi/INTER_DEBUG", false);
    addCheck("Messi/MessiDebug", true);
    addCheck("Messi/NoShoot", false);
    addCheck("Messi/ONLY_CHIPPOS", false);
    addCheck("Messi/ONLY_FLATPOS", false);
    addCheck("Messi/ONLY_PASSPOS", false);
    addCheck("Messi/ONLY_SHOOTPOS", false);
    addCheck("Messi/QUICK_PASS", false);
    addCheck("Messi/RefDebug", true);
    addCheck("Messi/SIGNAL_TO_CUDA", false);
    addCheck("Messi/SkillChallenge2023", false);
    addCheck("Messi/TIKI_TAKA", false);
    addCheck("Messi/TOUCH_MODE", false);
    addCheck("Messi/USE_MULLER", true);
    addCheck("Messi/USE_ZGET", false);
    addCheck("Messi/areaDebug", true);
    addCheck("Messi/needUpdateParameters", false);
    addCheck("MessiNew/ChasePredictBallBelongs", false);
    addCheck("MessiNew/DOUBLE_STRIKER", false);
    addCheck("MessiNew/MessiDebug", true);
    addCheck("MessiNew/MidddleSelfpass", false);
    addCheck("MessiNew/NoShoot", false);
    addCheck("MessiNew/RefDebug", true);
    addCheck("MessiNew/SIDE_COUNTER", false);
    addCheck("MessiNew/SIDE_SELFPASS", true);
    addCheck("MessiNew/USE_ZGET", false);
    addCheck("MessiNew/aggressiveDef", false);
    addCheck("MessiNew/areaDebug", true);
    addCheck("MessiNew/circleDebug", false);
    addCheck("MessiNew/defendzzx", false);
    addCheck("MessiNew/keepLeaderState", false);
    addCheck("MessiNew/noDirect", true);
    addCheck("MessiNew/noSelfPass", false);
    addCheck("MessiNew/onlyChip", false);
    addCheck("MessiNew/onlyFlat", false);
    addCheck("MessiNew/onlySelfPass", false);
    addCheck("MessiNew/shootTheirFace", false);
    addCheck("MessiNew/useChipSolver", true);
    addCheck("MessiNew/useMess", false);
    addCheck("MessiNew/useWeakSidePass", true);
    addCheck("PenaltyDef/theyCantChip", false);
    addCheck("Plot/ifBallSpeed", true);
    addCheck("Plot/ifCarAng", false);
    addCheck("Plot/ifCarRotVel", false);
    addCheck("Plot/ifCarVel", false);
    addCheck("Plot/ifCarVelX", false);
    addCheck("Plot/ifCarVelY", false);
    addCheck("Plot/ifCarX", false);
    addCheck("Plot/ifCarY", false);
    addCheck("Plot/isBlue", true);
    // addCheck("RobotVersion/00_New%3F", true);
    // addCheck("RobotVersion/01_New%3F", true);
    // addCheck("RobotVersion/02_New%3F", true);
    // addCheck("RobotVersion/03_New%3F", true);
    // addCheck("RobotVersion/04_New%3F", true);
    // addCheck("RobotVersion/05_New%3F", true);
    // addCheck("RobotVersion/06_New%3F", true);
    // addCheck("RobotVersion/07_New%3F", true);
    // addCheck("RobotVersion/08_New%3F", true);
    // addCheck("RobotVersion/09_New%3F", true);
    // addCheck("RobotVersion/10_New%3F", true);
    // addCheck("RobotVersion/11_New%3F", true);
    // addCheck("RobotVersion/12_New%3F", true);
    // addCheck("RobotVersion/13_New%3F", true);
    // addCheck("RobotVersion/14_New%3F", true);
    // addCheck("RobotVersion/15_New%3F", true);
    addCheck("SelfPass/testMode", false);
    addCheck("Shoot/isDebug", true);
    addCheck("Sim/NeedRegenerateChipError", false);
    addCheck("Sim/use_from_large", true);
    addCheck("ZAlert/IsRight", false);
    addCheck("ZAlert/IsTestMode", false);
    addCheck("ZAlert/IsYellow", false);
    addCheck("ZAttackNew/USE_CHASE", true);
    addCheck("ZAttackNew/USE_CLEARANCE", true);
    addCheck("ZAttackNew/USE_MARKING", false);
    addCheck("ZAttackNew/USE_STEP", false);
    addCheck("ZAutoFit/SHOW_FIT_RESULT", true);
    addCheck("ZAutoFit/TestSpeedConstant", false);
    addCheck("ZAutoFit/chipparamtest", false);
    addCheck("ZAutoFit/flatparamtest", false);
    addCheck("ZAutoFit/isrun", false);
    addCheck("ZAutoFit/online_collect", false);
    addCheck("ZAutoFit/online_fit", false);
    addCheck("ZAutoFit/send", false);
    addCheck("ZAutoFit/sendAll", false);
    addCheck("ZBack/BALL", false);
    addCheck("ZBack/BUFFER", false);
    addCheck("ZBack/CAPSULE", false);
    addCheck("ZBack/CHANGED", false);
    addCheck("ZBack/DELTA", false);
    addCheck("ZBack/ENEMYNUM", false);
    addCheck("ZBack/ENVIRONMENT", false);
    addCheck("ZBack/GO_OUT", false);
    addCheck("ZBack/GUARD_CIRCLE", false);
    addCheck("ZBack/ISPLAYEROUT", false);
    addCheck("ZBack/KICK", false);
    addCheck("ZBack/LAST_BACK", false);
    addCheck("ZBack/ONLYPLAYER", false);
    addCheck("ZBack/OWNGOAL", false);
    addCheck("ZBack/POWER", false);
    addCheck("ZBack/POWER_JUDGE", false);
    addCheck("ZBack/PROPORTION", false);
    addCheck("ZBack/SAFETY", false);
    addCheck("ZBack/STATE", false);
    addCheck("ZBack/STATE_CHANGE", false);
    addCheck("ZBreak/USE_QUICK_KICK", false);
    addCheck("ZBreak/aroundBallTurnMode", false);
    addCheck("ZBreak/pushMode", false);
    addCheck("ZBreak/safeMode", false);
    addCheck("ZBreak/staticMode", false);
    addCheck("ZBreak/testMode", false);
    addCheck("ZGoalie/ATTACK_STAND", false);
    addCheck("ZGoalie/NewGoalie", true);
    addCheck("ZGoalie/USE_ADVANCE_CLEAR", true);
    addCheck("ZMarking/markingTouchMode", false);
    addCheck("ZMarking/USE_BLOCK_MARKING", true);
    addCheck("chipsolver/CHIP_GETBALL_DEBUG", false);
    addCheck("chipsolver/CHIP_INTER_DEBUG", false);
    addCheck("chipsolver/USE_CHIPSOLVER_IN_MEDUSA", true);
    addCheck("chipsolver/debug_flag", false);
    addCheck("chipsolver/time_flag", false);
    // addCheck("Intercept/Debug", false);
    addCheck("Intercept/DebugRobotNum", -1);
    addCheck("Intercept/MinDeltaTime", 0.05);
    addCheck("Intercept/MaxDeltaTime", 0.1);

    addCheck("MessiNew/USE_TRANSITION_STATES", false);
}

CParamCompliance::~CParamCompliance()
{
}

void CParamCompliance::addCheck(const QString& name, bool expectedValue)
{
    bool actualValue;
    ZSS::ZParamManager::instance()->loadParam(actualValue, name, false);
    _params.push_back({name, actualValue, expectedValue});
}

void CParamCompliance::display()
{
    QString warningParams = "ParamWARNING: ";
    bool hasWarning = false;
    
    for (const auto& param : _params) {
        if (param.actualValue != param.expectedValue) {
            if (hasWarning) {
                warningParams += " | ";
            }
            warningParams += param.name;
            hasWarning = true;
        }
    }
    
    if (hasWarning) {
        GDebugEngine::Instance()->gui_debug_msg(
            CGeoPoint(-5800, -4700),
            warningParams.toStdString().c_str(),
            2,
            0, 100, 90
        );
    }
}

void checkMatchParamCompliance()
{
    bool enableParamCheck;
    ZSS::ZParamManager::instance()->loadParam(enableParamCheck, "Debug/EnableParamCheck", false);
    
    if (enableParamCheck) {
        CParamCompliance checker;
        checker.display();
    }
}
