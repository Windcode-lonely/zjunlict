#include "SkillUtils.h"
#include "ballmodelV2.h"
#include "parammanager.h"
#include "GDebugEngine.h"
#include "staticparams.h"
#include <cmath>
#include "GoImmortalRush.h"
#include "RobotSensor.h"
#include "ballmodel.h"
#include "BallStatus.h"
#include <locale>
#include "TaskMediator.h"
#include "Global.h"
#include "CMmotion.h"
#include "messidecisionnew.h"
using namespace std;
namespace {
    bool DEBUG = false;
    bool DEBUG_DETAIL = false;
    bool DEBUG_PLOT = false;
    bool DEBUG_CHASE = false;
    double PASS_AVOID_DIST = 351.0;
    double SHOOT_AVOID_DIST = 180.0;
    double AGRESSIVE_SHOOT_AVOID_DIST = 90.0;
    double SHOOT_INTER_TOLERANCE = 0;   //zak add: increase the number for more agressive shoot decision
    double RUSH_ACC = 3000.0;
    double RUSH_MAX_SPEED = 4500.0;
    double RUSH_MAX_ACC = 3000.0;
    double RUSH_MAX_DEC = 3000.0;
    double TIME_FOR_OUR = 0.3;
    double TIME_FOR_OUR_BOTH_KEEP = 0.1;
    double TIME_FOR_THEIR_BOTH_KEEP = -0.1;
    double TIME_FOR_THEIR = -0.3;
    double TIME_FOR_JUDGE_HOLDING = 0.5;
    double NORMAL_TOUCH_DIR = 60.0;
    double NORMAL_CHASE_DIR = 45.0;
    double RUSH_BALL_DIR = 24;       //车到球向量与球速线夹角小于这个值就rush
    double RUSH_BALL_BUFFER_DIR = 50;
    const double MIN_BALL_MOVING_VEL = 500;  // 球速小于这个值就算不在滚 //used to be 700 only in judgemode for challenge for the ball
    const double DELTA_T = 1.0 / PARAM::Vision::FRAME_RATE;
    double ourResponseTime = 0.1;//used to be 0.25
    double AVOID_PENALTY = 200;
    bool USE_CHIPSOLVER;
    bool CHIP_GETBALL_DEBUG;
    bool CHIP_INTER_DEBUG;
    bool CHASE_PREDICT_BALLBELONGS = false;
    bool ORIGIN_PREDICT = false;
    bool IS_RIGHT;
    bool USE_INTER_TOUCH = false;
    bool USE_NEW_STATIC = true;
    double BEST_PALYER_THRESHOLD = 0.0;
    double markingLineMax;
    double waittime_coef;
    double secpos_coef;
    double ourObsOffsetT;
    double oppObsOffsetT;
    double penaltyOffsetT;
    double WEAK_PASS_LINE;
    double WEAK_PASS_SIDE;
    double pre_acc_factor = 1.5;
    double near_pre_acc_factor = 1.0;
    double predict_me_max_vel = 3000.0;
    double predict_me_max_acc = 4500.0;
    double predict_me_max_dec = 4500.0;
    double pre_dec_factor = 1.3;
    double simu_pre_acc_factor = 1.1;
    double simu_pre_dec_factor = 1.1;

    bool twoSegFric;
    bool useBallModelV2 = false;
    bool USE_RUSH = true;

    bool tackle;

    // get ball mode
    typedef enum {
        MAY_INTER,
        MAY_CHASE
    } GETBALL_MODE;
}
SkillUtils::SkillUtils():_isInFlyTime(false), firstChipState(false), secondChipState(false) {
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
    if(isSimulation)
        ZSS::ZParamManager::instance()->loadParam(FRICTION, "AlertParam/Friction4Sim", 1520.0);
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION, "AlertParam/Friction4Real", 800.0);
    ZSS::ZParamManager::instance()->loadParam(PASS_AVOID_DIST, "Shoot/PassAvoidDist", 351.0);
    ZSS::ZParamManager::instance()->loadParam(SHOOT_AVOID_DIST, "Shoot/ShootAvoidDist", 180.0);
    ZSS::ZParamManager::instance()->loadParam(AGRESSIVE_SHOOT_AVOID_DIST, "Shoot/AgressiveShootAvoidDist", 90.0);
    ZSS::ZParamManager::instance()->loadParam(DEBUG, "Debug/InterTimeDisplay", false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_DETAIL,"Debug/InterTimeRobot0",false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_PLOT,"Debug/InterPlot",false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_CHASE,"Debug/ChaseTime",false);
    ZSS::ZParamManager::instance()->loadParam(USE_CHIPSOLVER, "chipsolver/USE_CHIPSOLVER_IN_MEDUSA", false);
    ZSS::ZParamManager::instance()->loadParam(waittime_coef,"chipsolver/waittime_coef",0.2);
    ZSS::ZParamManager::instance()->loadParam(secpos_coef,"chipsolver/secpos_coef",0.5);
    ZSS::ZParamManager::instance()->loadParam(CHIP_GETBALL_DEBUG, "chipsolver/CHIP_GETBALL_DEBUG", false);
    ZSS::ZParamManager::instance()->loadParam(CHIP_INTER_DEBUG, "chipsolver/CHIP_INTER_DEBUG", false);
    ZSS::ZParamManager::instance()->loadParam(AVOID_PENALTY, "GetBall/AvoidPenalty", 20.0*10);
    ZSS::ZParamManager::instance()->loadParam(SHOOT_INTER_TOLERANCE, "Shoot/SHOOT_INTER_TOLERANCE", 0);
    ZSS::ZParamManager::instance()->loadParam(ourResponseTime, "GetBall/OurResponseTime", 0.0);//used to be 0.25
    ZSS::ZParamManager::instance()->loadParam(BEST_PALYER_THRESHOLD, "GetBall/BestPlayerThreshold", 0.0);
    ZSS::ZParamManager::instance()->loadParam(ourObsOffsetT, "GetBall/ourObsOffsetT", 0.3);
    ZSS::ZParamManager::instance()->loadParam(oppObsOffsetT, "GetBall/oppObsOffsetT", 0.5);
    ZSS::ZParamManager::instance()->loadParam(penaltyOffsetT, "GetBall/penaltyOffsetT", 0.5);
    ZSS::ZParamManager::instance()->loadParam(twoSegFric, "GetBall/twoSegFric", false);
    ZSS::ZParamManager::instance()->loadParam(useBallModelV2, "GetBall/useBallModelV2", false);
    ZSS::ZParamManager::instance()->loadParam(RUSH_ACC, "CircleMotion/ACC", 2000.0);
    ZSS::ZParamManager::instance()->loadParam(RUSH_MAX_SPEED,"CircleMotion/MaxtracklineVel",450*10);
    ZSS::ZParamManager::instance()->loadParam(RUSH_MAX_ACC,"CGotoPositionV2/MNormalAcc",300*10);
    ZSS::ZParamManager::instance()->loadParam(RUSH_MAX_DEC,"CircleMotion/tracklineDec",300*10);
    ZSS::ZParamManager::instance()->loadParam(IS_RIGHT, "ZAlert/IsRight", false);
    ZSS::ZParamManager::instance()->loadParam(markingLineMax, "MessiNew/MarkingLineMax", -PARAM::Field::PITCH_LENGTH/12.0);
    ZSS::ZParamManager::instance()->loadParam(CHASE_PREDICT_BALLBELONGS, "MessiNew/ChasePredictBallBelongs", false);
    ZSS::ZParamManager::instance()->loadParam(ORIGIN_PREDICT, "GetBall/OriginPredict", false);
    ZSS::ZParamManager::instance()->loadParam(NORMAL_TOUCH_DIR, "GetBall/TouchAngle", 70.0);
    ZSS::ZParamManager::instance()->loadParam(NORMAL_CHASE_DIR, "GetBall/ChaseAngle", 45.0);
    ZSS::ZParamManager::instance()->loadParam(USE_INTER_TOUCH, "GetBall/USE_INTER_TOUCH", true);
    ZSS::ZParamManager::instance()->loadParam(RUSH_BALL_DIR, "GetBall/RushBallAngle", 30.0);
    ZSS::ZParamManager::instance()->loadParam(RUSH_BALL_BUFFER_DIR, "GetBall/RushBallBufferAngle", 45.0);
    ZSS::ZParamManager::instance()->loadParam(USE_NEW_STATIC, "GetBall/USE_NEW_STATIC", true);
    ZSS::ZParamManager::instance()->loadParam(tackle, "GetBall/USE_NONZERO_INTER", false);
    ZSS::ZParamManager::instance()->loadParam(WEAK_PASS_LINE, "MessiNew/weakPassLine", -2300);
    ZSS::ZParamManager::instance()->loadParam(WEAK_PASS_SIDE, "MessiNew/weakPassSide", 1500);
    ZSS::ZParamManager::instance()->loadParam(pre_acc_factor, "CGotoPositionV2/pre_acc_factor", 1.3);
    ZSS::ZParamManager::instance()->loadParam(pre_dec_factor, "CGotoPositionV2/pre_dec_factor", 1.3);
    ZSS::ZParamManager::instance()->loadParam(simu_pre_acc_factor, "CGotoPositionV2/simu_pre_acc_factor", 1.1);
    ZSS::ZParamManager::instance()->loadParam(simu_pre_dec_factor, "CGotoPositionV2/simu_pre_dec_factor", 1.1);
    ZSS::ZParamManager::instance()->loadParam(near_pre_acc_factor, "CGotoPositionV2/near_pre_acc_factor", 1.0);
    ZSS::ZParamManager::instance()->loadParam(predict_me_max_vel, "CGotoPositionV2/pre_max_vel", 3000.0);
    ZSS::ZParamManager::instance()->loadParam(predict_me_max_acc, "CGotoPositionV2/MNormalAcc_New", 4500.0);
    ZSS::ZParamManager::instance()->loadParam(predict_me_max_dec, "CGotoPositionV2/MNormalDec_New", 4500.0);
    ZSS::ZParamManager::instance()->loadParam(USE_RUSH, "GetBall/USE_RUSH", true);
    ZSS::ZParamManager::instance()->loadParam(useInterceptTest, "GetBall/InterceptOnly", false);

    ZSS::ZParamManager::instance()->loadParam(INTER_DEBUG_ROBOT_NUM, "Intercept/DebugRobotNum", -1);
    ZSS::ZParamManager::instance()->loadParam(INTER_DEBUG, "Intercept/Debug", false);
    ZSS::ZParamManager::instance()->loadParam(USE_NEW_INTERPREDICT, "GetBall/USE_NEW_INTERPREDICT", true);
    ZSS::ZParamManager::instance()->loadParam(MIN_ARRIVE_TIME_THRESHOLD, "Intercept/MinDeltaTime", 0.05);
    ZSS::ZParamManager::instance()->loadParam(MAX_ARRIVE_TIME_THRESHOLD, "Intercept/MaxDeltaTime", 0.1);
    ZSS::ZParamManager::instance()->loadParam(meArrive_validDebug, "Intercept/lastMeArriveTime_validDebug", false);
    ourLastBestRobot = 0;
}
SkillUtils::~SkillUtils() {
}

bool SkillUtils::predictedInterTime(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime, double responseTime) {
    const MobileVisionT ball = pVision->ball();//获得球
    const PlayerVisionT me = pVision->ourPlayer(robotNum);//获得车
    static const double ballAcc = FRICTION / 2;//球减速度
    const CGeoPoint lastInterceptPoint = interceptPoint;

    static CGeoPoint lasttestpoint[PARAM::Field::MAX_PLAYER];
    static bool lasttestpointInited[PARAM::Field::MAX_PLAYER] = {false};

    if(!lasttestpointInited[robotNum]){
        lasttestpoint[robotNum] = CGeoPoint(-9999, -9999);
        lasttestpointInited[robotNum] = true;
    }
    // GDebugEngine::Instance()->gui_debug_msg(lasttestpoint, "newIS case3",COLOR_WHITE);
    
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-2000),QString("ball vel: %1").arg(ball.Vel().mod()).toLatin1(),COLOR_WHITE);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-1800),QString("ball vel pre: %1").arg(ball.PassVel()).toLatin1(),COLOR_WHITE);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-1600),QString("fric: %1").arg(ball.Fric()).toLatin1(),COLOR_WHITE);

    CVector me2ball = ball.RawPos() - me.Pos();
    double angleDiff = fabs(Utils::Normalize(me2ball.dir() - ball.Vel().dir()));

    // responseTime = (1 + cos(angleDiff)) / 2 * responseTime;
    // if(!ORIGIN_PREDICT)
    //     responseTime = 0;   // currently useless

    if (!me.Valid()) {//车不存在
        interTime = 99999;
        interceptPoint = CGeoPoint(99999, 99999);
        return false;
    }
    if(ball.Vel().mod() < 300) {
        interceptPoint = ball.RawPos();//截球点
        interTime = predictedTime(me, interceptPoint);//截球时间
        if(DEBUG_CHASE)GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(-500,400), QString("interTime: %1").arg(interTime).toLatin1(), COLOR_GREEN);
        return true;
    }
    double ballArriveTime = 0;
    double meArriveTime = 9999;
    double testBallLength = 0;//球移动距离
    CGeoPoint testPoint = ball.Pos();
    double testVel = ball.Vel().mod();
    double max_time = (ball.Vel().mod()) / ballAcc;
    CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
    GDebugEngine::Instance()->gui_debug_line(ball.Pos(), ball.Pos() + Utils::Polar2Vector(5000, ball.Vel().dir()), COLOR_WHITE);

    CGeoPoint ballLineProjection = ballLine.projection(me.Pos());
    CVector projection2me = me.Pos() - ballLineProjection;
    double width = projection2me.mod() < PARAM::Vehicle::V2::PLAYER_SIZE ? projection2me.mod() : PARAM::Vehicle::V2::PLAYER_SIZE;

    // test availability of last point
    bool useLastPoint = false;
    CGeoPoint last_point_ballLineProjection = ballLine.projection(lastInterceptPoint);
    auto dist = (ball.Pos() - last_point_ballLineProjection).mod();
    auto maxRollingDist = ball.Vel().mod2()/(2*ballAcc);
    // if(useBallModelV2){
    //     maxRollingDist = BallModelV2::instance()->getFinalPos(pVision).dist(ball.Pos());
    // }
    auto res_time = 0.0;
    auto diffTime = 0.0;
    // 2026.5.14，暂时不用
    // if(dist < maxRollingDist){
    //     // a = ballAcc;b = -2*testVel;c = 2*dist; res = (-b-sqrt(b^2-4ac))/2a = ((V-sqrt(V2-2AD))/A)
    //     auto& V = testVel;
    //     auto& A = ballAcc;
    //     auto& D = dist;
    //     res_time = (V-sqrt(V*V-2*A*D))/A;
    //     // if(useBallModelV2)BallModelV2::instance()->ballArrivingTime(pVision, last_point_ballLineProjection, res_time);
    //     auto arrTime = predictedTime(me, lastInterceptPoint);
    //     if(arrTime < 0.2) arrTime = 0;
    //     diffTime = arrTime+responseTime-res_time;
    //     if(diffTime < 3.0*DELTA_T && diffTime > -5.0*DELTA_T){  // the first used to be 0.8
    //         useLastPoint = true;
    //         interceptPoint = last_point_ballLineProjection;
    //         interTime = std::max(arrTime,res_time);
    //     }
    // }
    if(DEBUG_DETAIL){
        GDebugEngine::Instance()->gui_debug_x(last_point_ballLineProjection,0);
        GDebugEngine::Instance()->gui_debug_msg(last_point_ballLineProjection,QString("dd: %1 %2 %3 %4 %5(%6)").arg(res_time,0,'f',2).arg(diffTime,0,'f',2).arg(useLastPoint ? "T" : "F").arg(dist,0,'f',2).arg(maxRollingDist,0,'f',2).arg(robotNum).toLatin1(),0,0,200);
        GDebugEngine::Instance()->gui_debug_msg(last_point_ballLineProjection,"LP",8,0,500);
    }
    if(DEBUG_PLOT){
        int color = useLastPoint ? COLOR_YELLOW : COLOR_RED;
        GDebugEngine::Instance()->gui_debug_msg(last_point_ballLineProjection, QString("%1").arg(robotNum).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_x(last_point_ballLineProjection,color);
        GDebugEngine::Instance()->gui_debug_arc(last_point_ballLineProjection, 150, 0.0f, 360.0f, color);
    }


    // old point not available, calculate new point using violence search
    CGeoPoint testPointLast = ball.Pos();
    CGeoPoint bestPoint(-9999,-9999);
    double meArriveTimeLast = 9999;
    double acc;
    double midVel;
    double ballLength1, ballLength2;
    double t1,t2;
    double maxBallVel = BallStatus::Instance()->getBallMaxVel(); //球线上最大速度
    int cnt = 0;
    double split_speed = maxBallVel * 0.90 - 750.0;
    bool dontHaveValidLastTestPoint = false;
    int leaderNum = MessiDecisionNew::Instance()->getLeaderNum();

    // if(!USE_RUSH) USE_NEW_INTERPREDICT = false;

    if(!useLastPoint){
        if(USE_NEW_INTERPREDICT){
                static int lasttestpointUpdateCnt[PARAM::Field::MAX_PLAYER] = {0};
                const int LASTTESTPOINT_UPDATE_INTERVAL = isSimulation ? std::max(1, int(PARAM::Vision::FRAME_RATE * 0.25)) : 10;
                const double LAST_TESTPOINT_LINE_DIST_THRESHOLD = PARAM::Vehicle::V2::PLAYER_SIZE * 2;
                const double LAST_TESTPOINT_LINE_ANGLE_THRESHOLD = 0.2;
                const double minArriveTimeThreshold = isSimulation ? 0.02 : MIN_ARRIVE_TIME_THRESHOLD;
                const double maxArriveTimeThreshold = isSimulation ? 0.1 : MAX_ARRIVE_TIME_THRESHOLD;
                const double searchStartOffset = 1000.0;
                const double acceptExtraDelta = isSimulation ? 0.0 : 0.08;

                const double frameSec = 1.0 / PARAM::Vision::FRAME_RATE;
                static double refBallTimeFlow[PARAM::Field::MAX_PLAYER] = {9999.0};
                static double refMeTimeFlow[PARAM::Field::MAX_PLAYER] = {9999.0};
                bool shouldRefTimeUpdate = false;

                bool allowUpdateTestPoint = false;
                dontHaveValidLastTestPoint = false;

                if(lasttestpoint[robotNum] == CGeoPoint(-9999, -9999)) {
                    // 第一次没有历史点，必须允许更新
                    allowUpdateTestPoint = true;
                    lasttestpointUpdateCnt[robotNum] = 0;
                } else {
                    lasttestpointUpdateCnt[robotNum]++;
                    if(lasttestpointUpdateCnt[robotNum] >= LASTTESTPOINT_UPDATE_INTERVAL) {
                        allowUpdateTestPoint = true;
                        lasttestpointUpdateCnt[robotNum] = 0;
                    }
                }
                bool lastTestPointValid = false;
                bool lastPositionValid = false;
                bool lastTimeValid = false;

                CGeoPoint lastTestPointProjection = ballLine.projection(lasttestpoint[robotNum]);
                CVector ball2LastTestPoint = lasttestpoint[robotNum] - ball.Pos();

                bool posValidA = lasttestpoint[robotNum].dist(lastTestPointProjection) < LAST_TESTPOINT_LINE_DIST_THRESHOLD;
                bool posValidB = fabs(Utils::Normalize(ball2LastTestPoint.dir() - ball.Vel().dir())) < LAST_TESTPOINT_LINE_ANGLE_THRESHOLD;
                if(ball.Vel().mod() < 1800 && (ball.RawPos() - me.RawPos()).mod() <= 800) posValidB = true; // 实验中发现球速慢+近距离时有时触发posB检查为false，在此进行补偿
                if(posValidA && posValidB) {
                    lastPositionValid = true;
                }

                double lastBallArriveTime = 9999.0;
                double lastMeArriveTime = 9999.0;
                static double lastValidBallArriveTime[PARAM::Field::MAX_PLAYER] = {9999.0};
                static double lastValidMeArriveTime[PARAM::Field::MAX_PLAYER] = {9999.0};
                static bool lastValidBallArriveTimeInited[PARAM::Field::MAX_PLAYER] = {false};
                static bool lastValidMeArriveTimeInited[PARAM::Field::MAX_PLAYER] = {false};
                double deltaTime = 9999.0;
                // 赋值！
                lastBallArriveTime = predictBallArriveTime(ball.Vel().mod(), ball.Pos(), lasttestpoint[robotNum], maxBallVel, ballAcc); // 函数内调参, ball model
                lastMeArriveTime = predictMeArriveTime(me, lasttestpoint[robotNum]);
                bool invalidArriveTime = false;
                bool validArriveTimeUpdated = false;
                if(lastBallArriveTime >= 1000.0) {
                    invalidArriveTime = true;
                    if(lastValidBallArriveTimeInited[robotNum]) {
                        lastBallArriveTime = lastValidBallArriveTime[robotNum];
                    }
                } else {
                    lastValidBallArriveTime[robotNum] = lastBallArriveTime;
                    lastValidBallArriveTimeInited[robotNum] = true;
                    validArriveTimeUpdated = true;
                }
                if(lastMeArriveTime >= 1000.0) {
                    invalidArriveTime = true;
                    if(lastValidMeArriveTimeInited[robotNum]) {
                        lastMeArriveTime = lastValidMeArriveTime[robotNum];
                    }
                } else {
                    lastValidMeArriveTime[robotNum] = lastMeArriveTime;
                    lastValidMeArriveTimeInited[robotNum] = true;
                    validArriveTimeUpdated = true;
                }
                
                // 参考时间流不需要强制更新，则正常按照帧率流动
                refMeTimeFlow[robotNum] -= frameSec;
                refBallTimeFlow[robotNum] -= frameSec;
                double ballRefDiff = lastBallArriveTime - refBallTimeFlow[robotNum];
                double meRefDiff = lastMeArriveTime - refMeTimeFlow[robotNum];
                
                // if(fabs(lastValidMeArriveTimeInited[robotNum] - lastMeArriveTime) > 0.1) {  // 车的时间预测可能抖动，尝试滤波
                //     lastMeArriveTime = lastValidMeArriveTime[robotNum] * 0.8 + lastMeArriveTime * 0.2;
                // }

                deltaTime = lastBallArriveTime - lastMeArriveTime;
                if(robotNum == INTER_DEBUG_ROBOT_NUM && INTER_DEBUG && invalidArriveTime){
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -2400), "INVALID!",COLOR_CYAN);
                }
                if(robotNum == INTER_DEBUG_ROBOT_NUM && INTER_DEBUG && validArriveTimeUpdated){
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -2400), "Valid Updated", COLOR_CYAN);
                }
                if(lastPositionValid){
                    deltaTime = lastBallArriveTime - lastMeArriveTime;

                    if(deltaTime >= minArriveTimeThreshold && deltaTime <= maxArriveTimeThreshold){
                        lastTimeValid = true;
                    }
                }else{
                    dontHaveValidLastTestPoint = true;
                }

                double ball_interPoint_me_angle = (fabs(Utils::Normalize((lasttestpoint[robotNum] - ball.RawPos()).dir() - (me.RawPos() - ball.RawPos()).dir()))) / PARAM::Math::PI * 180.0;
                // bool ImOnlineNow = false;
                // ImOnlineNow = ball_interPoint_me_angle < (20 / 180 * PARAM::Math::PI) ? 1 : 0;
                if(meArrive_validDebug) {
                    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0 + i * 350, -1000), QString("%1").arg(lastValidMeArriveTime[i],6,'f',2).toLatin1(), COLOR_CYAN);
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0 + i * 350, -1300), QString("%1").arg(lastValidMeArriveTimeInited[i] ? "T" : "F").toLatin1(), COLOR_CYAN);
                    }
                }
                if(robotNum == ((INTER_DEBUG_ROBOT_NUM == -1) ? leaderNum : INTER_DEBUG_ROBOT_NUM) && INTER_DEBUG){
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -2600), QString("lasttestpoint: %1, %2, meVel: %3").arg(lasttestpoint[robotNum].x()).arg(lasttestpoint[robotNum].y()).arg(me.RawVel().mod()).toLatin1(), COLOR_CYAN);
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -2800), QString("lastBallTime: %1, lastMeTime: %2, deltaTime: %3, cnt: %4, bimAngle: %5").arg(lastBallArriveTime,0,'f',2).arg(lastMeArriveTime,0,'f',2).arg(deltaTime,0,'f',2).arg(lasttestpointUpdateCnt[robotNum]).arg(ball_interPoint_me_angle,0,'f',2).toLatin1(), COLOR_CYAN);
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -3000), QString("PosValid: %1 %2, TimeValid: %3, allowUpdate: %4, dontHaveValid: %5").arg(posValidA ? "T" : "F").arg(posValidB ? "T" : "F").arg(lastTimeValid ? "T" : "F").arg(allowUpdateTestPoint ? "T" : "F").arg(dontHaveValidLastTestPoint ? "T" : "F").toLatin1(), COLOR_CYAN);
                    GDebugEngine::Instance()->gui_debug_x(lasttestpoint[robotNum], COLOR_CYAN);
                    GDebugEngine::Instance()->gui_debug_arc(lasttestpoint[robotNum], 100, 0.0f, 360.0f, COLOR_CYAN);
                    const char* ballRefSign = ballRefDiff >= 0 ? "+" : "-";
                    const char* meRefSign = meRefDiff >= 0 ? "+" : "-";
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -3200), QString("BallRef:%1(%2%3), MeRef:%4(%5%6)").arg(refBallTimeFlow[robotNum], 0, 'f', 2).arg(ballRefSign).arg(fabs(ballRefDiff), 0, 'f', 2).arg(refMeTimeFlow[robotNum], 0, 'f', 2).arg(meRefSign).arg(fabs(meRefDiff), 0, 'f', 2).toLatin1(), COLOR_CYAN);                

                }


                meArriveTime = lastMeArriveTime;
                if(!dontHaveValidLastTestPoint) {
                    testPoint = lasttestpoint[robotNum];
                    
                }

                bool forceUpdate = false;
                /******************************/
                /*          跳过循环           */
                /******************************/
                if(!forceUpdate && ((deltaTime < 0.5 && (!allowUpdateTestPoint || (lastPositionValid && me.RawPos().dist(lasttestpoint[robotNum]) < 250)) && !dontHaveValidLastTestPoint))) { // 防止突然后跳的解决措施搬到这里
                    testPoint = lasttestpoint[robotNum];
                }
                /******************************/
                /*          主循环             */
                /******************************/
                // 1. 如果等待时间过长，则持续更新；
                // 2. 主要更新逻辑：上次截球点时间不合格，且cnt允许更新；
                // 3. 如果上次截球点位置无效，立即更新；
                // 4. 我与球、截球点几乎在同一直线上，则立刻更新且将起点从上次截球点的垂足改成球的位置；
                // 5. 如果我-截球点-球夹锐角，则将起点改成球的位置。这两个都是防止累计误差持续后退
                else if(forceUpdate || (deltaTime > 0.5 || (allowUpdateTestPoint && !lastTimeValid)) || dontHaveValidLastTestPoint){
                    // 以 lasttestpoint 到当前球线的垂足作为搜索起点，避免横向误差累积
                    if(robotNum == ((INTER_DEBUG_ROBOT_NUM == -1) ? leaderNum : INTER_DEBUG_ROBOT_NUM) && INTER_DEBUG){
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -3800), "UPDATING NOW!", COLOR_CYAN);
                    }

                    // deltaTime = ballArriveTime - meArriveTime
                    // deltaTime > 0 -- ball arrives earlier, should find interpoint farther from ball
                    // deltaTime < 0 -- vehicle arrives earlier, should find interpoint closer to ball
                    double searchSign = (deltaTime < minArriveTimeThreshold) ? 1.0 : -1.0;
                    if(robotNum == ((INTER_DEBUG_ROBOT_NUM == -1) ? leaderNum : INTER_DEBUG_ROBOT_NUM) && INTER_DEBUG){
                        if(searchSign > 0){
                            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1250, -2600), "searching farther", COLOR_CYAN);
                        }else{
                            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1250, -2600), "searching closer", COLOR_CYAN);
                        }
                    }
                    // 设置搜索起点, 通常从上次截球点的垂足前后开始搜索;
                    // 如果车-截球点-球所成夹角很小, 则可能是搜索范围失效, 则以球为起点开始搜索; 同时需要修正searchSign，保证搜索方向正确
                    CGeoPoint searchStartPoint = lastTestPointProjection + Utils::Polar2Vector(searchStartOffset, ball.Vel().dir() + (searchSign > 0 ? PARAM::Math::PI : 0));
                    if(ball_interPoint_me_angle <= 45 || dontHaveValidLastTestPoint){
                        searchStartPoint = ball.Pos();
                        searchSign = 1.0;
                        if(robotNum == ((INTER_DEBUG_ROBOT_NUM == -1) ? leaderNum : INTER_DEBUG_ROBOT_NUM) && INTER_DEBUG){
                            GDebugEngine::Instance()->gui_debug_msg(searchStartPoint, "ONLINE!!", COLOR_CYAN);
                        }
                    }
                    if(robotNum == ((INTER_DEBUG_ROBOT_NUM == -1) ? leaderNum : INTER_DEBUG_ROBOT_NUM) && INTER_DEBUG){
                        GDebugEngine::Instance()->gui_debug_x(searchStartPoint, COLOR_CYAN);
                        GDebugEngine::Instance()->gui_debug_msg(searchStartPoint, "START", COLOR_CYAN);
                    }

                    const double SEARCH_STEP = 15.0;
                    const double SEARCH_MAX_DIST = 10000.0;

                    for(double searchDist = SEARCH_STEP; searchDist <= SEARCH_MAX_DIST; searchDist += SEARCH_STEP) {
                        CGeoPoint candidatePoint = searchStartPoint + Utils::Polar2Vector(searchDist, ball.Vel().dir() + (searchSign > 0 ? 0 : PARAM::Math::PI)); // 沿球速线搜索

                        // 出界则停止搜索
                        if(!Utils::IsInField(candidatePoint)) {
                            break;
                        }

                        // 禁区点跳过，逻辑保持和原 for 循环一致
                        if((!Utils::InOurPenaltyArea(me.Pos(), 0) && Utils::InOurPenaltyArea(candidatePoint, 0))
                            || Utils::InTheirPenaltyArea(candidatePoint, 0)) {
                            continue;
                        }

                        // 不能搜到球身后
                        CVector ball2Candidate = candidatePoint - ball.Pos();
                        if(fabs(Utils::Normalize(ball2Candidate.dir() - ball.Vel().dir())) > PARAM::Math::PI / 2) {
                            break;
                        }

                        double candidateBallArriveTime = 9999.0;
                        double candidateMeArriveTime = 9999.0;

                            candidateBallArriveTime = predictBallArriveTime(ball.Vel().mod(), ball.Pos(), candidatePoint, maxBallVel, ballAcc);
                            candidateMeArriveTime = predictMeArriveTime(me, candidatePoint);

                        if(candidateBallArriveTime == 9999.0 || candidateMeArriveTime == 9999.0) {
                            continue;
                        }

                        double candidateDeltaTime = candidateBallArriveTime - candidateMeArriveTime;

                        if(robotNum == INTER_DEBUG_ROBOT_NUM && INTER_DEBUG) {
                            if(((int)(searchDist / SEARCH_STEP)) % 15 == 0) {
                                GDebugEngine::Instance()->gui_debug_x(candidatePoint, COLOR_YELLOW);
                                GDebugEngine::Instance()->gui_debug_msg(
                                    candidatePoint,
                                    QString("dt:%1, b:%2, m:%3")
                                        .arg(candidateDeltaTime,0,'f',2)
                                        .arg(candidateBallArriveTime,0,'f',2)
                                        .arg(candidateMeArriveTime,0,'f',2)
                                        .toLatin1(),
                                    COLOR_YELLOW
                                );
                            }
                        }
                        
                        if(candidateDeltaTime >= minArriveTimeThreshold + acceptExtraDelta && candidateDeltaTime <= maxArriveTimeThreshold) { // 此处最小差值留出一定裕度; 可调
                            testPoint = candidatePoint;
                            ballArriveTime = candidateBallArriveTime;
                            meArriveTime = candidateMeArriveTime;
                            deltaTime = candidateDeltaTime;
                            lasttestpoint[robotNum] = testPoint;
                            GDebugEngine::Instance()->gui_debug_msg(lasttestpoint[robotNum] + CVector(0, -200), QString("newIS case 1(%1)").arg(robotNum).toLatin1(), COLOR_CYAN);
                            lastTimeValid = true;
                            dontHaveValidLastTestPoint = false;

                            shouldRefTimeUpdate = true; // 更新参考时间流
                            refMeTimeFlow[robotNum] = candidateMeArriveTime;
                            refBallTimeFlow[robotNum] = candidateBallArriveTime;

                            if(robotNum == INTER_DEBUG_ROBOT_NUM && INTER_DEBUG){
                                GDebugEngine::Instance()->gui_debug_x(testPoint, COLOR_CYAN);
                                GDebugEngine::Instance()->gui_debug_arc(testPoint, 180, 0.0f, 360.0f, COLOR_CYAN);
                                GDebugEngine::Instance()->gui_debug_msg(
                                    testPoint,
                                    QString("FOUND dt:%1").arg(deltaTime,0,'f',2).toLatin1(),
                                    COLOR_CYAN
                                );
                            }
                            break;
                        }
                    }

                    // if(dontHaveValidLastTestPoint){ // 浅换个逻辑，如果没有找到可行点就前往垂足，这样可以彻底弃用旧循环；如果不弃用旧版且不进行兜底，则会有很长一段时间 截球点在球上
                        // testPoint = ballLine.projection(me.Pos());
                        // ballArriveTime = predictBallArriveTime(ball.Vel().mod(), ball.Pos(), testPoint, maxBallVel, ballAcc);
                        // meArriveTime = predictMeArriveTime(me, testPoint);
                        // deltaTime = ballArriveTime - meArriveTime;
                        // lasttestpoint[robotNum] = testPoint;
                        // lastTimeValid = true;
                        // dontHaveValidLastTestPoint = false;
                        // refMeTimeFlow[robotNum] = meArriveTime;
                        // refBallTimeFlow[robotNum] = ballArriveTime;
                    // }

                if(dontHaveValidLastTestPoint) lasttestpointUpdateCnt[robotNum] = LASTTESTPOINT_UPDATE_INTERVAL - 1; // 强制下一帧更新

                    // if(!lastTimeValid) {
                    //     dontHaveValidLastTestPoint = true;
                    // }
                }




                // 最终修正，防止磕嘴
                testPoint = ballLine.projection(testPoint);
                lasttestpoint[robotNum] = testPoint;
        }
        if(!USE_NEW_INTERPREDICT || dontHaveValidLastTestPoint){
            if(robotNum == ((INTER_DEBUG_ROBOT_NUM == -1) ? leaderNum : INTER_DEBUG_ROBOT_NUM) && INTER_DEBUG){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -3200), QString("I'm back in here now...(%1, %2, %3)").arg(robotNum).arg(dontHaveValidLastTestPoint?1:0).arg(!USE_NEW_INTERPREDICT?1:0).toLatin1(), COLOR_CYAN);
            }
            for (ballArriveTime = 0; ballArriveTime < max_time; ballArriveTime += 0.4 * min(DELTA_T,max_time/100)) {

                cnt++;
                // if(useBallModelV2){
                //     testBallLength = BallModelV2::instance()->flatMoveDist(ball.Vel(), ballArriveTime); //新的球模型，两段减速
                // }else 
                if (0)//!twoSegFric || maxBallVel<1500) //纯滚动摩擦，不严谨但能收敛
                {
                    
                    acc = ballAcc;
                    testBallLength = BallModel::instance()->flatMoveDist(ball.Vel(), ballArriveTime);
                    // testVel = ball.Vel().mod() - acc * ballArriveTime; //v_0-at 末速度
                    // testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法计算球移动距离

                    // testBallLength = BallSpeedModel::Instance()->posForTime(ballArriveTime * PARAM::Vision::FRAME_RATE,pVision).dist(ball.Pos());
                }else{//使用两段减速
                    if(isSimulation){
                        double simu_splitSpeed = 0.65 * maxBallVel + 222;
                        if (ball.Vel().mod() < simu_splitSpeed){//如果初速度在第二段折线
                        acc = ballAcc;//纯滚动摩擦
                        testVel = ball.Vel().mod() - acc * ballArriveTime; 
                        testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法
                    }else{//如果初速度在第一段折线
                        if (ball.Vel().mod() - ballAcc * 3.5 * ballArriveTime > simu_splitSpeed){
                            acc = 3.5 * ballAcc;//第一段的加速度
                            testVel = ball.Vel().mod() - acc * ballArriveTime; 
                            testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法
                        }else{
                            midVel = simu_splitSpeed;
                            t1 = (ball.Vel().mod() - midVel) / (3.5 * ballAcc);
                            t2 = ballArriveTime - t1;
                            testVel = midVel - ballAcc * t2;
                            ballLength1 = (ball.Vel().mod() + midVel) * t1 / 2;
                            ballLength2 = (midVel + testVel) * t2 / 2;
                            testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + ballLength1 + ballLength2;
                        }
                    }
                    }else{
                    if (ball.Vel().mod() < split_speed){//如果初速度在第二段折线
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4820, 1100), "ball stage 2", COLOR_CYAN);
                        acc = ballAcc;//纯滚动摩擦
                        testVel = ball.Vel().mod() - acc * ballArriveTime; 
                        testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法
                    }else{//如果初速度在第一段折线
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4820, 1100), "ball stage 1", COLOR_CYAN);
                        if (ball.Vel().mod() - ballAcc * 7.5 * ballArriveTime > split_speed){
                            acc = 7.5 * ballAcc;//第一段的加速度
                            testVel = ball.Vel().mod() - acc * ballArriveTime; 
                            testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法
                        }else{
                            t1 = (ball.Vel().mod() - split_speed) / (7.5 * ballAcc);
                            t2 = ballArriveTime - t1;
                            testVel = split_speed - ballAcc * t2;
                            ballLength1 = (ball.Vel().mod() + split_speed) * t1 / 2;
                            ballLength2 = (split_speed + testVel) * t2 / 2;
                            testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + ballLength1 + ballLength2;
                        }
                    }
                        }
                }
                
                // }else{//2026 national
                //         double split_speed = maxBallVel * 0.7 - 500;
                //     if (ball.Vel().mod() < split_speed){//如果初速度在第二段折线
                //         acc = ballAcc;//纯滚动摩擦
                //         testVel = ball.Vel().mod() - acc * ballArriveTime; 
                //         testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法
                //     }else{//如果初速度在第一段折线
                //         if (ball.Vel().mod() - ballAcc * 7.5 * ballArriveTime > split_speed){
                //             acc = 7.5 * ballAcc;//第一段的加速度
                //             testVel = ball.Vel().mod() - acc * ballArriveTime; 
                //             testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法
                //         }else{
                //             midVel = 5.0/7.0 * maxBallVel;
                //             t1 = (ball.Vel().mod() - midVel) / (7.5 * ballAcc);
                //             t2 = ballArriveTime - t1;
                //             testVel = midVel - ballAcc * t2;
                //             ballLength1 = (ball.Vel().mod() + midVel) * t1 / 2;
                //             ballLength2 = (midVel + testVel) * t2 / 2;
                //             testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + ballLength1 + ballLength2;
                //         }
                //     }
                // }


                testPoint = ball.Pos() + Utils::Polar2Vector(testBallLength, ball.Vel().dir());
                CVector me2testPoint = testPoint - me.RawPos();
                if(ORIGIN_PREDICT) {
                    meArriveTime = predictedTime(me, testPoint + Utils::Polar2Vector(width, projection2me.dir()))/*  + detourCost(pVision, robotNum, true) */;//我到截球点的时间
                }
                else {
                    double nearDist = 300;
                    double me2projection = (me.Pos() - ballLineProjection).mod();
                    CGeoPoint myPos = me2projection < nearDist /*PARAM::Vehicle::V2::PLAYER_SIZE*/ ? ballLineProjection : me.Pos();
                    CVector myVel = me2projection < nearDist /*PARAM::Vehicle::V2::PLAYER_SIZE*/ ? (me.RawVel() - Utils::Polar2Vector(me.RawVel()*Utils::Polar2Vector(1,Utils::Normalize(ball.Vel().dir()+PARAM::Math::PI)), Utils::Normalize(ball.Vel().dir()+PARAM::Math::PI))) : me.RawVel();
                    // meArriveTime = predictedTime(myPos, myVel, testPoint + Utils::Polar2Vector(width, projection2me.dir()));
                    // meArriveTime = predictedTime(myPos, CVector(0,0), testPoint);


                    // meArriveTime = predictedTime(myPos, myVel, testPoint);

                    if(me2projection > 350) {
                        meArriveTime = predictedTime(myPos, myVel, testPoint, pre_acc_factor);
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5)+CVector(0, -500), "FARRRRRR", COLOR_RED);
                    }
                    else {
                        meArriveTime = predictedTime(myPos, myVel, testPoint, near_pre_acc_factor);
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(500, -PARAM::Math::PI/1.5)+CVector(0, -500), "NEARRRRRR", COLOR_RED);
                    }
                }
                // if(!isSimulation)
                //     meArriveTime *= 1.2;    // wzf 2024.4.17 national
                //添加提前的障碍物检测，防止与实际执行差距太大（去掉守门员）
                meArriveTime += ObsTimeOffset(pVision, robotNum, me.Pos()+Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER,(testPoint + Utils::Polar2Vector(width, projection2me.dir())-me.Pos()).dir()), testPoint + Utils::Polar2Vector(width, projection2me.dir()), 200, true);
                if(meArriveTime < 0.15) {meArriveTime = 0; responseTime = 0.1;}
                if(me.Vel().mod() > 1500 /*&& projection2me.mod() < 2*PARAM::Vehicle::V2::PLAYER_SIZE*/ && me2testPoint.mod() < 3*PARAM::Vehicle::V2::PLAYER_SIZE) meArriveTime = 0;
                // if(DEBUG_DETAIL){
                //     GDebugEngine::Instance()->gui_debug_x(testPoint,4);
                //     GDebugEngine::Instance()->gui_debug_msg(testPoint,QString("t: %1 , %2").arg(meArriveTime,0,'f',2).arg(ballArriveTime,0,'f',2).toLatin1(),10,0,10);
                // }
                //如果球出界，停止扫球线 
                if (!Utils::IsInField(testPoint)) { 
                    testPoint = testPointLast;
                    // if(bestPoint == CGeoPoint(-9999, -9999)) bestPoint = testPoint;
                    meArriveTime = meArriveTimeLast;
                    break;
                }
                //如果球进入禁区，不立即停止扫球线，因为可能滚出禁区
                if ((!Utils::InOurPenaltyArea(me.Pos(), 0)&&(Utils::InOurPenaltyArea(testPoint, 0)))||Utils::InTheirPenaltyArea(testPoint, 0)){ 
                    testPoint = testPointLast;
                    meArriveTime = meArriveTimeLast;
                    continue;
                }
                if ((meArriveTime + responseTime) < ballArriveTime) {
                    GDebugEngine::Instance()->gui_debug_msg(testPoint,"FOUND BEFORE FORCE QUIT!!!!!",COLOR_CYAN);
                    break;
                    // if(bestPoint == CGeoPoint(-9999, -9999)) bestPoint = testPoint;
                }
                testPointLast = testPoint;
                lasttestpoint[robotNum] = testPoint; // 这是新版
                // GDebugEngine::Instance()->gui_debug_msg(lasttestpoint[robotNum] + CVector(0, -200), QString("newIS case 2(%1)").arg(robotNum).toLatin1(), COLOR_CYAN);                meArriveTimeLast = meArriveTime;

                if(DEBUG_PLOT && MessiDecisionNew::Instance()->getLeaderNum() == robotNum) {
                    if(cnt % 15 == 0) {
                        GDebugEngine::Instance()->gui_debug_x(testPoint,0);
                        GDebugEngine::Instance()->gui_debug_msg(testPoint,QString("t: %1 , %2").arg(meArriveTime).arg(ballArriveTime).toLatin1(),COLOR_YELLOW);
                    }
                }
            }
        }





        interceptPoint = testPoint;


        // interceptPoint = bestPoint;
        interTime = meArriveTime + responseTime;//截球时间
        if(DEBUG_PLOT && MessiDecisionNew::Instance()->getLeaderNum() == robotNum){
            GDebugEngine::Instance()->gui_debug_x(interceptPoint,COLOR_CYAN);
            GDebugEngine::Instance()->gui_debug_arc(interceptPoint, 200, 0.0f, 360.0f, COLOR_CYAN);
            GDebugEngine::Instance()->gui_debug_msg(interceptPoint,QString("t: %1 , %2").arg(meArriveTime,0,'f',2).arg(ballArriveTime,0,'f',2).toLatin1(),COLOR_ORANGE);
            auto arrTime = predictedTime(me, lastInterceptPoint);

            GDebugEngine::Instance()->gui_debug_msg(lastInterceptPoint,QString("t: %1").arg(arrTime,0,'f',2).toLatin1(),COLOR_GREEN);
        }
    }
    
    
    // 避免快接到球的时候截球点突然往后跳
    // if (me.Pos().dist(ball.Pos()) < PARAM::Vehicle::V2::PLAYER_SIZE*std::max(5.0,testVel/500) && projection2me.mod() < 2*PARAM::Vehicle::V2::PLAYER_SIZE && fabs(Utils::Normalize(ball.Vel().dir() - (ballLineProjection-ball.Pos()).dir())) < PARAM::Math::PI/12){
    //     interceptPoint = ballLineProjection;
    //     interTime = predictedTime(me, interceptPoint);//截球时间
    //     if(DEBUG_DETAIL){
    //         GDebugEngine::Instance()->gui_debug_x(interceptPoint,3);
    //         GDebugEngine::Instance()->gui_debug_msg(interceptPoint,"NP",8,0,400);
    //     }
    // }

    // if enemy can intercept ball faster, go to enemy instead of ball
    double minDist = 999999;
    for(int i=0; i<PARAM::Field::MAX_PLAYER; i++){
        auto enemy = pVision->theirPlayer(i);
        if(!enemy.Valid() || Utils::InTheirPenaltyArea(enemy.Pos(), 1000)) continue;
        //if enemy in their penalty area, ignore it
        if(Utils::InTheirPenaltyArea(enemy.Pos(), 0)) continue;
        CVector enemy2ballLine = ballLine.projection(enemy.Pos()) - enemy.Pos();
        CVector ball2enemy = enemy.Pos() - ball.RawPos();
        if(enemy2ballLine.mod() < 1200 && (fabs(Utils::Normalize(ball.Vel().dir() - (enemy.Pos()-ball.RawPos()).dir()))<PARAM::Math::PI/6) && enemy.Vel().mod() < 2000 && (ball2enemy.mod() < ball.Vel().mod2()/FRICTION)){
            const auto enemyInterPoint = theirInterPoint[i];
            const auto enemyDist = (ball.RawPos()-enemyInterPoint).mod();
//            minDist = std::min(minDist, ball2enemy.mod()-200);
            minDist = std::min(minDist, enemyDist-200);
            GDebugEngine::Instance()->gui_debug_arc(enemy.Pos(), 20, 0.0f, 360.0f,10,255255);
//            GDebugEngine::Instance()->gui_debug_msg(enemy.Pos(), QString("dist: %1  dir: %2").arg(enemy2ballLine.mod()).arg(fabs(Utils::Normalize(ball.Vel().dir() - (enemy.Pos()-ball.RawPos()).dir())/PARAM::Math::PI*180)).toLatin1(), COLOR_WHITE);
        }
    }
    if(minDist<888888){
        CGeoPoint new_interceptPoint = ball.RawPos() + Utils::Polar2Vector(std::max(minDist-PARAM::Vehicle::V2::PLAYER_SIZE,20.0), ball.Vel().dir());
//        GDebugEngine::Instance()->gui_debug_x(new_interceptPoint, COLOR_PURPLE);
//        GDebugEngine::Instance()->gui_debug_arc(new_interceptPoint, 30, 0.0f, 360.0f, COLOR_PURPLE);
        double new_interTime = predictedTime(me, new_interceptPoint);
        if((ball.RawPos()-new_interceptPoint).mod() < (ball.RawPos()-interceptPoint).mod()){
            interTime = new_interTime;
            interceptPoint = new_interceptPoint;
            if (DEBUG_PLOT){
                GDebugEngine::Instance()->gui_debug_msg(interceptPoint, "Mark Enemy", COLOR_WHITE);
                GDebugEngine::Instance()->gui_debug_x(interceptPoint,COLOR_WHITE);
                GDebugEngine::Instance()->gui_debug_arc(interceptPoint, 250, 0.0f, 360.0f, COLOR_WHITE);
            }
        }
    }


    // if(DEBUG_CHASE && robotNum==MessiDecisionNew::Instance()->getLeaderNum()) {
    //         GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 200), QString("interTime: %1").arg(interTime).toLatin1(), COLOR_YELLOW);
    //         GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 400), QString("chaseTime: %1").arg(ourChaseTime[robotNum]).toLatin1(), COLOR_YELLOW);

    //         // iteratePredictTime(pVision, pVision->ourPlayer(robotNum).Pos(), pVision->ourPlayer(robotNum).Vel(), 500);
    // }

    if(DEBUG_CHASE)GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(-500,400), QString("interTime: %1").arg(interTime).toLatin1(), COLOR_GREEN);
    if(robotNum == leaderNum) GDebugEngine::Instance()->gui_debug_arc(interceptPoint, 100, 0.0f, 360.0f, COLOR_WHITE);
    return true;
}



double SkillUtils::predictBallArriveTime(double ballVel, CGeoPoint ballPos, CGeoPoint testpoint, double maxBallVel, const double rollFriction){
    double V = ballVel;
    double D = ballPos.dist(testpoint);
    double ballArriveTime = 9999;
    double delta = -9999.0;

    if (isSimulation) {
        double splitSpeed = 0.65 * maxBallVel + 222;

        if ( V < splitSpeed) {
            // 只处于第二阶段：纯滚动摩擦
            double A = rollFriction;
            delta = V * V - 2.0 * A * D;

            if (delta >= 0) {
                ballArriveTime = (V - sqrt(delta)) / A;
            }
        } else {
            // 先判断是否在第一阶段内就能到达
            double A1 = 3.5 * rollFriction;
            double t1 = (V - splitSpeed) / A1;
            double d1 = (V + splitSpeed) * t1 / 2.0;

            if (D <= d1) {
                delta = V * V - 2.0 * A1 * D;

                if (delta >= 0) {
                    ballArriveTime = (V - sqrt(delta)) / A1;
                }
            } else {
                // 先走完第一阶段，再进入第二阶段
                double A2 = rollFriction;
                double D2 = D - d1;
                delta = splitSpeed * splitSpeed - 2.0 * A2 * D2;

                if (delta >= 0) {
                    double t2 = (splitSpeed - sqrt(delta)) / A2;
                    ballArriveTime = t1 + t2;
                }
            }
            if(delta < 0){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -3400), "WRONG DELTA!!", COLOR_CYAN);
            }
        }
    } else {
        double splitSpeed = maxBallVel * 0.90 - 750.0;

        if (V < splitSpeed) {
            // 只处于第二阶段：纯滚动摩擦
            double A = rollFriction;
            double delta = V * V - 2.0 * A * D;

            if (delta >= 0) {
                ballArriveTime = (V - sqrt(delta)) / A;
            }

        } else {
            // 第一阶段：较大减速度
            double A1 = 7.5 * rollFriction;
            double t1 = (V - splitSpeed) / A1;
            double d1 = (V + splitSpeed) * t1 / 2.0;

            if (D <= d1) {
                double delta = V * V - 2.0 * A1 * D;

                if (delta >= 0) {
                    ballArriveTime = (V - sqrt(delta)) / A1;
                }
            } else {
                // 第二阶段：纯滚动摩擦
                double A2 = rollFriction;
                double D2 = D - d1;
                double delta = splitSpeed * splitSpeed - 2.0 * A2 * D2;

                if (delta >= 0) {
                    double t2 = (splitSpeed - sqrt(delta)) / A2;
                    ballArriveTime = t1 + t2;
                }
            }
        }
    }
    return ballArriveTime;
}

double SkillUtils::predictMeArriveTime(const PlayerVisionT& me, CGeoPoint targetPoint) {
    if(!me.Valid()) {
        return 9999.0;
    }

    // 将二维问题拆成两个一维问题：
    // x轴沿“车到目标点”方向，负责真正走完距离；y轴为垂直方向，只要求横向速度刹停。
    const CVector me2Target = targetPoint - me.Pos();
    const double dist = me2Target.mod();
    const double maxVel = std::max(1.0, predict_me_max_vel);
    double maxAcc = std::max(1.0, predict_me_max_acc);
    double maxDec = std::max(1.0, predict_me_max_dec);

    // 旧版同款放缩处理
    if(isSimulation) {
        maxAcc /= simu_pre_acc_factor;
        maxDec /= simu_pre_dec_factor;
    }
    else{
        maxAcc /= pre_acc_factor;
        maxDec /= pre_dec_factor;
    }

    CVector targetDir(1.0, 0.0);
    if(dist > 1e-6) {
        targetDir = me2Target / dist;
    }
    const CVector sideDir = targetDir.rotate(PARAM::Math::PI / 2.0);
    const double startVelX = me.Vel() * targetDir;
    const double startVelY = me.Vel() * sideDir;

    auto predict1d = [](double distance, double startVel, double maxSpeed, double maxAccel, double maxDecel) {
        // 已经在目标点上：只需要把该方向速度刹停。
        if(distance < 1e-6) {
            return fabs(startVel) / maxDecel;
        }

        double time = 0.0;
        double v0 = startVel;
        double s = distance;

        // 情况1：初速度背离目标。先刹到0，同时目标剩余距离会变长。
        if(v0 < 0.0) {
            const double stopTime = -v0 / maxDecel;
            s += v0 * v0 / (2.0 * maxDecel);
            time += stopTime;
            v0 = 0.0;
        }

        // 情况2：初速度已经超过规划最大速度。先减到最大速度；
        // 如果减速过程中已经经过目标，直接返回这一段内的到达时间。
        if(v0 > maxSpeed) {
            const double slowTime = (v0 - maxSpeed) / maxDecel;
            const double slowDist = (v0 + maxSpeed) * slowTime / 2.0;
            if(s <= slowDist) {
                const double delta = std::max(0.0, v0 * v0 - 2.0 * maxDecel * s);
                return time + (v0 - sqrt(delta)) / maxDecel;
            }
            s -= slowDist;
            time += slowTime;
            v0 = maxSpeed;
        }

        // 情况3：当前速度的刹车距离已经覆盖目标距离。
        // 这对应近距离且正在减速/应当减速的场景，不再假设先停下再走。
        const double stopDist = v0 * v0 / (2.0 * maxDecel);
        if(stopDist >= s) {
            const double delta = std::max(0.0, v0 * v0 - 2.0 * maxDecel * s);
            return time + (v0 - sqrt(delta)) / maxDecel;
        }

        const double accToMaxTime = std::max(0.0, (maxSpeed - v0) / maxAccel);
        const double accToMaxDist = (v0 + maxSpeed) * accToMaxTime / 2.0;
        const double decFromMaxDist = maxSpeed * maxSpeed / (2.0 * maxDecel);

        // 情况4：距离足够长，可以达到最大速度：加速-匀速-减速，标准梯形速度规划。
        if(accToMaxDist + decFromMaxDist <= s) {
            const double flatDist = s - accToMaxDist - decFromMaxDist;
            return time + accToMaxTime + flatDist / maxSpeed + maxSpeed / maxDecel;
        }

        // 情况5：距离不足以达到最大速度：加速到峰值速度后立刻减速，三角形速度规划。
        const double peakVel2 = (2.0 * s + v0 * v0 / maxAccel) / (1.0 / maxAccel + 1.0 / maxDecel);
        const double peakVel = sqrt(std::max(v0 * v0, peakVel2));
        return time + (peakVel - v0) / maxAccel + peakVel / maxDecel;
    };

    // x方向负责到点，y方向只估计横向速度消除时间；总时间取较慢的一维约束。
    const double timeX = predict1d(dist, startVelX, maxVel, maxAcc, maxDec);
    const double timeY = fabs(startVelY) / maxDec;
    return std::max(timeX, timeY);
}






bool SkillUtils::predictedTheirInterTime(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime, double responseTime) {
    const MobileVisionT& ball = pVision->ball();//获得球
    const PlayerVisionT& me = pVision->theirPlayer(robotNum);//获得车
    static const double AVOID_DIST = PARAM::Vehicle::V2::PLAYER_SIZE;
    static const double ballAcc = FRICTION / 2;//球减速度
    if (!me.Valid()) {//车不存在
        interTime = 99999;
        interceptPoint = CGeoPoint(99999, 99999);
        return false;
    }
    //double maxArriveTime = 5;//车最多移动时间
    double ballArriveTime = 0;
    double meArriveTime = 999999;
    double testBallLength = 0;//球移动距离
    CGeoPoint testPoint = ball.Pos();
    double testVel = ball.Vel().mod();
    double max_time = ball.Vel().mod() / ballAcc;
    // if(useBallModelV2)BallModelV2::instance()->ballArrivingTime(pVision, BallModelV2::instance()->getFinalPos(pVision), max_time);
    for (ballArriveTime = 0; ballArriveTime < max_time; ballArriveTime += DELTA_T) {
        testVel = ball.Vel().mod() - ballAcc * ballArriveTime; //v_0-at
        testBallLength = (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法计算球移动距离
        // if(useBallModelV2)testBallLength = BallModelV2::instance()->flatMoveDist(ball.Vel(), ballArriveTime);
        testPoint = ball.Pos() + Utils::Polar2Vector(testBallLength, ball.Vel().dir()) + Utils::Polar2Vector(AVOID_DIST, (me.Pos() - testPoint).dir());
        meArriveTime = predictedTheirTime(me, testPoint);//我到截球点的时间
        CVector me2testPoint = testPoint - me.RawPos();
        if(me.Vel().mod() < 1500 && me2testPoint.mod() < 3*PARAM::Vehicle::V2::PLAYER_SIZE) meArriveTime = 0;
        if (!Utils::IsInField(testPoint) || (meArriveTime + responseTime) < ballArriveTime) {
            break;
        }
    }
    interceptPoint = testPoint;//截球点
    interTime = std::max(ballArriveTime,predictedTheirTime(me, interceptPoint));//截球时间
    return true;
}

//粗糙判断运动是否经过障碍物（我方车，敌方车，禁区）估算添加的时间
double SkillUtils::ObsTimeOffset(const CVisionModule* pVision, int playerNum, CGeoPoint start, CGeoPoint end, double r, bool checkTeammate){
    
    double t = 0;
    bool opp_flag = false;
    bool our_flag = false;
    bool penalty_flag = false;

    //goalie
    if (Utils::InOurPenaltyArea(start, 0)){
        return 0;
    }

    //check opponent
    CGeoSegment seg(start, end);
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        const PlayerVisionT& obs = pVision->theirPlayer(i);
        if (!obs.Valid()) continue;
        if (seg.dist2Point(obs.Pos())<r){
            CGeoPoint proj = seg.projection(obs.Pos());
            double xdist = proj.dist(end);
            double ydist = proj.dist(obs.Pos());
            if(xdist<90){
                if(ydist>xdist)break;   //给车拿球留出了空间
            }
            opp_flag = true;
            break;
        }
    }

    //check teammate
    if (checkTeammate){
        for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if (i == playerNum) continue;
            const PlayerVisionT& obs = pVision->ourPlayer(i);
            if (!obs.Valid()) continue;
            if (seg.dist2Point(obs.Pos())<r){
                CGeoPoint proj = seg.projection(obs.Pos());
                double xdist = proj.dist(end);
                double ydist = proj.dist(obs.Pos());
                if(xdist<90){
                    if(ydist>xdist)break;   //给车拿球留出了空间
                }
                our_flag = true;
                break;
            }
        }
    }

    //check their penalty
    CGeoPoint p1(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH, PARAM::Field::PENALTY_AREA_WIDTH/2);
    CGeoPoint p2(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH, -PARAM::Field::PENALTY_AREA_WIDTH/2);
    CGeoPoint p3(PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2);
    CGeoPoint p4(PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PENALTY_AREA_WIDTH/2);
    CGeoSegment seg1(p1, p2);
    CGeoSegment seg2(p2, p4);
    CGeoSegment seg3(p1, p3);
    CGeoSegment seg4(p3, p4);
    if (seg.dist2Segment(seg1)<r || seg.dist2Segment(seg2)<r || seg.dist2Segment(seg3)<r || seg.dist2Segment(seg4)<r){
        penalty_flag = true;
    }

    //check our penalty
    p1 = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH, PARAM::Field::PENALTY_AREA_WIDTH/2);
    p2 = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH, -PARAM::Field::PENALTY_AREA_WIDTH/2);
    p3 = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2);
    p4 = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PENALTY_AREA_WIDTH/2);
    CGeoSegment seg5(p1, p2);
    CGeoSegment seg6(p2, p4);
    CGeoSegment seg7(p1, p3);
    CGeoSegment seg8(p3, p4);
    if (seg.dist2Segment(seg5)<r || seg.dist2Segment(seg6)<r || seg.dist2Segment(seg7)<r || seg.dist2Segment(seg8)<r){
        penalty_flag = true;
    }

    t += opp_flag ? oppObsOffsetT : 0;
    t += our_flag ? ourObsOffsetT : 0;
    t += penalty_flag ? penaltyOffsetT : 0;
    return t;
}

void SkillUtils::judgeChipResult(const CVisionModule* pVision){
//    if(pVision->ball().ChipBallState() && Utils::IsInField(pVision->ball().BestChipPredictPos())){
//        firstChipState = true;
//    }

    static int chip_cnt = 0;
//    static bool chip_first_flag = false; // is in first period before ball firstly hit the ground or not
    if(pVision->ball().ChipBallState() && Utils::IsInField(pVision->ball().SecondChipPos())){
//        chip_first_flag = true;
        firstChipState = true;
        _isInFlyTime = true;
        chip_cnt = static_cast<int>(pVision->ball().ChipFlyTime() * waittime_coef * PARAM::Vision::FRAME_RATE);
    } else {
        if(firstChipState){
//            chip_first_flag = false;
            firstChipState = false;
        }
        if(--chip_cnt > 0){
            secondChipState = true;
            _isInFlyTime = true;
        }
        else {
            chip_cnt = 0;
            secondChipState = false;
            _isInFlyTime = false;
        }
    }
}

bool SkillUtils::isInFlyTime(){
    return _isInFlyTime;
}

bool SkillUtils::canGetChipResult(){
    return firstChipState;
}

bool SkillUtils::predictedChipInterTime(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime, CGeoPoint secondPoint, CVector3 chipKickVel,double firstChipTime,double RestChiptime, double responseTime) {
    // if in second chip, chipsolver's result is invalid, remain the chip result in first chip(not change)
    // when is out of chip, all the result(inter point and time) will be clear
    if(secondChipState)
        return true;
    const MobileVisionT ball = pVision->ball();//获得球
    const PlayerVisionT me = pVision->ourPlayer(robotNum);//获得车
    static const double ballAcc = FRICTION*3 / 4;//球减速度
    const CGeoPoint lastInterceptPoint = interceptPoint;
    CVector rollvel(ball.chipKickVel().x()*secpos_coef,ball.chipKickVel().y()*secpos_coef);
    if (!me.Valid()) {//车不存在
        interTime = 99999;
        interceptPoint = CGeoPoint(99999, 99999);
        return false;
    }
    if(rollvel.mod() < 300) {
        interceptPoint = secondPoint;//截球点
        interTime = predictedTime(me, secondPoint);//截球时间
        return true;
    }
    double ballArriveTime = 0;
    double meArriveTime = 9999;
    double testBallLength = 0;//球移动距离
    CGeoPoint testPoint = secondPoint;
    double testVel = rollvel.mod();
    double max_time = rollvel.mod() / ballAcc;
    CGeoLine ballLine(secondPoint, rollvel.dir());

    CGeoPoint ballLineProjection = ballLine.projection(me.Pos());
    CVector projection2me = me.Pos() - ballLineProjection;
    double width = projection2me.mod() < PARAM::Vehicle::V2::PLAYER_SIZE ? projection2me.mod() : PARAM::Vehicle::V2::PLAYER_SIZE;

    // test availability of last point
    bool useLastPoint = false;
    CGeoPoint last_point_ballLineProjection = ballLine.projection(lastInterceptPoint);
    auto dist = (secondPoint - last_point_ballLineProjection).mod();
    auto maxRollingDist = rollvel.mod2()/(2*ballAcc);
    auto res_time = 0.0;
    auto diffTime = 0.0;
    auto chipWaitTime = RestChiptime + firstChipTime* waittime_coef;
    if(dist < maxRollingDist){
        // a = ballAcc;b = -2*testVel;c = 2*dist; res = (-b-sqrt(b^2-4ac))/2a = ((V-sqrt(V2-2AD))/A)
        auto& V = testVel;
        auto& A = ballAcc;
        auto& D = dist;
        res_time = (V-sqrt(V*V-2*A*D))/A + chipWaitTime;
        // if(useBallModelV2){
        //     BallModelV2::instance()->ballArrivingTime(pVision, last_point_ballLineProjection, res_time);
        //     res_time += chipWaitTime;
        // }
        auto arrTime = predictedTime(me, lastInterceptPoint);
        if(arrTime < 0.2) arrTime = 0;
        diffTime = arrTime+responseTime-res_time;
        if(diffTime < 0.8*DELTA_T && diffTime > -1.5*DELTA_T){
            useLastPoint = true;
            interceptPoint = last_point_ballLineProjection;
            interTime = std::max(arrTime,res_time);
        }
    }
    if(CHIP_GETBALL_DEBUG){
//        GDebugEngine::Instance()->gui_debug_x(last_point_ballLineProjection,0);
//        GDebugEngine::Instance()->gui_debug_msg(last_point_ballLineProjection,QString("dd: %1 %2 %3 %4 %5").arg(res_time,0,'f',2).arg(diffTime,0,'f',2).arg(useLastPoint ? "T" : "F").arg(dist,0,'f',2).arg(maxRollingDist,0,'f',2).toLatin1(),0,0,200);
//        GDebugEngine::Instance()->gui_debug_msg(last_point_ballLineProjection,"LP",8,0,500);
         GDebugEngine::Instance()->gui_debug_msg(last_point_ballLineProjection,QString("vel_x: %1 vel_y: %2").arg(rollvel.x()).arg(rollvel.y()).toLatin1(),COLOR_RED);
         GDebugEngine::Instance()->gui_debug_msg(last_point_ballLineProjection+CVector(0,-200),QString("resttime:%1 waittime:%2").arg(RestChiptime).arg(chipWaitTime).toLatin1(),COLOR_RED);

    }


    // old point not available, calculate new point using violence search
    if(!useLastPoint){
        responseTime = 0.3;
        for (ballArriveTime = 0; ballArriveTime < max_time; ballArriveTime += DELTA_T) {
            testVel = rollvel.mod() - ballAcc * ballArriveTime; //v_0-at
            testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (rollvel.mod() + testVel) * ballArriveTime / 2; //梯形法计算球移动距离
            // if(useBallModelV2)testBallLength = BallModelV2::instance()->flatMoveDist(rollvel, ballArriveTime);
            testPoint = secondPoint + Utils::Polar2Vector(testBallLength, rollvel.dir());
            CVector me2testPoint = testPoint - me.RawPos();
            meArriveTime = predictedTime(me, testPoint + Utils::Polar2Vector(width, projection2me.dir()));//我到截球点的时间
            if(meArriveTime < 0.2) meArriveTime = 0;
            if(me.Vel().mod() < 1500 /*&& projection2me.mod() < 2*PARAM::Vehicle::V2::PLAYER_SIZE*/ && me2testPoint.mod() < 3*PARAM::Vehicle::V2::PLAYER_SIZE) meArriveTime = 0;
//            if(CHIP_GETBALL_DEBUG){
//                GDebugEngine::Instance()->gui_debug_x(testPoint,4);
//                GDebugEngine::Instance()->gui_debug_msg(testPoint,QString("t: %1 , %2").arg(meArriveTime,0,'f',2).arg(ballArriveTime,0,'f',2).toLatin1(),10,0,10);
//            }
            if (!Utils::IsInField(testPoint) || (meArriveTime + responseTime) < (ballArriveTime + chipWaitTime)) {
                break;
            }
        }
        interceptPoint = testPoint;
        interTime = predictedTime(me, interceptPoint);//截球时间
    }
//    // 避免快接到球的时候截球点突然往后跳

//    if (me.Pos().dist(ball.Pos()) < PARAM::Vehicle::V2::PLAYER_SIZE*std::max(5.0,testVel/500) && projection2me.mod() < 2*PARAM::Vehicle::V2::PLAYER_SIZE && fabs(Utils::Normalize(ball.Vel().dir() - (ballLineProjection-ball.Pos()).dir())) < PARAM::Math::PI/12){
//        interceptPoint = ballLineProjection;
//        interTime = predictedTime(me, interceptPoint);//截球时间
//        if(CHIP_GETBALL_DEBUG){
//            GDebugEngine::Instance()->gui_debug_x(interceptPoint,3);
//            GDebugEngine::Instance()->gui_debug_msg(interceptPoint,"NP",8,0,400);
//        }
//    }

    bool getTmpInterFlag = false;
    int priority = 0;
    CGeoPoint tmpInterPoint;
    // if enemy can intercept ball faster, go to enemy instead of ball
    double minDist = 999999;
    for(int i=0; i<PARAM::Field::MAX_PLAYER; i++){
        auto enemy = pVision->theirPlayer(i);
        if(!enemy.Valid()) continue;
        CVector enemy2ballLine = ballLine.projection(enemy.Pos()) - enemy.Pos();
        CVector ball2enemy = enemy.Pos() - secondPoint;
        CVector firstpos2enemy = enemy.Pos() - ball.BestChipPredictPos();
        // whether need to inter ball for blocking enemy if enemy is more suitable to get ball
        if(enemy2ballLine.mod() < 300){
            // the enemy is behind the second pos, make player directly to second pos, priority = 2
            if(fabs(Utils::Normalize(rollvel.dir() - ball2enemy.dir())) < PARAM::Math::PI/2){
                if(priority <= 2){
                    getTmpInterFlag = true;
                    // first required enemy, set tmp = interceptPoint
                    if(priority != 2)
                        tmpInterPoint = interceptPoint;
                    // once enemy's projection is more closer than interceptPoint, then make the player directly goto secondpos
                    if((ballLine.projection(enemy.Pos()) - secondPoint).mod() < (interceptPoint - secondPoint).mod()){
                        tmpInterPoint = secondPoint;
                    }
                    priority = 2;
                }
            }
            // the enemy is before the first pos, then make the player goto intercept point, priority = 1
            else if(fabs(Utils::Normalize(rollvel.dir() - firstpos2enemy.dir())) > PARAM::Math::PI/2){
                if(priority <= 1){
                    getTmpInterFlag = false;
                    tmpInterPoint = interceptPoint;
                    priority = 1;
                }
            }
            // the enemy is between the first pos and second pos
            else{
                CVector firstpos2ballpro = ballLine.projection(enemy.Pos()) - ball.BestChipPredictPos();
                double t = firstpos2ballpro.mod() / rollvel.mod();
                double meet_z = chipKickVel.z() * secpos_coef * t - 1.0 / 2 * 9810 * t * t;
                // if ball will hit the enemy, just make player move before enemy, priority = 3
                if(meet_z < PARAM::Vehicle::V2::PLAYER_HEIGHT){
                    if(priority <= 3){
                        getTmpInterFlag = true;
                        tmpInterPoint = enemy.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE * 2, (ball.BestChipPredictPos() - enemy.Pos()).dir());
                        priority = 3;
                    }
                }
                // if ball will not hit the enemy, then make the player goto intercept point
                else{
                    if(priority <= 1){
                        getTmpInterFlag = false;
                        tmpInterPoint = interceptPoint;
                        priority = 1;
                    }
                }
            }
        }
        else {
            getTmpInterFlag = false;
        }

        if(enemy2ballLine.mod() < 1200 && (fabs(Utils::Normalize(rollvel.dir() - ball2enemy.dir()))<PARAM::Math::PI/6) && enemy.Vel().mod() < 2000 && (ball2enemy.mod() <rollvel.mod2()/FRICTION)){
            minDist = std::min(minDist, ball2enemy.mod());
        }
    }

    if(minDist<888888 && getTmpInterFlag == false){
        CGeoPoint new_interceptPoint = secondPoint + Utils::Polar2Vector(std::max(minDist-PARAM::Vehicle::V2::PLAYER_SIZE,0.0), rollvel.dir());
        double new_interTime = predictedTime(me, new_interceptPoint);
        if((secondPoint-new_interceptPoint).mod() < (secondPoint-interceptPoint).mod()){
            interTime = new_interTime;
            interceptPoint = new_interceptPoint;
        }
    }
    else if(getTmpInterFlag == true){
        interTime = predictedTime(me, tmpInterPoint);
        interceptPoint = tmpInterPoint;
    }

    if(Utils::InTheirPenaltyArea(interceptPoint, AVOID_PENALTY)){
        interceptPoint = Utils::MakeOutOfTheirPenaltyArea(interceptPoint, AVOID_PENALTY, rollvel.dir());
    }
    if(Utils::InOurPenaltyArea(interceptPoint, AVOID_PENALTY)){
        interceptPoint = Utils::MakeOutOfOurPenaltyArea(interceptPoint, AVOID_PENALTY,rollvel.dir());
    }

    interTime = predictedTime(me, interceptPoint);

    int RGBvalue[8]= {25467101,252157154,249205173,200200169,131175155,22215683,222211140};
    if(CHIP_INTER_DEBUG){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(me.Pos().x(), me.Pos().y()+400), QString("priority %1").arg(priority).toLatin1(),COLOR_USE_RGB,RGBvalue[robotNum]);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(me.Pos().x(), me.Pos().y()+300), QString("interT %1").arg(interTime).toLatin1(),COLOR_USE_RGB,RGBvalue[robotNum]);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(me.Pos().x(), me.Pos().y()+200), QString("interP x:%1 y:%2 t:%3").arg(interceptPoint.x()).arg(interceptPoint.y()).arg(interTime).toLatin1(),COLOR_USE_RGB,RGBvalue[robotNum]);
    }

    return true;
}

void SkillUtils::resetChipInterMessage(){
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        chipInterPoint[i].fill(99999, 99999);
        chipInterTime[i] = 99999;
    }
}

double SkillUtils::getChipInterTime(int num){
    return chipInterTime[num];
}

CGeoPoint SkillUtils::getChipInterPoint(int num){
    return chipInterPoint[num];
}

bool SkillUtils::IsBallReachable(double ballVel, double length, double friction) {
    double max_dist = ballVel * ballVel / (2 * friction);
    if (length < max_dist) return true;
    else return false;
}

void SkillUtils::generateInterInformation(const CVisionModule* pVision) {
    for(int robotNum = 0; robotNum < PARAM::Field::MAX_PLAYER; robotNum++) {
        predictedTheirInterTime(pVision, robotNum, theirInterPoint[robotNum], theirInterTime[robotNum], 0);
    }
    for(int robotNum = 0; robotNum < PARAM::Field::MAX_PLAYER; robotNum++) {
        predictedInterTime(pVision, robotNum, ourInterPoint[robotNum], ourInterTime[robotNum], 0.28);// if(pVision->ourPlayer(robotNum).Valid()) GDebugEngine::Instance()->gui_debug_msg(ourInterPoint[robotNum], QString("%1,%2").arg(ourInterTime[robotNum],0,'f',2).arg(ourInterTime[robotNum],0,'f',2).toLatin1(),COLOR_YELLOW);
        if(USE_CHIPSOLVER){
            // if in first chip, chipsolver's result is valid, update the data
            // if in second chip, chipsolver's result is invalid, remain the chip result in first chip(not change)
            // when is out of chip, all the result(inter point and time) will be clear
            if(_isInFlyTime){
                predictedChipInterTime(pVision, robotNum, chipInterPoint[robotNum], chipInterTime[robotNum], pVision->ball().SecondChipPos(), pVision->ball().chipKickVel(), pVision->ball().ChipFlyTime(), pVision->ball().ChipRestFlyTime(), ourResponseTime);
            }
            else
                resetChipInterMessage();
        }
    }
    return;
}

double SkillUtils::getOurInterTime(int num) {
    return ourInterTime[num];
}

double SkillUtils::getTheirInterTime(int num) {
    return theirInterTime[num];
}

CGeoPoint SkillUtils::getOurInterPoint(int num) {
    return ourInterPoint[num];
}

CGeoPoint SkillUtils::getTheirInterPoint(int num) {
    return theirInterPoint[num];
}

bool SkillUtils::isSafeShoot(const CVisionModule* pVision, double ballVel, CGeoPoint target) {
    const MobileVisionT ball = pVision->ball();//获得球
    const CGeoPoint ballPos = ball.Pos();
    const CVector ball2target = target - ballPos;
    double ballAcc = FRICTION / 2;//球减速度
    for(int robotNum = 0; robotNum < PARAM::Field::MAX_PLAYER; robotNum++) {
        PlayerVisionT me = pVision->theirPlayer(robotNum);//获得车
        if (!me.Valid()) {//车不存在
            continue;//无车，查看下一辆
        }
        double ballArriveTime = 0;
        double meArriveTime = 99999;
        double testBallLength = 0;//球移动距离
        CGeoPoint testPoint(ballPos.x(), ballPos.y());
        double testVel = ballVel;
        while (true) {
            ballArriveTime += DELTA_T;
            testVel = ballVel - ballAcc * ballArriveTime; //v_0-at
            if (testVel < 0) testVel = 0;//球已静止
            testBallLength = (ballVel + testVel) * ballArriveTime / 2; //梯形法计算球移动距离
            //  // if(useBallModelV2)testBallLength = BallModelV2::instance()->flatMoveDist(ballVel*ball2target.unit(),ballArriveTime);
            testPoint.setX(ballPos.x() + testBallLength * std::cos(ball2target.dir()));//截球点坐标
            testPoint.setY(ballPos.y() + testBallLength * std::sin(ball2target.dir()));
            meArriveTime = predictedTime(me, testPoint);//对方车到截球点的时间
            if (!Utils::IsInField(testPoint)) {
                break;//该车无法在场内截球，跳出循环
            }
            if (meArriveTime < ballArriveTime) {//该车可在场内截球
                if(testBallLength < ball2target.mod())
                    return false;//能在球线上截到球
                else break;//不能在球线上截到球，跳出循环
            }
        }
    }
    return true;//for循环中所有车都不能截球，没有return false
}

bool SkillUtils::validShootPos(const CVisionModule *pVision, CGeoPoint shootPos, double shootVel, CGeoPoint target, double &interTime, const double responseTime, double ignoreCloseEnemyDist, bool ignoreTheirGoalie, bool ignoreTheirGuard, bool DEBUG_MODE) {
    double AVOID_DIST = PASS_AVOID_DIST;//3.9 * PARAM::Vehicle::V2::PLAYER_SIZE;
    if (Utils::InTheirPenaltyArea(target, 0)) {
        AVOID_DIST = SHOOT_AVOID_DIST;
        if(Utils::InTheirPenaltyArea(shootPos, 800))
            AVOID_DIST = AGRESSIVE_SHOOT_AVOID_DIST;
    }

    if(ignoreCloseEnemyDist == -9999)
    {
        AVOID_DIST = 120;
    }

    const CVector passLine = target - shootPos;
    const double passLineDist = passLine.mod() - PARAM::Vehicle::V2::PLAYER_SIZE;
    const double passLineDir = passLine.dir();
    const CVector vecVel = Utils::Polar2Vector(shootVel, passLineDir);
    if(DEBUG_MODE) GDebugEngine::Instance()->gui_debug_x(target, COLOR_CYAN);
    interTime = 999999; //敌人到达时间减去球到达时间
    for(int robotNum = 0; robotNum < PARAM::Field::MAX_PLAYER; robotNum++) {
        const PlayerVisionT& enemy = pVision->theirPlayer(robotNum);//获得车
        bool isGoalie = Utils::InTheirPenaltyArea(enemy.Pos(), 0);
        if (!enemy.Valid()) continue;
        // 忽略距离近的防守车
        if(enemy.Pos().dist(shootPos) < ignoreCloseEnemyDist && !/*Utils::InTheirPenaltyArea(enemy.Pos(), 0)*/isGoalie) continue;
        // 判断是否已经在球线上
        CGeoSegment ballLine(shootPos, target);
        if(ballLine.dist2Point(enemy.Pos()) < AVOID_DIST){
            interTime = -10; //对于被敌人挡住的点，统一取-10
            return false;
        }
        // 忽略对面的守门员
        if(ignoreTheirGoalie && /*Utils::InTheirPenaltyArea(enemy.Pos(), 0)*/isGoalie) continue;
        // 忽略对面的后卫
        if(ignoreTheirGuard && Utils::InTheirPenaltyArea(enemy.Pos(), 300)) continue;
        // 初始化球
        double ballMoveTime = 0;
        double oneWorstInterTime = 99999;
        while (true) {
            double oneInterTime = 9999;
            ballMoveTime += DELTA_T;
            CGeoPoint ballPos = BallModel::instance()->flatPos(shootPos, vecVel, ballMoveTime);
            double ballMoveDist = BallModel::instance()->flatMoveDist(vecVel, ballMoveTime);
            double ballVel = BallModel::instance()->flatMoveVel(shootVel, ballMoveTime);
            //     // if(useBallModelV2){
            //     //     ballMoveDist = BallModelV2::instance()->flatMoveDist(vecVel, ballMoveTime);
            //     //     ballVel = BallModelV2::instance()->flatMoveVel(shootVel, ballMoveTime);
            //     // }
            //截球点坐标
            ballPos = shootPos + Utils::Polar2Vector(ballMoveDist, passLineDir);
            if(DEBUG_MODE) {
                static int cnt = 0;
                cnt++;
                if(cnt%30==0) GDebugEngine::Instance()->gui_debug_x(ballPos);
            }
            //该车无法在场内截球，跳出循环
            if (!Utils::IsInField(ballPos) || ballMoveDist >= passLineDist) {
                break;
            }
            CVector adjustDir = enemy.Pos() - ballPos;
            CGeoPoint testPoint = ballPos + Utils::Polar2Vector(AVOID_DIST, adjustDir.dir());
            double enemyArriveTime = predictedTheirTime(enemy, testPoint);
            //更新最差时间
            oneInterTime = enemyArriveTime + responseTime - ballMoveTime + SHOOT_INTER_TOLERANCE; //大于0拦不住，小于0拦得住
            if(oneInterTime < 0){
                interTime = oneInterTime;
                return false;
            }
            if(oneInterTime < oneWorstInterTime)
                oneWorstInterTime = oneInterTime;
            // 判断截球点是否合理
            bool interPosValid = (!isGoalie && !Utils::InTheirPenaltyArea(ballPos, 0)) || (isGoalie && Utils::InTheirPenaltyArea(ballPos, 0));
            if(interPosValid && ballMoveDist < passLineDist && (ballVel < 1e-8 ||oneInterTime < 0)){
                if(DEBUG_MODE) GDebugEngine::Instance()->gui_debug_msg(ballPos, QString("%1 %2").arg(enemyArriveTime).arg(ballMoveTime).toLatin1(), COLOR_CYAN);
                break;
                //return false;
            }
            if(!interPosValid && ballVel < 1e-8)
                break;
                //return false
        }
        if(oneWorstInterTime < interTime)
            interTime = oneWorstInterTime;
    }

    if(interTime < 0)
        return false;
    return true;//for循环中所有车都不能截球，没有return false
}

bool SkillUtils::validChipPos(const CVisionModule *pVision, CGeoPoint shootPos, double shootVel, CGeoPoint target, const double responseTime, /*double ignoreCloseEnemyDist, */bool ignoreTheirGuard, bool DEBUG_MODE) {
    const double CHIP_FIRST_ANGLE = 54.29 / 180.0 * PARAM::Math::PI;
    const double CHIP_SECOND_ANGLE = 45.59 / 180.0 * PARAM::Math::PI;
    constexpr double CHIP_LENGTH_RATIO = 1.266;
    constexpr double CHIP_VEL_RATIO = 0.6372;
    constexpr double G = 9.8;
    static const double BALL_ACC = FRICTION / 2;
    static const double AVOID_DIST = 2 * PARAM::Vehicle::V2::PLAYER_SIZE;

    const CVector passLine = target - shootPos;
    const double passLineDist = passLine.mod() - PARAM::Vehicle::V2::PLAYER_SIZE;
    const double passLineDir = passLine.dir();

    double chipLength1 = shootVel / 1000;
    double chipTime1 = sqrt(2.0 * chipLength1 * tan(CHIP_FIRST_ANGLE) / G);
    double chipLength2 = (CHIP_LENGTH_RATIO - 1) * chipLength1;
    double chipTime2 = sqrt(2 * chipLength2 * tan(CHIP_SECOND_ANGLE) / G);
    chipLength1 *= 1000;
    chipLength2 *= 1000;
    CGeoPoint startPos = shootPos + Utils::Polar2Vector(chipLength1 + chipLength2, passLineDir);
    double startTime = chipTime1 + chipTime2;
    double startVel = pow(chipTime1 * 1000 * G / (2 * sin(CHIP_FIRST_ANGLE)), 2) * CHIP_VEL_RATIO / 9800;
    double startDist = startPos.dist(shootPos);
    if(DEBUG_MODE){
        GDebugEngine::Instance()->gui_debug_x(target);
        GDebugEngine::Instance()->gui_debug_line(shootPos, shootPos + Utils::Polar2Vector(chipLength1, passLineDir), COLOR_BLUE);
        GDebugEngine::Instance()->gui_debug_line(shootPos + Utils::Polar2Vector(chipLength1, passLineDir), shootPos + Utils::Polar2Vector(chipLength1+chipLength2, passLineDir), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(target, QString::number(shootVel).toLatin1());
    }

    for(int robotNum = 0; robotNum < PARAM::Field::MAX_PLAYER; robotNum++) {
        const PlayerVisionT& me = pVision->theirPlayer(robotNum);//获得车
        if (!me.Valid()) continue;
//        // 忽略距离近的防守车
//        if(me.Pos().dist(shootPos) < ignoreCloseEnemyDist) continue;
        // 判断是否已经在球线上
        CGeoSegment ballLine(startPos, target);
        if(ballLine.dist2Point(me.Pos()) < AVOID_DIST)
            return false;
        // 忽略对面的后卫
        if(ignoreTheirGuard && Utils::InTheirPenaltyArea(me.Pos(), 300)) continue;
        // 初始化球速、加速度、球移动的距离、球初始位置
        CGeoPoint ballPos = startPos;
        double ballVel = startVel;
        double ballMoveTime = startTime;
        double ballMoveDist = startDist;
        while (true) {
            ballMoveTime += DELTA_T;
            ballVel = startVel - BALL_ACC * (ballMoveTime - startTime);
            if (ballVel < 0) {
                ballVel = 0;//球已静止
            }
            ballMoveDist = startDist + (ballVel + startVel) / 2 * (ballMoveTime - startTime);
            //截球点坐标
            ballPos = shootPos + Utils::Polar2Vector(ballMoveDist, passLineDir);
            if(DEBUG_MODE) GDebugEngine::Instance()->gui_debug_x(ballPos);
            //该车无法在场内截球，跳出循环
            if (!Utils::IsInField(ballPos) || ballMoveDist >= passLineDist) {
                break;
            }
            CVector adjustDir = me.Pos() - ballPos;
            ballPos = ballPos + Utils::Polar2Vector(AVOID_DIST, adjustDir.dir());
            double meArriveTime = predictedTheirTime(me, ballPos);
            if(!Utils::InTheirPenaltyArea(ballPos, 0) && ballMoveDist < passLineDist && (ballVel < 1e-8 || meArriveTime + responseTime < ballMoveTime)){
                return false;
            }
        }
    }
    return true;//for循环中所有车都不能截球，没有return false
}

void SkillUtils::generatePredictInformation(const CVisionModule* pVision) {
    CGeoPoint ball = pVision->ball().Pos();//获得球
    double ballAcc = FRICTION / 2;//球减速度
    double carAcc = 5000;
    double maxBallSpeed = 6500;
    for(int enemyNum = 0; enemyNum < PARAM::Field::MAX_PLAYER; enemyNum++) {
        PlayerVisionT enemy = pVision->theirPlayer(enemyNum);//获得车
        if (!enemy.Valid()) {//车不存在
            predictTheirInterTime[enemyNum] = 99999;
            predictTheirInterPoint[enemyNum] = CGeoPoint(99999, 99999);
            theirInterSequence[enemyNum] = std::pair<int, double>(enemyNum, predictTheirInterTime[enemyNum]);
            continue;
        }
        CGeoPoint enemyPoint = enemy.Pos();
        double dist = (enemyPoint - ball).mod();
        double delta = maxBallSpeed * maxBallSpeed + 2 * (carAcc - ballAcc) * dist;
        double t = (std::sqrt(delta) - maxBallSpeed) / (carAcc - ballAcc);
        double enemy2point = 0.5 * carAcc * t * t;
        predictTheirInterTime[enemyNum] = t;
        predictTheirInterPoint[enemyNum] = enemyPoint + Utils::Polar2Vector(enemy2point, (ball - enemyPoint).dir());
//        theirInterSequence[enemyNum] = std::pair<int, double>(enemyNum, predictTheirInterTime[enemyNum]);
        theirInterSequence[enemyNum] = std::pair<int, double>(enemyNum, pVision->theirPlayer(enemyNum).Pos().dist(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2.0, 0)));
    }
    std::sort(theirInterSequence, theirInterSequence+PARAM::Field::MAX_PLAYER,
              [](std::pair<int, double>c1, std::pair<int, double>c2){
                    return c1.second < c2.second;
              });
    if(pVision->ball().Valid())
    {
        bool holdFlag = false;
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
        {
            double theirFacing = pVision->theirPlayer(i).Dir();
            double ballToThem = (pVision->ball().Pos() - pVision->theirPlayer(i).Pos()).dir();
            bool closeDist = ball.dist(pVision->theirPlayer(i).Pos()) < 150;
            bool inFrontOfFace = abs(Utils::Normalize(ballToThem - theirFacing)) < 1;
            if(pVision->theirPlayer(i).Valid() && closeDist && inFrontOfFace)
            {
                holdBallEnemy = i;
                holdFlag = true;
            }
        }
        if(!holdFlag)
            holdBallEnemy = -1;
    }

}

double SkillUtils::getPredictTime(int num) {
    return predictTheirInterTime[num];
}

CGeoPoint SkillUtils::getPredictPoint(int num) {
    return predictTheirInterPoint[num];
}

void SkillUtils::run(const CVisionModule* pVision) {
    _lastCycle = pVision->getCycle();
    //zak debug: when vision lost sight of ball, keep last state
    if(pVision->ball().Valid()){
        ourBestInterRobot = theirBestInterRobot = theirGoalie = 1;
        // BallModelV2::instance()->run(pVision);
        if(USE_CHIPSOLVER)
            judgeChipResult(pVision);
        generateInterInformation(pVision);
        generatePredictInformation(pVision);
        generateChaseInformation(pVision);
    }
    calculateBallBelongs(pVision);
    updateTheirGoalie(pVision);
    // generatePredictPos(pVision);
    if(DEBUG) {
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            GDebugEngine::Instance()->gui_debug_x(theirInterPoint[i]);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000, 3000 - i * 300), QString("%1 %2").arg(i).arg(theirInterTime[i]).toLatin1());
            GDebugEngine::Instance()->gui_debug_x(ourInterPoint[i], COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 3000 - i * 300), QString("%1 %2").arg(i).arg(ourInterTime[i]).toLatin1(), COLOR_WHITE);
        }
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, -2000), QString("OurBest : %1").arg(ourBestRobot).toLatin1(), COLOR_WHITE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000, -2000), QString("TheirBest : %1").arg(theirBestRobot).toLatin1());
    }
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, PARAM::Field::PITCH_WIDTH / 2), ZBallState::toStr[ballState].c_str(), COLOR_CYAN);
    if (twoSegFric){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(- PARAM::Field::PITCH_LENGTH/ 2, -PARAM::Field::PITCH_WIDTH/2 - 100), QString("max ball speed: %1").arg(BallStatus::Instance()->getBallMaxVel()).toLatin1(), COLOR_CYAN);
    }
}
void SkillUtils::calculateBallBelongs(const CVisionModule* pVision) {
    
    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
    //     if(pVision->ourPlayer(i).Valid() && Utils::InOurPenaltyArea(CGeoPoint(pVision->ourPlayer(i).Pos().x(), pVision->ourPlayer(i).Pos().y()), 200))
    //         continue; //排除我方后卫
    //     if(ourInterTime[i] < ourInterTime[ourBestInterRobot])
    //         ourBestInterRobot = i;
    //     if(theirInterTime[i] < theirInterTime[theirBestInterRobot])
    //         theirBestInterRobot = i;
    // }
    // double ourTimeAdvantage = (theirInterTime[theirBestInterRobot] - ourInterTime[ourBestInterRobot]);

    

    const MobileVisionT ball = pVision->ball();

    // new: use both inter and chase time to judge
    if(CHASE_PREDICT_BALLBELONGS) {
        ourBestTime = 9999;
        theirBestTime = 9999;
        double RUSH_BALL_DIR = 45;
        double bestBackTime = 9999;
        double bestBackRobot = -1;
        for (int i=0;i<PARAM::Field::MAX_PLAYER; i++) {
            bool skipDefender = false;
            if ((pVision->ourPlayer(i).Valid() && (Utils::InOurPenaltyArea(pVision->ourPlayer(i).Pos(), 200)) || TaskMediator::Instance()->isGoalie(i)) || !pVision->ourPlayer(i).Valid() || (TaskMediator::Instance()->isBack(i) && Utils::InOurPenaltyArea(pVision->ball().Pos(), 200))) {
                skipDefender = true; //排除我方后卫
            }
            // if ((pVision->ourPlayer(i).Valid() && TaskMediator::Instance()->isBack(i)) || !pVision->ourPlayer(i).Valid()){
            //     skipDefender = true; //排除我方后卫
            //     if(pVision->ourPlayer(i).Valid() && TaskMediator::Instance()->isBack(i)){
            //         if()
            //     }
            // }
                

            double ourTime;
            int ourMode;
            
            if(!skipDefender) {
                // get our time using the same condition in getballv4 when judging rush
                const auto diffAngle = fabs(Utils::Normalize(ball.Vel().dir() - (ball.RawPos() - pVision->ourPlayer(i).RawPos()).dir()));
                if(pVision->ourPlayer(i).RawPos().dist(ball.RawPos())<500){ //近距离不分chase/inter
                    if(ourChaseTime[i] < ourInterTime[i]){
                        ourTime = ourChaseTime[i];
                        ourMode = GETBALL_MODE::MAY_CHASE;
                    } else {
                        ourTime = ourInterTime[i];
                        ourMode = GETBALL_MODE::MAY_INTER;
                    }
                }
                else if(diffAngle < RUSH_BALL_DIR * PARAM::Math::PI /180.0 ||
                    (diffAngle < PARAM::Math::PI / 1.3 && (ball.RawPos() - pVision->ourPlayer(i).RawPos()).mod() < 300))
                {
                    ourTime = ourChaseTime[i];
                    ourMode = GETBALL_MODE::MAY_CHASE;
                } else {
                    ourTime = ourInterTime[i];
                    ourMode = GETBALL_MODE::MAY_INTER;
                }

                // bool needholdbest = TaskMediator::Instance()->isGetBallV4(ourBestRobot);
                bool needholdbest = false;
                if(ourTime < (needholdbest ? ourBestTime - BEST_PALYER_THRESHOLD : ourBestTime)) {
                    ourBestTime = ourTime;
                    ourBestRobot = i;
                    ourBestMode = ourMode;
                }
            }
        }
        for (int i=0;i<PARAM::Field::MAX_PLAYER; i++) {
            double theirTime;
            int theirMode;
            bool skipGoalie = false;
            if((pVision->theirPlayer(i).Valid() && Utils::InTheirPenaltyArea(pVision->theirPlayer(i).Pos(), 0)) || !pVision->theirPlayer(i).Valid())
                continue;

            // get their time
            // method 1: use min time
            // theirTime = theirInterTime[i] < theirChaseTime[i] ? theirInterTime[i] : theirChaseTime[i];
            // theirMode = theirInterTime[i] < theirChaseTime[i] ? GETBALL_MODE::INTER : GETBALL_MODE::CHASE;
            theirTime = theirInterTime[i];
            theirMode = GETBALL_MODE::MAY_INTER;

            if(theirTime < theirBestTime) {
                theirBestTime = theirTime;
                theirBestRobot = i;
                theirBestMode = theirMode;
            }
        }
    }
    // old: only use inter time to judge
    else {
        ourBestTime = 9999;
        theirBestTime = 9999;
        bool needholdbest = true;
        if(!needholdbest){
            for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
                bool skipDefender = false;
                // bool needholdbest = TaskMediator::Instance()->isGetBallV4(ourBestRobot);
                if((pVision->ourPlayer(i).Valid() && Utils::InOurPenaltyArea(pVision->ourPlayer(i).Pos(), 200)) || !pVision->ourPlayer(i).Valid())
                    skipDefender = true; //排除我方后卫
                if(ourInterTime[i] < ourBestTime && !skipDefender) {
                    ourBestTime = ourInterTime[i];
                    ourBestRobot = i;
                }
                if(theirInterTime[i] < theirBestTime) {
                    theirBestTime = theirInterTime[i];
                    theirBestRobot = i;
                }
            }
        }
        else{
            for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
                if(theirInterTime[i] < theirBestTime) {
                    theirBestTime = theirInterTime[i];
                    theirBestRobot = i;
                }
            }
            ourBestTime = ourInterTime[ourLastBestRobot];
            ourBestRobot = ourLastBestRobot;
            for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
                bool skipDefender = false;
                // bool needholdbest = TaskMediator::Instance()->isGetBallV4(ourBestRobot);
                if((pVision->ourPlayer(i).Valid() && Utils::InOurPenaltyArea(pVision->ourPlayer(i).Pos(), 200)) || !pVision->ourPlayer(i).Valid())
                    skipDefender = true; //排除我方后卫
                if(ourInterTime[i] < ourBestTime - BEST_PALYER_THRESHOLD && !skipDefender) {
                    ourBestTime = ourInterTime[i];
                    ourBestRobot = i;
                }
            }
        }
        
    }

    // temp add: change threshold when ball is near our goal
    if(ball.Pos().x() < markingLineMax * (IS_RIGHT ? -1 : 1)) {
        TIME_FOR_OUR = 0.4;
        TIME_FOR_THEIR = -0.2;
    }
    else {
        TIME_FOR_OUR = 0.3;
        TIME_FOR_THEIR = -0.3;
    }

    double ourTimeAdvantage = theirBestTime - ourBestTime;

    bool our = ourTimeAdvantage > TIME_FOR_OUR;
    bool their = ourTimeAdvantage < TIME_FOR_THEIR;
    bool ourKeep = !our && ourTimeAdvantage > TIME_FOR_OUR_BOTH_KEEP;
    bool theirKeep = !their && ourTimeAdvantage < TIME_FOR_THEIR_BOTH_KEEP;
    //cout << "Time : ourTimeAdvantage : " << ourTimeAdvantage << endl;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if (TaskMediator::Instance()->isGoalie(i)) continue;
        auto mine = pVision->ourPlayer(i);
        if (!pVision->ourPlayer(i).Valid()) continue;
        if (RobotSensor::Instance()->IsInfraredOn(i)){
            ourBestInterRobot = i;
            ballState = ZBallState::Our;
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2), QString("dhz 222 OurBest %1 TheirBest %2").arg(ourBestRobot).arg(theirBestRobot).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000, PARAM::Field::PITCH_WIDTH / 2), "Leader have ball", COLOR_CYAN);
            return;
        }
    }
    auto ourBestDist = 9999;
    auto ourBestDirErr = PARAM::Math::PI;
    auto theirBestDist = 9999;
    auto theirBestDirErr = PARAM::Math::PI;
    bool closeFlag = false;
    const float ourDiff = 0.05;
    //zak debug: when vision doesn't have ball, only use dist to judge
    if(!ball.Valid())
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2 + 200),"Ball invalid!!!",COLOR_WHITE);
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if (TaskMediator::Instance()->isGoalie(i)) continue;
            const MobileVisionT ball = pVision->ball();
            auto mine = pVision->ourPlayer(i);
            auto ourDist = (ball.Pos() - mine.Pos()).mod();
            auto enemy = pVision->theirPlayer(i);
            auto dist = (ball.Pos() - enemy.Pos()).mod();

            if (pVision->ourPlayer(i).Valid() && ourDist < 150){
                closeFlag = true;
                // normalization
                ourDist /= 150;
                if(ourDist < ourBestDist){
                    ourBestDist = ourDist;
                    ourBestRobot = i;
                }
            }
            if (pVision->theirPlayer(i).Valid() && dist < 150){
                closeFlag = true;
                // normalization
                dist /= 150;
                if(dist < theirBestDist){
                    theirBestDist = dist;
                    theirBestRobot = i;
                }
            }
            if(closeFlag){
                if(theirBestDist < PARAM::Vehicle::V2::PLAYER_SIZE){
                    ballState = ZBallState::Their;
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2), QString("zak 555 OurBest %1 TheirBest %2").arg(ourBestRobot).arg(theirBestRobot).toLatin1());
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000, PARAM::Field::PITCH_WIDTH / 2),"They held ball",COLOR_ORANGE);
                    return;
                }
                if(ourBestDist < theirBestDist - ourDiff){
                    ballState = ZBallState::Our;
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2), QString("zak 333 OurBest %1 TheirBest %2").arg(ourBestRobot).arg(theirBestRobot).toLatin1());
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000, PARAM::Field::PITCH_WIDTH / 2),"We near ball",COLOR_CYAN);
                    return;
                }
                else{
                    ballState = ZBallState::Their;
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2), QString("zak 111 OurBest %1 TheirBest %2").arg(ourBestRobot).arg(theirBestRobot).toLatin1());
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000, PARAM::Field::PITCH_WIDTH / 2),"Enemy near ball",COLOR_RED);
                    return;
                }
            }
        }
    }
    else{
        // zak debug: solving problem where we consider ball ours when a robot is near the ball but the ball is actually held by opponent
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if (TaskMediator::Instance()->isGoalie(i)) continue;
            const MobileVisionT ball = pVision->ball();
            auto mine = pVision->ourPlayer(i);
            auto ourDist = (ball.Pos() - mine.Pos()).mod();
            auto ourDir = (ball.Pos() - mine.Pos()).dir();
            auto ourDirError = fabs(mine.Dir() - ourDir);
            auto enemy = pVision->theirPlayer(i);
            auto dist = (ball.Pos() - enemy.Pos()).mod();
            auto dir = (ball.Pos() - enemy.Pos()).dir();
            auto dir_error = fabs(enemy.Dir() - dir);

            if (pVision->ourPlayer(i).Valid() && ourDist < 150 && ourDirError < PARAM::Math::PI / 4){
                closeFlag = true;
                // normalization
                ourDist /= 150;
                ourDirError /= PARAM::Math::PI / 4;
                if(ourDist + ourDirError < ourBestDist + ourBestDirErr){
                    ourBestDist = ourDist;
                    ourBestDirErr = ourDirError;
                    ourBestRobot = i;
                }
            }
            if (pVision->theirPlayer(i).Valid() && dist < 150 && dir_error < PARAM::Math::PI / 4){
                closeFlag = true;
                // normalization
                dist /= 150;
                dir_error /= PARAM::Math::PI / 4;
                if(dist + dir_error < theirBestDist + theirBestDirErr){
                    theirBestDist = dist;
                    theirBestDirErr = dir_error;
                    theirBestRobot = i;
                }
            }
        }

        if(closeFlag){
            if(theirBestDist < PARAM::Vehicle::V2::PLAYER_SIZE){
                ballState = ZBallState::Their;
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2), QString("zak 555 OurBest %1 TheirBest %2").arg(ourBestRobot).arg(theirBestRobot).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000, PARAM::Field::PITCH_WIDTH / 2),"They held ball",COLOR_ORANGE);
                return;
            }
            if(ourBestDist + ourBestDirErr < theirBestDist + theirBestDirErr - ourDiff){
                ballState = ZBallState::Our;
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2), QString("zak 333 OurBest %1 TheirBest %2").arg(ourBestRobot).arg(theirBestRobot).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000, PARAM::Field::PITCH_WIDTH / 2),"We near ball",COLOR_CYAN);
                return;
            }
            else{
                ballState = ZBallState::Their;
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2), QString("zak 111 OurBest %1 TheirBest %2").arg(ourBestRobot).arg(theirBestRobot).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000, PARAM::Field::PITCH_WIDTH / 2),"Enemy near ball",COLOR_RED);
                return;
            }
        }
        else{
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000, PARAM::Field::PITCH_WIDTH / 2 + 200),"No enemy near ball",COLOR_WHITE);
        }
    }

    /*for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        const MobileVisionT ball = pVision->ball();
        auto mine = pVision->ourPlayer(i);

        if (!pVision->ourPlayer(i).Valid()) continue;

        auto ourDist = (ball.Pos() - mine.Pos()).mod();
        auto ourDir = (ball.Pos() - mine.Pos()).dir();
        auto ourDirError = fabs(mine.Dir() - ourDir);        

        if (ourDist < 150 && ourDirError < PARAM::Math::PI / 4){
            ourBestInterRobot = i;
            ballState = ZBallState::Our;
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2), QString("dhz 333 OurBest %1 TheirBest %2").arg(ourBestInterRobot).arg(theirBestInterRobot).toLatin1());
            return;
        }
    }

    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
           auto enemy = pVision->theirPlayer(i);
           const MobileVisionT ball = pVision->ball();
           if (!pVision->theirPlayer(i).Valid()) continue;

           auto dist = (ball.Pos() - enemy.Pos()).mod();
           auto dir = (ball.Pos() - enemy.Pos()).dir();
           auto dir_error = fabs(enemy.Dir() - dir);
           if (dist < 150 && dir_error < PARAM::Math::PI / 4){
               ballState = ZBallState::Their;
               theirBestInterRobot = i;
               GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2), QString("dhz 111 OurBest %1 TheirBest %2").arg(ourBestInterRobot).arg(theirBestInterRobot).toLatin1());
               return;
           }
    }*/
    if(our)
        ballState = ZBallState::Our;
    else if(their)
        ballState = ZBallState::Their;
    else if(ourKeep)
        ballState = (ballState == ZBallState::Our ? ZBallState::Our : ZBallState::Both);
    else if(theirKeep)
        ballState = (ballState == ZBallState::Their ? ZBallState::Their : ZBallState::Both);
    else
        ballState = ZBallState::Both;

    if(ballState == ZBallState::Our && ourBestTime < TIME_FOR_JUDGE_HOLDING)
        ballState = ZBallState::OurHolding;
    if(ballState == ZBallState::Their && theirBestTime < TIME_FOR_JUDGE_HOLDING)
        ballState = ZBallState::TheirHolding;
    if(ballState == ZBallState::Both && (ourBestTime < TIME_FOR_JUDGE_HOLDING || theirBestTime < TIME_FOR_JUDGE_HOLDING))
        ballState = ZBallState::BothHolding;


    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2+20), QString("OurBest %1 %2 %3 TheirBest %4 %5 %6").arg(ourBestRobot).arg(ourBestMode ? "CHASE" : "INTER").arg(ourBestTime,3,'f',2).arg(theirBestRobot).arg(theirBestMode ? "CHASE" : "INTER").arg(theirBestTime,3,'f',2).toLatin1());
    GDebugEngine::Instance()->gui_debug_msg(  // 检查leader错配原因，mly
        CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2 - 40),
        QString("BestInter new:%1 t:%2 last:%3 t:%4")
            .arg(ourBestRobot)
            .arg(ourInterTime[ourBestRobot], 0, 'f', 2)
            .arg(ourLastBestRobot)
            .arg(ourInterTime[ourLastBestRobot], 0, 'f', 2)
            .toLatin1(),
        ourBestRobot == ourLastBestRobot ? COLOR_WHITE : COLOR_CYAN
    );
    //    if(bothHolding)
//        ballState = ZBallState::BothHolding;
//    else if(ourHolding)
//        ballState = ZBallState::OurHolding;
//    else if(theirHolding)
//        ballState = ZBallState::TheirHolding;

    // possession rate calculation
    static long long possessionTime = 0;
    static long long notpossessionTime = 0;
    std::string curRefMsg = pVision->getCurrentRefereeMsg();
    if((curRefMsg != "GameHalt" && curRefMsg != "GameStop" && curRefMsg != "GameHalt" && curRefMsg != "TheirBallPlacement" && curRefMsg != "OurBallPlacement") || curRefMsg == "") {
        if(ballState == ZBallState::Our || ballState == ZBallState::OurHolding) {
            possessionTime += 1;
        }
        else if(ballState == ZBallState::Their || ballState == ZBallState::TheirHolding) {
            notpossessionTime += 1;
        }
    }
    double possessionRate = (double)possessionTime / (possessionTime + notpossessionTime);

    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2-150), QString("possession Rate %1").arg(possessionRate,3,'f',2).toLatin1());

    ourLastBestRobot = ourBestRobot;

    // ballstate filter, currently useless
    // static int theirCount = 0;
    // static int ourCount = 0;

    // const int MAX_COUNT = 10;

    // if(ballState == ZBallState::Their || ballState == ZBallState::TheirHolding) {
    //     theirCount++;
    //     ourCount = 0;
    // }
    // else if(ballState == ZBallState::Our || ballState == ZBallState::OurHolding) {
    //     ourCount++;
    //     theirCount = 0;
    // }
    // else {
    //     ourCount = 0;
    //     theirCount = 0;
    // }

    // if(theirCount > MAX_COUNT) {
    //     ballState = ballState == ZBallState::Their ? ZBallState::Their : ZBallState::TheirHolding;
    // }
    // else if(ourCount > MAX_COUNT) {
    //     ballState = ballState == ZBallState::Our ? ZBallState::Our : ZBallState::OurHolding;
    // }
    // else {
    //     ballState = ballState == ZBallState::Both ? ZBallState::Both : ZBallState::BothHolding;
    // }

    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2-800), QString("theirCount %1").arg(theirCount).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, PARAM::Field::PITCH_WIDTH / 2-1000), QString("ourCount %1").arg(ourCount).toLatin1());

}

void SkillUtils::updateTheirGoalie(const CVisionModule* pVision) {
    const static CGeoPoint GOAL_CENTER(PARAM::Field::PITCH_LENGTH/2,0);
    double min_dist = 999999;
    bool in_penalty = false;
    theirGoalie = -1;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        auto enemy_pos = pVision->theirPlayer(i).Pos();
        auto dist = (GOAL_CENTER-enemy_pos).mod();
        if(Utils::InTheirPenaltyArea(enemy_pos,0)){
            dist -= 1000;//by wangzai
        }
        if(min_dist > dist){
            theirGoalie = i;
            min_dist = dist;
        }
    }
}

double SkillUtils::getOurBestInterTime() {
    return getOurInterTime(ourBestInterRobot);
}

double SkillUtils::getTheirBestInterTime() {
    return getTheirInterTime(theirBestInterRobot);
}

int SkillUtils::getOurBestPlayer() {
    // return ourBestInterRobot;
    return ourBestRobot;
    // return ourBestRobot_holding;
}

int SkillUtils::getTheirBestPlayer() {
    // return theirBestInterRobot;
    return theirBestRobot;
}
int SkillUtils::getTheirGoalie(){
    return theirGoalie;
}
int SkillUtils::getTheirHoldingPlayer(){
    return holdBallEnemy;
}
// CANNOT USE!!!!!!!
// CANNOT USE!!!!!!!
// CANNOT USE!!!!!!!
double SkillUtils::getImmortalRushTime(const CVisionModule *pVision, int robotNum, CGeoPoint targetPos, double targetDir) {
    PlayerVisionT me = pVision->ourPlayer(robotNum);
    int mode = 0;
    if ((me.Pos() - targetPos).mod() < 150) { //almost arrived
        mode = 3;
    } else if ((me.Pos() - targetPos).mod() > 200 && Utils::Normalize(me.Dir() - (me.Pos() - targetPos).dir()) > 0.5) {
        mode = 1;
    } else {
        mode = 2;
    }
    return calcImmortalTime(pVision, robotNum, targetPos, targetDir, mode);
}


CGeoPoint SkillUtils::getMarkingPoint (CGeoPoint markingPos, CVector markingVel, double aMax, double dMax, double aRotateMax, double vMax, CGeoPoint protectPos) {
    if(markingVel.mod() == 0) {
        CVector defDirec = protectPos - markingPos;
        CGeoPoint runPoint = markingPos + defDirec * 0.3;
        return runPoint;
    }
    CVector adjustDirec = protectPos - markingPos;
    CVector D2T_Direc = adjustDirec / adjustDirec.mod();

    double safetyDistL, safetyDistS;
//    if(markingVel * D2T_Direc > 0) {
//        safetyDistL = PARAM::Vehicle::V2::PLAYER_SIZE * (markingVel * D2T_Direc / vMax * 8); //前向安全距离
//        safetyDistS = PARAM::Vehicle::V2::PLAYER_SIZE * (markingVel * D2T_Direc / vMax * 8); //侧向安全距离
//    }
//    else {
    safetyDistL = safetyDistS = PARAM::Vehicle::V2::PLAYER_SIZE * 4;
//    }

    double stopDist = markingVel.mod2() / (2 * dMax);
    double stopTime = markingVel.mod() / dMax;
    double vM = markingVel.mod() + aMax * stopTime;
    double accDist;
    if(vM < vMax) {
        accDist = markingVel.mod() * stopTime + 0.5 * aMax * pow(stopTime, 2);
    } else
        accDist = (vMax * vMax - markingVel.mod2()) / (2 * aMax) + vMax * (stopTime - (vMax - vM) / aMax);

    CVector velDirec = markingVel / markingVel.mod();
    CVector direc1(velDirec.y(), -velDirec.x());
    CVector direc2 = -direc1;
    double R = markingVel.mod2() / aRotateMax;
    double theta1 = markingVel.mod() * stopTime / R;

    CVector direcToTarget = protectPos - markingPos;
    CGeoPoint stopPoint = markingPos + velDirec * stopDist;
    CGeoPoint appPoint = stopPoint + direcToTarget * 0.3;
    CGeoPoint accPoint = markingPos + velDirec * accDist;
    CGeoPoint leftPoint = markingPos + direc1 * R * (1 - cos(theta1)) + velDirec * R * sin(theta1);
    CGeoPoint rightPoint = markingPos + direc2 * R * (1 - cos(theta1)) + velDirec * R * sin(theta1);

    CGeoPoint runPoint;
    if(appPoint.dist(protectPos) < leftPoint.dist(protectPos)) {
        runPoint = appPoint.dist(protectPos) < rightPoint.dist(protectPos) ? stopPoint : rightPoint;
    } else {
        runPoint = leftPoint.dist(protectPos) < rightPoint.dist(protectPos) ? leftPoint : rightPoint;
    }
//根据不同的跑位点情况对跑位点进行安全距离修正；
    if(runPoint == stopPoint && runPoint.dist(markingPos) < safetyDistL)
        runPoint = runPoint + adjustDirec / adjustDirec.mod() * safetyDistL;
    else if(runPoint.dist(markingPos) < safetyDistS)
        runPoint = runPoint + adjustDirec / adjustDirec.mod() * safetyDistS;

    //处理被防守车往反方向运动的情况
    direc1 = runPoint - markingPos;
    direc2 = protectPos - markingPos;
    if(direc1 * direc2 / (direc1.mod() * direc2.mod()) < 0) {
        if(direc2.mod() > PARAM::Vehicle::V2::PLAYER_SIZE * 4)
            runPoint = markingPos + direc2 / direc2.mod() * PARAM::Vehicle::V2::PLAYER_SIZE * 16;
        else
            runPoint = markingPos + direc2 * 0.5;
    }

    return runPoint;
}

std::optional<double> SkillUtils::holdBallDir(const CVisionModule *pVision, int robotNum, double targetAngle){
    static const int DIS_THRESHOLD = 800;
    static const int FOCUS_DIST = 400;
    static const int CLOSE_DIST = 200;
    // 计算多人包夹时的角度
    double sum_x = 0,sum_y = 0;
    double coeff = 0;
    double single_coeff = 0;
    bool needDir = false;
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    for(int i=0; i<PARAM::Field::MAX_PLAYER; i++){
        if(!pVision->theirPlayer(i).Valid()) continue;
        if(pVision->theirPlayer(i).Pos().dist(me.Pos()) > DIS_THRESHOLD) continue;
        const PlayerVisionT& enemy = pVision->theirPlayer(i);
        CVector enemy2me = me.Pos() - enemy.Pos();
        CVector me2enemy = enemy.Pos() - me.Pos();
        if(std::abs(Utils::Normalize(me2enemy.dir()-targetAngle))>M_PI/4) continue;
        needDir = true;

        GDebugEngine::Instance()->gui_debug_line(me.Pos(),enemy.Pos(),COLOR_YELLOW);

        single_coeff = (FOCUS_DIST-CLOSE_DIST)*(FOCUS_DIST-CLOSE_DIST)/std::max(10.0,(enemy2me.mod()-CLOSE_DIST));
        sum_x += single_coeff*enemy2me.x();
        sum_y += single_coeff*enemy2me.y();
        coeff += single_coeff;
    }
    if(!needDir) return std::nullopt;
    return std::atan2(sum_y,sum_x);
}

bool SkillUtils::predictedInterTimeV2(const CVector ballVel, const CGeoPoint ballPos, const PlayerVisionT me, CGeoPoint& interceptPoint, double& interTime, double responseTime) {
    double ballAcc = FRICTION / 2;//球减速度
    double ballArriveTime = 0;
    double meArriveTime = 99999;
    double testBallLength = 0;//球移动距离
    CGeoPoint testPoint = ballPos;
    double testVel = ballVel.mod();
    double max_time = ballVel.mod() / ballAcc;
    CGeoLine ballLine(ballPos, ballVel.dir());
    CGeoPoint ballLineProjection = ballLine.projection(me.Pos());
    CVector projection2me = me.Pos() - ballLineProjection;

    double width = projection2me.mod() < PARAM::Vehicle::V2::PLAYER_SIZE ? projection2me.mod() : PARAM::Vehicle::V2::PLAYER_SIZE;
    for (ballArriveTime = 0; ballArriveTime < max_time; ballArriveTime += DELTA_T ) {
        testVel = ballVel.mod() - ballAcc * ballArriveTime; //v_0-at
        testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (ballVel.mod() + testVel) * ballArriveTime / 2; //梯形法计算球移动距离
        testPoint = ballPos + Utils::Polar2Vector(testBallLength, ballVel.dir());
        meArriveTime = predictedTime(me, testPoint + Utils::Polar2Vector(width, projection2me.dir()));//我到截球点的时间
        if(meArriveTime < 0.15) meArriveTime = 0;
        if (!Utils::IsInField(testPoint) || (meArriveTime + responseTime) < ballArriveTime) {
            break;
        }
    }
    interceptPoint = testPoint;//截球点
    interTime = predictedTime(me, interceptPoint);//截球时间
    return true;
}

CGeoPoint SkillUtils::getZMarkingPos(const CVisionModule* pVision, const int robotNum, const int enemyNum, const int pri, const int flag){
    constexpr bool VERBOSE_MODE = false;
    if(VERBOSE_MODE) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, 1000 + 100 * robotNum), QString("robotNum = %1; enemyNum = %2; pri = %3; flag = %4").arg(robotNum).arg(enemyNum).arg(pri).arg(flag).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1500, -2400 + 200 * robotNum), QString("robNum = %1").arg(robotNum).toLatin1());
    }
    constexpr double MARKING_DIST_RATE = 0.8;
    bool half_field_mode = flag & PlayerStatus::AVOID_HALF_FIELD;
    const PlayerVisionT& enemy = pVision->theirPlayer(enemyNum);
    const MobileVisionT& ball = pVision->ball();

    CGeoPoint interceptPoint = getTheirInterPoint(enemyNum);
    // only enemyNum and ball vision
    double interDist = MARKING_DIST_RATE * (enemy.Pos() - interceptPoint).mod();
    // the distance of inter
    if(VERBOSE_MODE){
        GDebugEngine::Instance()->gui_debug_arc(interceptPoint, interDist, 0.0, 360.0, COLOR_ORANGE);
//        GDebugEngine::Instance()->gui_debug_line(me.Pos(),interceptPoint,COLOR_YELLOW);
//        GDebugEngine::Instance()->gui_debug_line(CGeoPoint(-600,0),interceptPoint,COLOR_YELLOW);
    }
    if (interDist < PARAM::Vehicle::V2::PLAYER_SIZE * 2 + 2)
        interDist = PARAM::Vehicle::V2::PLAYER_SIZE * 2 + 2;

    CVector point2goal = Utils::Polar2Vector(interDist, (CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, 0)- interceptPoint).dir());
    CGeoPoint markingPos = interceptPoint + point2goal;
    if(! enemy.Valid()){
        markingPos = CGeoPoint(-150*10 - 30*10*pri, 0);
        return markingPos;
    }
    auto inter2ball = ball.RawPos() - interceptPoint;
    // the type is CVector
    bool noPoint = false;
    bool havePoint = false;
    double sign = Utils::Normalize(point2goal.dir() - inter2ball.dir()) > 0 ? -1 : 1;
    if(VERBOSE_MODE) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000, 1000), QString("point2goal.dir = %1").arg(point2goal.dir()).toLatin1(), COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000, 1200), QString("inter2ball.dir = %1").arg(inter2ball.dir()).toLatin1(), COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000, 1400), QString("sign = %1").arg(sign).toLatin1(), COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_x(interceptPoint, COLOR_YELLOW);
    }
    for (double test_dist = point2goal.mod(); test_dist > PARAM::Vehicle::V2::PLAYER_SIZE * 2; test_dist -= point2goal.mod()/10){
        if(havePoint) break;
        int cnt = 0;
        for(double test_dir = point2goal.dir(); cnt < 9; test_dir = Utils::Normalize(test_dir - sign*Utils::Normalize(point2goal.dir() - inter2ball.dir())/10)){
            cnt ++;
            if(havePoint) break;
            auto test_point = interceptPoint + Utils::Polar2Vector(test_dist, test_dir);
            if(Utils::InOurPenaltyArea(test_point, PARAM::Vehicle::V2::PLAYER_SIZE) || Utils::InTheirPenaltyArea(markingPos, PARAM::Vehicle::V2::PLAYER_SIZE)) continue;
            if(!Utils::IsInField(test_point, PARAM::Vehicle::V2::PLAYER_SIZE)) continue;

            if(VERBOSE_MODE) GDebugEngine::Instance()->gui_debug_x(test_point, COLOR_WHITE);
            if(VERBOSE_MODE) GDebugEngine::Instance()->gui_debug_arc(test_point, 5*10, 0.0f, 360.0f, COLOR_WHITE);
            noPoint = false;
            for(int i =0; i<PARAM::Field::MAX_PLAYER; i++){
                if((i)==robotNum) continue;
                if(!pVision->ourPlayer(i).Valid()) continue;
                if((test_point - pVision->ourPlayer(i).RawPos()).mod() < PARAM::Vehicle::V2::PLAYER_SIZE * 2 + 2*10){
                    noPoint = true;
                    bool isMarking = TaskMediator::Instance()->isMarking(i);
                    if((isMarking && !TaskMediator::Instance()->isMarking(robotNum)) ||
                            ((isMarking && TaskMediator::Instance()->isMarking(robotNum)) &&
                             (pVision->ourPlayer(i).Pos() - pVision->ourPlayer(robotNum).Pos()).mod() >= PARAM::Vehicle::V2::PLAYER_SIZE * 2 + point2goal.mod()/10.0)) noPoint = false;
                    if(VERBOSE_MODE) GDebugEngine::Instance()->gui_debug_arc(pVision->ourPlayer(i).RawPos(), 10*10, 0.0f, 360.0f, COLOR_CYAN);
                    break;
                }
            }
            if(!noPoint){
                markingPos = test_point;
                noPoint = false;
                havePoint = true;
                break;
            }
        }
    }
    if(VERBOSE_MODE){
        GDebugEngine::Instance()->gui_debug_x(markingPos, COLOR_PURPLE);
        GDebugEngine::Instance()->gui_debug_arc(markingPos, 140, 0.0f, 360.0f, COLOR_PURPLE);
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if(TaskMediator::Instance()->isMarking(i))GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000, 2000 + 100 * i), QString("%1 -> MARKING").arg(i).toLatin1(), COLOR_GREEN);
            else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000, 2000 + 100 * i), QString("%1 -> NONE").arg(i).toLatin1(), COLOR_RED);
        }
    }

    //防止车出场
    if (!Utils::IsInField(markingPos, PARAM::Vehicle::V2::PLAYER_SIZE * 2))
        markingPos = Utils::MakeInField(markingPos, PARAM::Vehicle::V2::PLAYER_SIZE * 2);
    //防止车进入禁区
    if (Utils::InOurPenaltyArea(markingPos, PARAM::Vehicle::V2::PLAYER_SIZE * 2)){
        CGeoLine markingLine = CGeoLine(markingPos, enemy.Pos());
        double buffer = PARAM::Vehicle::V2::PLAYER_SIZE;
        CGeoRectangle penalty= CGeoRectangle(CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::PENALTY_AREA_WIDTH / 2 - buffer), CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2 + PARAM::Field::PENALTY_AREA_DEPTH+buffer, PARAM::Field::PENALTY_AREA_WIDTH / 2+buffer));
        CGeoLineRectangleIntersection intersection = CGeoLineRectangleIntersection(markingLine, penalty);
        auto point1 = intersection.point1();
        auto point2 = intersection.point2();
        double p1_l = (point1 - enemy.Pos()).mod();
        double p2_l = (point2 - enemy.Pos()).mod();
        if(p1_l < p2_l){
            if(fabs(point1.x()) > 1e-4  && fabs(point1.y()) > 1e-4) markingPos = point1;
            else markingPos = Utils::MakeOutOfOurPenaltyArea(markingPos, buffer);
        }
        else{
            if(fabs(point2.x()) > 1e-4 && fabs(point2.y()) > 1e-4) markingPos = point2;
            else markingPos = Utils::MakeOutOfOurPenaltyArea(markingPos, buffer);
        }
    }

    //防止禁区前车挤车,绕前marking
    if ((markingPos - enemy.Pos()).mod() < 23 * 10)
        markingPos = enemy.Pos() + Utils::Polar2Vector(20 * 10, (ball.Pos()- enemy.Pos()).dir());

    if(VERBOSE_MODE){
        GDebugEngine::Instance()->gui_debug_line(enemy.Pos(),ball.Pos(),COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_line(enemy.Pos(),CGeoPoint(-PARAM::Field::PITCH_LENGTH/2.0,0),COLOR_CYAN);
    }
    if(half_field_mode){
        if(markingPos.x() > -15 * 10) markingPos.setX(-15 * 10);
    }

    return markingPos;
}


void SkillUtils::generatePredictPos(const CVisionModule* pVision) {
    double maxPredictTime = 0.5;
    for(int idx = 0; idx < PARAM::Field::MAX_PLAYER; idx++) {
        if(pVision->theirPlayer(idx).Valid()) {
            CGeoPoint predictPos;
            double predictTime = theirInterTime[idx] < maxPredictTime ? theirInterTime[idx] : maxPredictTime;
            predictTheirPos(pVision, idx, predictPos, predictTime);
            theirPredictPos[idx] = predictPos;

            // record acceleration
            theirLastAcc[idx] = pVision->theirPlayer(idx).Acc();
        }
    }
}

// roughly predict their pos, assume that their acceleration remains constant
bool SkillUtils::predictTheirPos(const CVisionModule* pVision, int robotNum, CGeoPoint& predictPos, double predictTime) {
    const PlayerVisionT& enemy = pVision->theirPlayer(robotNum);
    if (!enemy.Valid()) return false;
    const CVector enemyVel = enemy.Vel();
    const CGeoPoint enemyPos = enemy.Pos();
    const double enemyDir = enemy.Dir();
    const CVector enemyAcc = enemy.Acc();

    // calculate jerk
    const double frameRate = 73;
    const CVector enemyJerk = (enemyAcc - theirLastAcc[robotNum]) * frameRate;

    double v0t_x = enemyVel.x() * predictTime * (isSimulation ? 1000 : 1);
    double v0t_y = enemyVel.y() * predictTime * (isSimulation ? 1000 : 1);
    double at2_x = enemyAcc.x() * predictTime * predictTime * (isSimulation ? 1000 : 1);
    double at2_y = enemyAcc.y() * predictTime * predictTime * (isSimulation ? 1000 : 1);

    // physical formula: x = x0 + v0 * t + 0.5 * a * t^2
    // double predict_x = enemyPos.x() + enemyVel.x() * predictTime + 0.5 * enemyAcc.x() * predictTime * predictTime/*  + 1.0 / 6.0 * enemyJerk.x()*1000 * predictTime * predictTime * predictTime */;
    // double predict_y = enemyPos.y() + enemyVel.y() * predictTime + 0.5 * enemyAcc.y() * predictTime * predictTime/*  + 1.0 / 6.0 * enemyJerk.y()*1000 * predictTime * predictTime * predictTime */;
    double predict_x = enemyPos.x() + v0t_x + 0.5 * at2_x;
    double predict_y = enemyPos.y() + v0t_y + 0.5 * at2_y;


    predictPos = CGeoPoint(predict_x, predict_y);

    // debug
    if(false) {
        GDebugEngine::Instance()->gui_debug_line(enemyPos, predictPos, COLOR_YELLOW);
        // GDebugEngine::Instance()->gui_debug_arc(predictPos, 10, 0.0f, 360.0f, COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_x(predictPos, COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_msg(predictPos, QString("vel:%1, acc:%2").arg(enemyVel.mod()).arg(enemyAcc.mod()).toLatin1(), COLOR_YELLOW);
    }

    return true;
}


/* --------------------------- chase ball prediction --------------------------- */

void SkillUtils::generateChaseInformation(const CVisionModule* pVision) {
    for(int robotNum = 0; robotNum < PARAM::Field::MAX_PLAYER; robotNum++) {
        predictedTheirChaseTime(pVision, robotNum, theirChasePoint[robotNum], theirChaseTime[robotNum]);
        // predictedChaseTime(pVision, robotNum, theirChasePoint[robotNum], theirChaseTime[robotNum]);
    }
    for(int robotNum = 0; robotNum < PARAM::Field::MAX_PLAYER; robotNum++) {
        predictedChaseTime(pVision, robotNum, ourChasePoint[robotNum], ourChaseTime[robotNum], ourResponseTime);
    }
    return;
}

bool SkillUtils::predictedChaseTime(const CVisionModule* pVision, int robotNum, CGeoPoint& chasePoint, double& chaseTime, double responseTime) {
    const MobileVisionT ball = pVision->ball();//获得球
    const PlayerVisionT me = pVision->ourPlayer(robotNum);//获得车
    static const double ballAcc = FRICTION / 2;//球减速度

    CVector me2ball = ball.RawPos() - me.Pos();//车到球的向量

    double angleDiff = fabs(Utils::Normalize(me2ball.dir() - ball.Vel().dir()));

    responseTime = (1 - cos(angleDiff)) / 2 * responseTime;

    if (!me.Valid()) {//车不存在
        chaseTime = 99999;
        chasePoint = CGeoPoint(99999, 99999);
        return false;
    }

    if(ball.Vel().mod() < 300 || me2ball.mod() < 200) {
        chasePoint = ball.RawPos();//截球点
        chaseTime = predictedTime(me, chasePoint, ball.Vel())+detourCost(pVision, robotNum);//截球时间
        if(DEBUG_CHASE)GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(-500,200), QString("chaseTime: %1").arg(chaseTime).toLatin1(), COLOR_GREEN);
        return true;
    }

    double ballArriveTime = 0;
    double meArriveTime = 9999;
    double meArriveTimeLast = 9999;
    bool lastPointValid = false;
    double testBallLength = 0;//球移动距离
    double acc = FRICTION / 2;
    CGeoPoint testPoint = ball.Pos();
    CGeoPoint testPointLast = ball.Pos();
    CGeoPoint bestPoint(99999, 99999);
    double bestTime = 99999;
    double testVel = ball.Vel().mod();
    CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
    double max_time = (ball.Vel().mod()) / acc;
    // if(useBallModelV2)BallModelV2::instance()->ballArrivingTime(pVision, BallModelV2::instance()->getFinalPos(pVision), max_time);
    int debug_cnt = 0;
    std::vector<CGeoPoint> available_points;
    std::vector<CGeoPoint> solutions;
    double chase_t,obsTime,detourTime;
    double best_chase_t, best_detourTime, best_obsTime; //only for debug
    for(ballArriveTime = 0;ballArriveTime < max_time; ballArriveTime += 0.4*min(DELTA_T,max_time/100)) {
        // testVel = BallModel::instance()->flatMoveVel(ball.Vel().mod(), ballArriveTime);
        // testBallLength = BallModel::instance()->flatMoveDist(ball.Vel(), ballArriveTime);
        testVel = ball.Vel().mod() - acc * ballArriveTime; //v_0-at 末速度
        testBallLength = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法计算球移动距离

        // if(useBallModelV2){
        //     testVel = BallModelV2::instance()->flatMoveVel(ball.Vel().mod(), ballArriveTime);
        //     testBallLength = BallModelV2::instance()->flatMoveDist(ball.Vel(), ballArriveTime);
        // }
        testPoint = ball.Pos() + Utils::Polar2Vector(testBallLength, ball.Vel().dir());
        CVector me2testPoint = testPoint - me.RawPos();
        CVector getBallVelVec = testVel * 1.2 * ball.Vel().unit();//车到截球点的速度

        CVector x = me.Pos() - testPoint;
        CVector v = (me.Vel().mod() < 2.5*10) ? CVector(0, 0) : me.Vel();
        double time;
        CVector a;
        double time_acc, time_dec, time_flat;
        double inter_predict_factor = ZSS::ZParamManager::instance()->value("GetBall/interPredictFactor",QVariant(1.0)).toDouble();
        double pre_acc_factor = ZSS::ZParamManager::instance()->value("CGotoPositionV2/pre_acc_factor",QVariant(1.5)).toDouble();
        double accel_factor = pre_acc_factor;
        if(isSimulation) {
            accel_factor = 1.5;
            inter_predict_factor = 0.8;
        }
        compute_motion_2d(x, v, getBallVelVec,
                        RUSH_MAX_ACC,
                        RUSH_MAX_DEC,
                        RUSH_MAX_SPEED,
                        accel_factor,
                        accel_factor,
                        a, time, time_acc, time_dec, time_flat, ACCURATE);

        chase_t = time*inter_predict_factor;    // 1.25

        detourTime = detourCost(pVision, robotNum);
        obsTime = ObsTimeOffset(pVision, robotNum, me.Pos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE, (testPoint - me.Pos()).dir()), testPoint, 100, true);
        meArriveTime = chase_t + detourTime + obsTime;//我到截球点的时间
        // debug
        // debug_cnt++;
        // if(DEBUG_CHASE && robotNum==MessiDecisionNew::Instance()->getLeaderNum()) {
        //     if(debug_cnt % 15 == 0) {
        //         // GDebugEngine::Instance()->gui_debug_msg(testPoint, QString("ballArriveTime: %1").arg(ballArriveTime).toLatin1(), COLOR_YELLOW);
        //         // GDebugEngine::Instance()->gui_debug_msg(testPoint + CVector(0, 200), QString("meArriveTime: %1").arg(meArriveTime).toLatin1(), COLOR_YELLOW);
        //         // GDebugEngine::Instance()->gui_debug_msg(testPoint + CVector(0, 400), QString("detourCost: %1").arg(detourCost(pVision, robotNum)).toLatin1(), COLOR_YELLOW);
        //         GDebugEngine::Instance()->gui_debug_msg(testPoint+CVector(0, 50), QString("t: %1 %2 %3 %4 %5 %6").arg(ballArriveTime,0,'f',2).arg(meArriveTime,0,'f',2).arg(detourCost(pVision, robotNum),0,'f',2).arg(time_acc,0,'f',2).arg(time_dec,0,'f',2).arg(time_flat,0,'f',2).toLatin1(), COLOR_YELLOW, 0, 45);
        //         GDebugEngine::Instance()->gui_debug_x(testPoint, COLOR_YELLOW);
        //     }
        // }


        // if(me.Vel().mod() > 1500 /*&& projection2me.mod() < 2*PARAM::Vehicle::V2::PLAYER_SIZE*/ && me2testPoint.mod() < 3*PARAM::Vehicle::V2::PLAYER_SIZE) meArriveTime = 0;
        //如果球出界，停止扫球线 
        if (!Utils::IsInField(testPoint)) { 
            testPoint = testPointLast;
            meArriveTime = meArriveTimeLast;
            bestPoint = testPoint;
            bestTime = meArriveTime + responseTime;
            best_chase_t = chase_t;
            best_detourTime = detourTime;
            best_obsTime = obsTime;
            break;
        }
        //如果球进入禁区，不立即停止扫球线，因为可能滚出禁区
        if ((!Utils::InOurPenaltyArea(me.Pos(), 0)&&(Utils::InOurPenaltyArea(testPoint, 0)))||Utils::InTheirPenaltyArea(testPoint, 0)){ 
            testPoint = testPointLast;
            meArriveTime = meArriveTimeLast;
            continue;
        }

        bool curPointValid = false;
        if (abs((meArriveTime + responseTime) - ballArriveTime) < 0.05 && (me2testPoint.theta(a) < PARAM::Math::PI / 2 || a.mod() == 0)) {
            // break;
            bestPoint = testPoint;
            bestTime = meArriveTime + responseTime;
            best_chase_t = chase_t;
            best_detourTime = detourTime;
            best_obsTime = obsTime;
            available_points.push_back(testPoint);
            curPointValid = true;

            // GDebugEngine::Instance()->gui_debug_x(testPoint, COLOR_CYAN);
        }

        // if (curPointValid && !lastPointValid) {
        //     // calculate mean point
        //     double sum_x = 0;
        //     double sum_y = 0;
        //     for (auto& point : available_points) {
        //         sum_x += point.x();
        //         sum_y += point.y();
        //     }
        //     CGeoPoint meanPoint(sum_x / available_points.size(), sum_y / available_points.size());
        //     solutions.push_back(meanPoint);
        //     available_points.clear();
        // }

        testPointLast = testPoint;
        meArriveTimeLast = meArriveTime;
        lastPointValid = curPointValid;

    }

    // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, -200), QString("s: %1 %2").arg(debug_cnt).arg(responseTime).toLatin1(), COLOR_YELLOW, 0);
    // GDebugEngine::Instance()->gui_debug_msg(bestPoint, QString("bestTime: %1").arg(bestTime).toLatin1(), COLOR_YELLOW, 0);

    // chasePoint = testPoint;
    // chaseTime = meArriveTime + responseTime;

    chasePoint = bestPoint == CGeoPoint(99999, 99999) ? chasePoint : bestPoint;
    chaseTime = bestTime == 99999 ? chaseTime : bestTime;
    if(DEBUG_CHASE)GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(-500,200), QString("chaseTime: %1").arg(chaseTime).toLatin1(), COLOR_GREEN);
    if(DEBUG_CHASE)GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(-500,600), QString("%1 %2 %3").arg(best_chase_t, 0, 'f', 2).arg(best_detourTime, 0, 'f', 2).arg(best_obsTime, 0, 'f', 2).toLatin1(), COLOR_GREEN);

    // old version: use iterative method to predict chase time
    // double init_chase_t = me2ball.mod() / 800;  // init chase time
    // double chase_t = init_chase_t;
    // double last_chase_t = 0;
    // double init_ball_run_dist = 0;
    // int iterate_time = 10;   // for test: 10
    // CGeoPoint predictPoint;

    // for(int i=0;i < iterate_time;i++) {
    //     // compute ball position after chase_t using ball model
    //     double ball_run_dist = BallModel::instance()->flatMoveDist(ball.Vel(), chase_t);
    //     double ball_vel = BallModel::instance()->flatMoveVel(ball.Vel().mod(), chase_t);
    //     CVector ballVelVec = Utils::Polar2Vector(ball_vel, ball.Vel().dir());
    //     predictPoint = ball.RawPos() + Utils::Polar2Vector(ball_run_dist, ball.Vel().dir());

    //     if(i == 0) init_ball_run_dist = ball_run_dist;

    //     CVector getBallVelVec = ballVelVec * 1.2;    // can be little faster than ball when reach the ball

    //     chase_t = predictedTime(me, predictPoint, getBallVelVec) + detourCost(pVision, robotNum);

    //     if((ball_run_dist / init_ball_run_dist < 1.0 / 3.0 || ball_run_dist < 100 || chase_t < init_chase_t / 10) && ball.Vel().mod() > 300 && me2ball.mod() > 300) {
    //         if(last_chase_t == 0) chase_t = me2ball.mod() / 800;
    //         else chase_t = last_chase_t;
    //         ball_run_dist = BallModel::instance()->flatMoveDist(ball.Vel(), chase_t);
    //         predictPoint = ball.RawPos() + Utils::Polar2Vector(ball_run_dist, ball.Vel().dir());
    //         break;
    //     }

    //     last_chase_t = chase_t;

    //     // debug
    //     if(DEBUG_CHASE && robotNum==MessiDecisionNew::Instance()->getLeaderNum()) {
    //         GDebugEngine::Instance()->gui_debug_msg(predictPoint, QString("%1").arg(i).toLatin1(), COLOR_YELLOW);
    //         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,200) + CVector(0, 200*i), QString("chase_t: %1").arg(chase_t).toLatin1(), COLOR_YELLOW);
    //         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,200) + CVector(0, 200*i), QString("ball_run_dist: %1").arg(ball_run_dist).toLatin1(), COLOR_YELLOW);
    //         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2500,200) + CVector(0, 200*i), QString("%1").arg(i).toLatin1(), COLOR_YELLOW);
    //     }
    // }

    // chasePoint = predictPoint;
    // chaseTime = chase_t + ObsTimeOffset(pVision, robotNum, me.Pos(), chasePoint, 200, true);

    // if(DEBUG_CHASE && robotNum==MessiDecisionNew::Instance()->getLeaderNum()) {
    //         GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 100), QString("chaseTime: %1").arg(chaseTime).toLatin1(), COLOR_YELLOW);
    //         GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 500), QString("detourCost: %1").arg(detourCost(pVision, robotNum)).toLatin1(), COLOR_YELLOW);
    // }

    return true;
}

double SkillUtils::detourCost(const CVisionModule* pVision, int robotNum, bool reverse) {
    auto me = pVision->ourPlayer(robotNum);
    auto ball = pVision->ball();
    CVector me2ball = ball.RawPos() - me.Pos();
    double angleDiff = fabs(Utils::Normalize(me2ball.dir() - ball.Vel().dir()));

    // mapping function: e^-r * (1-cosx)
    double cost;
    if(reverse) cost = exp(-me2ball.mod() / 4000) * (1 + cos(angleDiff));
    else cost = exp(-me2ball.mod() / 4000) * (1 - cos(angleDiff));

    return cost * 2;
}

bool SkillUtils::predictedTheirChaseTime(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime) {
    const MobileVisionT& ball = pVision->ball();//获得球
    const PlayerVisionT& me = pVision->theirPlayer(robotNum);//获得车
    static const double AVOID_DIST = PARAM::Vehicle::V2::PLAYER_SIZE;
    static const double ballAcc = FRICTION / 2;//球减速度
    if (!me.Valid()) {//车不存在
        interTime = 99999;
        interceptPoint = CGeoPoint(99999, 99999);
        return false;
    }
    //double maxArriveTime = 5;//车最多移动时间
    double ballArriveTime = 0;
    double meArriveTime = 999999;
    double testBallLength = 0;//球移动距离
    CGeoPoint testPoint = ball.Pos();
    double testVel = ball.Vel().mod();
    double max_time = ball.Vel().mod() / ballAcc;
    // if(useBallModelV2)BallModelV2::instance()->ballArrivingTime(pVision, BallModelV2::instance()->getFinalPos(pVision), max_time);
    for (ballArriveTime = 0; ballArriveTime < max_time; ballArriveTime += DELTA_T) {
        testVel = ball.Vel().mod() - ballAcc * ballArriveTime; //v_0-at
        testBallLength = (ball.Vel().mod() + testVel) * ballArriveTime / 2; //梯形法计算球移动距离
        // if(useBallModelV2){
        //     testVel = BallModelV2::instance()->flatMoveVel(ball.Vel().mod(), ballArriveTime);
        //     testBallLength = BallModelV2::instance()->flatMoveDist(ball.Vel(), ballArriveTime);
        // }
        testPoint = ball.Pos() + Utils::Polar2Vector(testBallLength, ball.Vel().dir()) + Utils::Polar2Vector(AVOID_DIST, (me.Pos() - testPoint).dir());
        meArriveTime = predictedTheirTime(me, testPoint);//我到截球点的时间
        CVector me2testPoint = testPoint - me.RawPos();
        if(me.Vel().mod() < 1500 && me2testPoint.mod() < 3*PARAM::Vehicle::V2::PLAYER_SIZE) meArriveTime = 0;
        if (!Utils::IsInField(testPoint) || (meArriveTime) < ballArriveTime) {
            break;
        }
    }
    interceptPoint = testPoint;//截球点
    interTime = std::max(ballArriveTime,predictedTheirTime(me, interceptPoint));//截球时间
    return true;
}


int interpolateColor(double value, double min, double max) {
    if (value < min) value = min;
    if (value > max) value = max;
    
    // Normalize value to range [0, 1]
    double normalized = (value - min) / (max - min);
    
    // Interpolate between blue (0, 0, 255) and red (255, 0, 0)
    int alpha = 0;
    int r = 255;
    int g = (int)(normalized * 255);
    // int b = (int)((1 - normalized) * 255);
    int b = 255;
    
    // Combine into a single integer RGB value
    // int rgb = (alpha << 24) | (r << 16) | (g << 8) | b;
    int rgb = (r << 24) | (g << 16) | (b << 8) | alpha;
    return rgb;
}

void SkillUtils::iteratePredictTime(const CVisionModule* pVision, CGeoPoint pos, CVector vel, double offset) {
    int predictMatLength = (int)(PARAM::Field::PITCH_LENGTH / offset);
    int predictMatWidth = (int)(PARAM::Field::PITCH_WIDTH / offset);
    double predict_mat[predictMatLength][predictMatWidth];

    int RGBvalue[8]= {25467101,252157154,249205173,200200169,131175155,22215683,222211140};

    static int rgb_step = 0;
    static int flag = 1;

    rgb_step += 1000 * flag;
    if(rgb_step > 254000 || rgb_step < 0) {
        flag = -flag;
    }

    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 1500), QString("rgb_step:%1").arg(rgb_step).toLatin1());

    for(int line = 0; line < predictMatLength; line++) {
        for(int row = 0; row < predictMatWidth; row++) {
            CGeoPoint predictPoint = CGeoPoint(line * offset - PARAM::Field::PITCH_LENGTH / 2, row * offset - PARAM::Field::PITCH_WIDTH / 2);
            double predictTime = predictedTime(pos, vel, predictPoint);
            predict_mat[line][row] = predictTime;

            // int debug_color_rgb = (int)(predictTime * 65535 / 4);
            double minPredictTime = 0.5;
            double maxPredictTime = 2.8;
            double rgb_rate = (predictTime - minPredictTime) / (maxPredictTime - minPredictTime);
            int base_rgb = 40000;
            if(rgb_rate < 0) rgb_rate = 0;
            if(rgb_rate > 1) rgb_rate = 1;
            // int debug_color_rgb = interpolateColor(predictTime, 1.0, maxPredictTime);
            // int debug_color_idx = (int)(predictTime / maxPredictTime * 7);
            // int debug_color_rgb = RGBvalue[debug_color_idx];
            // int debug_color_rgb = rgb_step;
            // int debug_color_rgb = 200200169;
            // int debug_color_rgb = 131175167;
            // int debug_color_rgb = 200199936 + base_rgb + rgb_rate * (255 - base_rgb);
            int debug_color_rgb = base_rgb + rgb_rate * (254000 - base_rgb);
            debug_color_rgb = (int)(debug_color_rgb / 1000) * 1000;
            GDebugEngine::Instance()->gui_debug_msg(predictPoint, QString("%1").arg(predictTime, 0, 'f', 2).toLatin1(), COLOR_USE_RGB, debug_color_rgb);
        }
    }
}


int SkillUtils::judgeOurGetBallMode(const CVisionModule* pVision, const int vecNum, const CGeoPoint targetPoint, const int lastGetBallMode, bool chip, bool needkick, bool wait_touch, bool rushMode, bool safeMode) {
    auto me = pVision->ourPlayer(vecNum);
    auto ball = pVision->ball();
    CGeoPoint interPoint = getOurInterPoint(vecNum);
    double interTime = getOurInterTime(vecNum);
    bool frared = RobotSensor::Instance()->IsInfraredOn(vecNum);
    int fraredOn = RobotSensor::Instance()->fraredOn(vecNum);
    int fraredOff = RobotSensor::Instance()->fraredOff(vecNum);
    CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
    CGeoPoint ballLineProjection = ballLine.projection(me.RawPos() + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, me.RawDir()));

    double me_ball_target_angle = fabs(Utils::Normalize((me.RawPos() - ball.RawPos()).dir() - (targetPoint - ball.RawPos()).dir())); // for retreat
    // default
    int getBallMode = GetBallModes::INTER;
    bool modeFixed = false; // 一些judge下锁定判断结果

    /************** forced judge *******************/
    if(!modeFixed && getTheirHoldingPlayer() != -1) {
        if((me.RawPos()-ball.RawPos()).mod()<2000) { // 原逻辑：只要对方拿球则进入robbery，但是会导致robbery和rush乱跳, mly
            getBallMode = GetBallModes::ROBBERY;
        } else {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 1700), QString("rush case0:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
            getBallMode = GetBallModes::RUSH;
        }
        modeFixed = true;
    }

    if(!modeFixed && (ball.Vel().mod() < MIN_BALL_MOVING_VEL || ((lastGetBallMode==STATIC || lastGetBallMode ==INTER) && fraredOff < 5))) {
        if(! ball.Valid()&& (me.RawPos()-ball.RawPos()).mod()<80 && !frared && rushMode){
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 1500), QString("rush case1:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
            getBallMode = RUSH;
        }
        getBallMode = rushMode ? RUSH : STATIC;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 1200), QString("rush case2:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
    //    getBallMode = STATIC;
        // CVector interPoint2target = targetPoint - interPoint;
        // double ballAngleDiff = fabs(Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - interPoint2target.dir()));
        // if(lastGetBallMode == INTER_TOUCH && fraredOn < 4 && ballAngleDiff < NORMAL_TOUCH_DIR * PARAM::Math::PI / 180){
        //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1200), QString("ITT case1:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
        //     getBallMode = CHASE;
        // }
        modeFixed = true;
    }

    if(!modeFixed && wait_touch) {
        getBallMode = GetBallModes::WAIT_TOUCH;
        modeFixed = true;
    }

    if(!modeFixed && USE_CHIPSOLVER) {
        if(isInFlyTime()) {
            getBallMode = GetBallModes::CHIP;
            modeFixed = true;
        }
    }


    // 一堆为retreat和chase准备的定义
    CVector target2ball = ball.RawPos() - targetPoint;
    CVector me2ball = ball.RawPos() - me.RawPos();
    bool ballMovingAwayFromTarget = target2ball.mod() > 1e-5 && ball.Vel() * target2ball > 0;
    bool ballMovingAwayFromMe = me2ball.mod() > 1e-5 && ball.Vel() * me2ball > 0;
    bool ballStatic = ball.Vel().mod() <= MIN_BALL_MOVING_VEL;
    bool meBetweenBallAndTarget = fabs(Utils::Normalize((targetPoint - ball.RawPos()).dir() - (me.RawPos() - ball.RawPos()).dir())) < PARAM::Math::PI / 3;
    bool ballMovingTowardsTarget = target2ball.mod() > 1e-5 && ball.Vel() * target2ball < 0;
    bool ballFarFromTarget = me_ball_target_angle < 60 * PARAM::Math::PI / 180 && targetPoint.dist(ball.RawPos()) > 1000;

    // 目前发现target点有的时候会莫名其妙发在车和球之间（滞后的），因此暂时添加球速x方向投影条件进行过滤...
    bool canRetreat = (ball.Vel().dir() <= PARAM::Math::PI * 0.5 && ball.Vel().dir() >= PARAM::Math::PI * 0.5) && ((ballMovingAwayFromTarget && ballMovingAwayFromMe) || (ballStatic && ballFarFromTarget));
    bool canChaseKick = ballMovingAwayFromMe && ballMovingTowardsTarget;

    /************** normal judge *******************/
    if(!modeFixed) {
        CVector interPoint2target = targetPoint - interPoint;
        double ballBias = fabs(Utils::Normalize(ball.Vel().dir() - interPoint2target.dir()));
        double ballAngleDiff = fabs(Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - interPoint2target.dir()));
        double velDiff = fabs(Utils::Normalize(ball.Vel().dir() - me.Vel().dir()));
        double angleDiff = fabs(Utils::Normalize(me2ball.dir() - me.Vel().dir()));
        CGeoSegment ballRay(ball.RawPos(), ball.RawPos() + Utils::Polar2Vector(99999, ball.Vel().dir()));
        CGeoSegment meRay(me.Pos(), me.Pos() + Utils::Polar2Vector(99999, me.Vel().dir()));

        if((ball.Vel().mod() > 1500) && (interPoint-ballLineProjection).mod() > 4500 && (me.RawPos() - ballLineProjection).mod() > 800 && tackle/*(me.RawPos() - interPoint).mod() > 2*(me.RawPos() - ballLineProjection).mod()*/) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ CVector(-500, 300), "case1", COLOR_YELLOW);
            getBallMode = GetBallModes::DANGER;
        }
        else if(fraredOn < 4 && ballAngleDiff < NORMAL_TOUCH_DIR * PARAM::Math::PI / 180){
            if(((lastGetBallMode == GetBallModes::INTER || lastGetBallMode == GetBallModes::INTER_TOUCH) &&
                ballAngleDiff > (NORMAL_TOUCH_DIR-10) * PARAM::Math::PI / 180 &&
                me.Pos().dist(ball.Pos()) < 55*10)) {
                    // maintain the last state
                    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 900), QString("ITT case2:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
                    getBallMode = lastGetBallMode;
            } 
            else if(USE_INTER_TOUCH && !chip) {
                // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 900), QString("ITT case3:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
                getBallMode = GetBallModes::INTER_TOUCH;
            }
            if(needkick){
                // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 600), QString("ITT case4:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
                getBallMode = GetBallModes::INTER_TOUCH;
            }
            else{
                getBallMode = GetBallModes::INTER;    
            }
            // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ CVector(-500, 300), QString("INTERTOUCH?%1,%2").arg((int)!chip).arg((int)needkick).toLatin1(), COLOR_YELLOW);
        }
        // else if(ballBias < (NORMAL_CHASE_DIR / 180)*PARAM::Math::PI && !safeMode) { // May chase
        //     getBallMode = GetBallModes::CHASE;
        // }

        /************** rush judge *******************/
        const auto diffAngle = fabs(Utils::Normalize(ball.Vel().dir() - (ball.RawPos() - me.RawPos()).dir()));

        if(rushMode && lastGetBallMode != GetBallModes::DANGER) {
            double BALL_FAST_RUSH_DIR = 80*PARAM::Math::PI / 180.0;
            if(diffAngle < RUSH_BALL_DIR *PARAM::Math::PI /180.0 || (diffAngle < RUSH_BALL_BUFFER_DIR*PARAM::Math::PI /180.0 && interTime > 1.2)){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 900), QString("rush case3:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
                getBallMode = GetBallModes::RUSH;
                modeFixed = true;
            }
            if(!modeFixed && lastGetBallMode == RUSH && diffAngle < RUSH_BALL_BUFFER_DIR *PARAM::Math::PI /180.0){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 600), QString("rush case4:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
                getBallMode = GetBallModes::RUSH;
                modeFixed = true;
            }
            if(!modeFixed && lastGetBallMode == RUSH && (!ball.Valid() || (ball.RawPos() - me.RawPos()).mod() < 30*10)){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 300), QString("rush case5:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
                getBallMode = RUSH;
            }
        }

        /************** maintain and correction *******************/
        if(!modeFixed && USE_NEW_STATIC && lastGetBallMode == STATIC && ball.Vel().mod() < MIN_BALL_MOVING_VEL * 2) {
            getBallMode = STATIC;
        }
        if(!modeFixed && lastGetBallMode == GetBallModes::DANGER &&  velDiff > 45 * PARAM::Math::PI / 180 && (ballRay.IsSegmentsIntersect(meRay)) && tackle){
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ CVector(-500, 100), "case2", COLOR_YELLOW);
            getBallMode = DANGER;
        }
        // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(500, 500), QString("inter: %1").arg(ballRay.IsSegmentsIntersect(meRay)).toLatin1());

        if (!modeFixed && USE_RUSH && getBallMode == GetBallModes::INTER &&
            ((fabs(Utils::Normalize(me2ball.dir() - ball.Vel().dir())) < PARAM::Math::PI / 4) ||
                        (fabs(Utils::Normalize(me2ball.dir() - ball.Vel().dir())) < PARAM::Math::PI / 2 && me2ball.mod() <= 40*10)))//追在球屁股后面，且可能撞上球
            {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, 0), QString("%1:rush case6").arg(vecNum).toLatin1(), COLOR_BLUE);
            getBallMode = GetBallModes::RUSH;
        }


        if(lastGetBallMode == GetBallModes::RETREAT){
            if(me_ball_target_angle > 120 * PARAM::Math::PI / 180){
                if(ball.Vel().mod() < MIN_BALL_MOVING_VEL * 2) getBallMode = GetBallModes::RUSH; // 球基本不动且退到位，改成rush
                else getBallMode = GetBallModes::INTER; // 退到位了，可以inter
            }else{
                if(canRetreat) getBallMode = GetBallModes::RETREAT;
                else getBallMode = GetBallModes::INTER; // 情况不对，回退到inter
            }
        }

        if(lastGetBallMode == GetBallModes::CHASE){
            if(canChaseKick) getBallMode = GetBallModes::CHASE;
            else getBallMode = GetBallModes::RUSH;
        }
    }

    /************** special case *******************/
    // 1. rush特殊处理，减少吸球转身
    bool USE_RETREAT = true;
    double ballFrontAngle = fabs(Utils::Normalize(me2ball.dir() - me.Dir()));
    bool ballInControlArea = me2ball.mod() < 250 && ballFrontAngle < PARAM::Vehicle::V2::KICK_ANGLE;
    bool justIntercepted = (lastGetBallMode == GetBallModes::INTER || lastGetBallMode == GetBallModes::INTER_TOUCH) && me2ball.mod() < 350;
    bool holdingOrRotating = frared || fraredOn > 0 || ballInControlArea || justIntercepted;
    if(USE_RETREAT && getBallMode == GetBallModes::RUSH && !holdingOrRotating) {
        if(canRetreat) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, -600), QString("retreat case:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
            getBallMode = GetBallModes::RETREAT;
        }
    }

    // rush下如果可以追上去直接踢球，则考虑chase
    bool USE_CHASEKICK = false;
    if(USE_CHASEKICK && getBallMode == GetBallModes::RUSH && ball.Valid() && !holdingOrRotating){
        if(canChaseKick) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, -300), QString("chasekick case:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
            getBallMode = GetBallModes::CHASE;
        }
    }

    // 2. 防止inter原地等球导致被对方抢先
    // if( !isSimulation &&
    //     fabs(Utils::Normalize(me.Dir() - (ball.Vel().dir() + PARAM::Math::PI))) < 45 * PARAM::Math::PI / 180 // facing the ball
    //     && me.Pos().dist(ballLine.projection(me.Pos())) < ball.Pos().dist(ballLine.projection(me.Pos())) / 2 // near ballLine 
    //     && me.Pos().dist(ballLine.projection(me.Pos())) < 500
    //     && ball.Vel().mod() < 1500 // ball moving slowly
    //     && fabs(Utils::Normalize(me.Vel().mod() < 1000 || me.Vel().dir() - ball.Vel().dir() < 60 * PARAM::Math::PI / 180)) // robot moving slowly or backing
    //     && getBallMode == GetBallModes::INTER
    // )
    // {
    //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1500, -300), QString("withdraw rush case:%1").arg(vecNum).toLatin1(), COLOR_BLUE);
    //     getBallMode = GetBallModes::RUSH;
    // }




    return getBallMode;

}

int SkillUtils::calculateWeakSideArea(const CVisionModule* pVision)
{
    int leftEnemyNum = 0;
    int rightEnemyNum = 0;
    int leftOurNum = 0;
    int rightOurNum = 0;
    
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
    {
        if(pVision->theirPlayer(i).Valid()) {
            if (judgeSide(pVision->theirPlayer(i).Pos()) == LEFTSIDE) {
                leftEnemyNum++;
            } else if (judgeSide(pVision->theirPlayer(i).Pos()) == RIGHTSIDE) {
                rightEnemyNum++;
            }
        }
        if(pVision->ourPlayer(i).Valid() && pVision->ourPlayer(i).Pos().x() > 0)
        {
            if (judgeSide(pVision->ourPlayer(i).Pos()) == LEFTSIDE) {
                leftOurNum++;
            } else if (judgeSide(pVision->ourPlayer(i).Pos()) == RIGHTSIDE) {
                rightOurNum++;
            }
        }
    }
    if (leftEnemyNum > rightEnemyNum) {
        if (pVision->ball().Pos().y() > 0 && ((rightEnemyNum <= 3 && rightOurNum >= rightEnemyNum && rightOurNum >= 1) || (rightEnemyNum <= 2 && rightOurNum >= 1) || rightEnemyNum == 0)) {
            weakSide = RIGHTSIDE;            
            return weakSide;
        } else {
            weakSide = NONESIDE;
            return weakSide;
        }
    } else {
        if (pVision->ball().Pos().y() < 0 && ((leftEnemyNum <= 3 && leftOurNum >= leftEnemyNum && leftOurNum >= 1) || (leftEnemyNum <= 2 && leftOurNum >= 1) || leftEnemyNum == 0)) {
            weakSide = LEFTSIDE;
            return weakSide;
        } else {
            weakSide = NONESIDE;
            return weakSide;
        }
    }
}

bool SkillUtils::isInWeakSideArea(CGeoPoint pos)
{
    if (judgeSide(pos) == weakSide) {
        return true;
    }
    return false;
}

int SkillUtils::judgeSide(CGeoPoint pos)
{
    if (pos.x() >= -WEAK_PASS_LINE) {
        if (pos.y() >=WEAK_PASS_SIDE) {
            return LEFTSIDE;
        } else if (pos.y() <= -WEAK_PASS_SIDE) {
            return RIGHTSIDE;
        }
    }
    return NONESIDE;    
}

bool SkillUtils::predictBounceBall(const CVisionModule* pVision, const CGeoPoint targetPoint, CGeoPoint& bouncePoint, CVector& bounceVel){
    double tol = 100;
    const MobileVisionT ball = pVision->ball();
    static const double ballAcc = FRICTION ;//球减速度
    double n_coef = 0.5;//反弹衰减系数
    double t_coef = 0.5;//摩擦衰减系数
    CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
    if (!ball.Valid()) {//ball不存在
        bouncePoint = targetPoint;
        bounceVel = CVector(0,0);
        return false;
    }
    //在边线反弹
    if (abs(targetPoint.y()) == PARAM::Field::PITCH_WIDTH/2){                     
        CGeoPoint topPoint(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PITCH_WIDTH/2);
        CGeoPoint bottomPoint(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PITCH_WIDTH/2);
        CGeoLine topLine(topPoint,0);
        CGeoLine bottomLine(bottomPoint,0);
        CGeoLineLineIntersection intersection(ballLine,bottomLine);
        CGeoPoint testPoint = targetPoint;
        if (ball.Vel().dir()<PARAM::Math::PI && ball.Vel().dir()>0){
            intersection = CGeoLineLineIntersection(ballLine,topLine);
        }
        if (intersection.Intersectant()) {
            testPoint = intersection.IntersectPoint();
        } 
        if (abs(testPoint.x()-targetPoint.x())<tol){
            testPoint = targetPoint;
        }
        bouncePoint = testPoint;
        double ball2boundry = (ball.Pos()-testPoint).mod();
        double touchVel = 0;
        bounceVel = CVector(0,0);
        if ((ball.Vel().mod2()-2*ballAcc*ball2boundry)>0){
            touchVel = std::sqrt(ball.Vel().mod2()-2*ballAcc*ball2boundry);
            double alpha = ball.Vel().dir();
            double touchVn = touchVel * sin(alpha);
            double touchVt = touchVel * cos(alpha);
            double bounceVn = touchVn * n_coef;
            double bounceVt = touchVt * t_coef;
            bounceVel = CVector(bounceVt, -bounceVn);
        }
        return true;
    }
    //在底线反弹
    else{                                                                                
        CGeoPoint leftPoint(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PITCH_WIDTH/2);
        CGeoPoint rightPoint(PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PITCH_WIDTH/2);
        CGeoLine leftLine(leftPoint,PARAM::Math::PI/2);
        CGeoLine rightLine(rightPoint,PARAM::Math::PI/2);
        CGeoLineLineIntersection intersection(ballLine,leftLine);
        CGeoPoint testPoint = targetPoint;
        if (ball.Vel().dir()<PARAM::Math::PI/2 && ball.Vel().dir()>-PARAM::Math::PI/2){
            intersection = CGeoLineLineIntersection(ballLine,rightLine);
        }
        if (intersection.Intersectant()) {
            testPoint = intersection.IntersectPoint();
        } 
        if (abs(testPoint.y()-targetPoint.y())<tol){
            testPoint = targetPoint;
        }
        bouncePoint = testPoint;
        double ball2boundry = (ball.Pos()-testPoint).mod();
        double touchVel = 0;
        bounceVel = CVector(0,0);
        if ((ball.Vel().mod2()-2*ballAcc*ball2boundry)>0){
            touchVel = std::sqrt(ball.Vel().mod2()-2*ballAcc*ball2boundry);
            double alpha = ball.Vel().dir();
            double touchVn = touchVel * cos(alpha);
            double touchVt = touchVel * sin(alpha);
            double bounceVn = touchVn * n_coef;
            double bounceVt = touchVt * t_coef;
            bounceVel = CVector(-bounceVn, bounceVt);
        }
        return true;
    }
}

namespace {
    inline double cross2dForBackCenterArc(const CVector& a, const CVector& b) {
        return a.x() * b.y() - a.y() * b.x();
    }
}

bool SkillUtils::solveBackCenterArcByBackwardRays(const CGeoPoint& startPos, double startDir, const CGeoPoint& endPos, double endDir, CGeoPoint& center, double& radius, double minRadius, double maxRadius, double radiusErr) {
    const double EPS = 1e-6;

    CVector u0 = Utils::Polar2Vector(1.0, startDir);
    CVector u1 = Utils::Polar2Vector(1.0, endDir);

    CVector rs = -u0;
    CVector re = -u1;
    CVector se = endPos - startPos;

    double den = cross2dForBackCenterArc(rs, re);
    if (fabs(den) < EPS) return false;

    double t = cross2dForBackCenterArc(se, re) / den;
    double q = cross2dForBackCenterArc(se, rs) / den;

    if (t < 0 || q < 0) return false;

    bool useStartRay = t > q;
    CVector d = endPos - startPos;

    double lambda = 0.0;
    if (useStartRay) {
        double denom = 2.0 * (u0 * d);
        if (fabs(denom) < EPS) return false;
        lambda = -d.mod2() / denom;
        if (lambda <= 0) return false;

        center = startPos + u0 * (-1) * lambda;
    } else {
        double denom = 2.0 * (u1 * d);
        if (fabs(denom) < EPS) return false;
        lambda = d.mod2() / denom;
        if (lambda <= 0) return false;

        center = endPos + u1 * (-1) * lambda;
    }

    double r0 = center.dist(startPos);
    double r1 = center.dist(endPos);
    radius = 0.5 * (r0 + r1);

    if (radius < minRadius || radius > maxRadius) return false;
    if (fabs(r0 - r1) > radiusErr) return false;

    double delta = fabs(Utils::Normalize((endPos - center).dir() - (startPos - center).dir()));
    if (delta < 5.0 * PARAM::Math::PI / 180.0) return false;

    return true;
}
