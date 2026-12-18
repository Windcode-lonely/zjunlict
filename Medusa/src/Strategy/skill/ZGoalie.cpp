#include "ZGoalie.h"
#include "VisionModule.h"
#include "parammanager.h"
#include "geometry.h"
#include "Factory.h"
#include "staticparams.h"
#include "SkillUtils.h"
#include "BallSpeedModel.h"
#include "BestPlayer.h"
#include "DribbleStatus.h"
#include "GDebugEngine.h"
#include "RobotSensor.h"
#include "guardpos.h"
#include "SkillUtils.h"
#include <CommandFactory.h>
#include <QString>
#include <GuardPosV2.h>
#include "KickStatus.h"
#include "TaskMediator.h"

namespace{
    const static int maxFrared = 200;
    const static int MIN_X = -PARAM::Field::PITCH_LENGTH/2;
    const static int MAX_X = -PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH;
    const static int MIN_Y = -PARAM::Field::PENALTY_AREA_WIDTH/2;
    const static int MAX_Y = PARAM::Field::PENALTY_AREA_WIDTH/2;

    const CGeoPoint OUR_GOAL(-PARAM::Field::PITCH_LENGTH/2,0);
    const CGeoPoint LEFT_GOAL_POST(-PARAM::Field::PITCH_LENGTH/2,-PARAM::Field::GOAL_WIDTH/2 - 300);
    const CGeoPoint RIGHT_GOAL_POST(-PARAM::Field::PITCH_LENGTH/2,PARAM::Field::GOAL_WIDTH/2 + 300);
    const CGeoPoint LEFT_GOAL(-PARAM::Field::PITCH_LENGTH/2,-PARAM::Field::GOAL_WIDTH/2);
    const CGeoPoint RIGHT_GOAL(-PARAM::Field::PITCH_LENGTH/2,PARAM::Field::GOAL_WIDTH/2);
    const CGeoSegment GOAL_LINE(LEFT_GOAL_POST,RIGHT_GOAL_POST);
    const double DRIBBLE_TARGET_X = -PARAM::Field::PITCH_LENGTH/2+PARAM::Field::PENALTY_AREA_DEPTH/2;
    const CGeoPoint LEFT_PENALTY_CENTER(DRIBBLE_TARGET_X,-1.3*PARAM::Field::GOAL_WIDTH/2);
    const CGeoPoint RIGHT_PENALTY_CENTER(DRIBBLE_TARGET_X,1.3*PARAM::Field::GOAL_WIDTH/2);

    const double PENALTY_PADDING = 0;//2*PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    const CGeoPoint PENALTY_LEFT_UP(MAX_X-PENALTY_PADDING,MIN_Y+PENALTY_PADDING);
    const CGeoPoint PENALTY_RIGHT_DOWN(MIN_X+PENALTY_PADDING,MAX_Y-PENALTY_PADDING);
    const CGeoRectangle PENALTY(PENALTY_LEFT_UP,PENALTY_RIGHT_DOWN);

    const double TOP_PADDING = PARAM::Vehicle::V2::PLAYER_SIZE*1.5;// after calculation
    const double Y_PADDING = PARAM::Vehicle::V2::PLAYER_SIZE*2.5;//after calculation
    const double BOTTOM_PADDING = PARAM::Vehicle::V2::PLAYER_SIZE;
    const CGeoPoint ATTACK_LEFT_UP(MAX_X-TOP_PADDING,MIN_Y+Y_PADDING);
    const CGeoPoint ATTACK_RIGHT_DOWN(MIN_X + BOTTOM_PADDING,MAX_Y-Y_PADDING);
    const CGeoRectangle ATTACK_RECTANGLE(ATTACK_LEFT_UP,ATTACK_RIGHT_DOWN);

    //bool in_back_of_penalty(const CGeoPoint& pos);
    bool in_our_penalty(const CGeoPoint& pos,double padding = 0);
//    CGeoPoint make_into_penalty(const CGeoPoint& pos,double distance);
    double get_defence_direction(const CGeoPoint&);
    bool checkCollision(const CVisionModule*,int,const CGeoSegment&);
    CVector getNoneZeroSpeed(double time_ball_point, CGeoPoint final, const PlayerVisionT& me, int& mode);
    double getNoneZeroTime(CGeoPoint final, const PlayerVisionT& me);
    bool DEBUG = true;
    // bool SIM_GAME = false;

//    const double SAFE_ARRIVED_TIME = 0.01;
    double SAFE_ARRIVED_TIME;
    const double ARRIVED_TIME = 0.05;

    PlayerCapabilityT GOALIE_CAPABILITY;
    bool isShooting(const CVisionModule* pVision) {
        const MobileVisionT& ball = pVision->ball();
        CGeoSegment ball_line(ball.Pos(), BallSpeedModel::Instance()->posForTime(9999,pVision));
        int holdenemy = ZSkillUtils::instance()->getTheirHoldingPlayer();
        if (holdenemy >= 0) return false;
        if (!ball_line.IsSegmentsIntersect(GOAL_LINE)) return false;
        if (ZSkillUtils::instance()->getTheirBestInterTime() < 1.0) return false;
        return true;
    }
    double ang_p;
    double ang_i;
    double ang_d;
    double MAX_ROTATION_SPEED_GOALIE;
    bool NewGoalie;
    bool ATTACK_STAND;
    bool USE_IMU;
    bool use_imu[PARAM::Field::MAX_PLAYER] = {};
    int dangercnt = 0;
    int dangerflag = 0;
    int lastdangerflag = 0;
    CGeoPoint DangerPoint;
    double time_ball_factor = 2.5;
    double acc_factor = 1.1;
    double ang_factor = 2;
    bool IS_SIMULATION;
    double FRICTION;
    bool USE_ADVANCE_CLEAR;
}
CZGoalie::CZGoalie():_state(NOTHING){
    ZSS::ZParamManager::instance()->loadParam(DEBUG,"Debug/ZGoalie",false);
    ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxAccel        ,"CGotoPositionV2/MGoalieAcc"   ,450*10);
    ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxSpeed        ,"CGotoPositionV2/MGoalieSpeed" ,400*10);
    // ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxAngularAccel ,"CGotoPositionV2/RotationAcc"  ,15 );
    // ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxAngularSpeed ,"CGotoPositionV2/RotationSpeed",15 );
    // ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxDec          ,"CGotoPositionV2/MGoalieDec"   ,600*10);
    // ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxAngularDec   ,"CGotoPositionV2/RotationAcc"  ,15 );
    ZSS::ZParamManager::instance()->loadParam(ang_p, "CGotoPositionV2/GoalieangP", 10);//5
    ZSS::ZParamManager::instance()->loadParam(ang_i, "CGotoPositionV2/GoalieangI", 0.05);//0.05
    ZSS::ZParamManager::instance()->loadParam(ang_d, "CGotoPositionV2/GoalieangD", 5);//8
    ZSS::ZParamManager::instance()->loadParam(MAX_ROTATION_SPEED_GOALIE,"CGotoPositionV2/MGoalieRotateSpeed",15);
    ZSS::ZParamManager::instance()->loadParam(NewGoalie, "ZGoalie/NewGoalie", false);
    ZSS::ZParamManager::instance()->loadParam(ATTACK_STAND, "ZGoalie/ATTACK_STAND", false);
    ZSS::ZParamManager::instance()->loadParam(time_ball_factor, "ZGoalie/time_ball_factor", 0);
    // ZSS::ZParamManager::instance()->loadParam(acc_factor, "ZGoalie/acc_factor", 1.1);
    ZSS::ZParamManager::instance()->loadParam(ang_factor, "ZGoalie/me2ball_factor", 2);
    ZSS::ZParamManager::instance()->loadParam(USE_ADVANCE_CLEAR, "ZGoalie/USE_ADVANCE_CLEAR", true);
    ZSS::ZParamManager::instance()->loadParam(USE_IMU, "IMU/useIMU", true);
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION, "Alert/IsSimulation", false);
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        ZSS::ZParamManager::instance()->loadParam(use_imu[i], QString("IMU/use_imu%1").arg(i), false);
    }
    if (IS_SIMULATION) {
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
    }
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);
    // ZSS::ZParamManager::instance()->loadParam(SIM_GAME,"Alert/SIM_GAME",false);
//    SAFE_ARRIVED_TIME = SIM_GAME ? -0.03 : 0.01;
    SAFE_ARRIVED_TIME = 0.01;
    ang_pid.set_param(ang_p, ang_i, ang_d, -MAX_ROTATION_SPEED_GOALIE, MAX_ROTATION_SPEED_GOALIE);
}

void CZGoalie::plan(const CVisionModule* pVision) {
    // Update state 
    if (pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1) {
        _state = CZGoalie::NOTHING;
    }

    // Initialize variables
    int player = task().executor;
    if(!RobotSensor::Instance()->IsIMUAvailable(player)){
        USE_IMU = false;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,400+player*100),QString("ID:%1 IMU not available!!!!!!!!!!!!!!!!!!!!").arg(player).toLatin1(),COLOR_GREEN);
    }
    double power = task().player.kickpower;//2000
    int kick_flag = task().player.kick_flag;
    auto& pos = task().player.pos;
    
    // Update frared status
    bool frared = RobotSensor::Instance()->IsInfraredOn(player);
    if (frared) {
        fraredOn = std::min(fraredOn + 1, maxFrared);
        fraredOff = 0;
    } else {
        fraredOn = 0;
        fraredOff = std::min(fraredOff + 1, maxFrared);
    }

    // vision information
    auto ball_valid = pVision->ball().Valid();
    auto ball = ball_valid ? pVision->ball().RawPos() : pVision->ball().Pos();
    auto ball_vel = pVision->ball().Vel().mod();
    auto ball_vel_dir = pVision->ball().Vel().dir();
    CGeoSegment ball_line = getBallLine(pVision, ball);
    auto& self = pVision->ourPlayer(player);
    auto& self_pos = self.Valid() ? self.RawPos() : self.Pos();

    // fix ball missing in clear_ball
    if(!ball_valid && in_our_penalty(self_pos,14*10) && fraredOn>4 && _state == CLEAR){
        ball = self_pos + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER,self.Dir());
    }

    // Handle DANGER scenarios
    CGeoPoint target_pos = calculateTargetPosition(pVision, ball, ball_line, self.Pos(), ball_vel_dir);
    if(DEBUG) {
        GDebugEngine::Instance()->gui_debug_x(target_pos,0);
    }
    CGeoLineLineIntersection danger_intersection(ball_line,GOAL_LINE);
    bool danger_to_our_goal = danger_intersection.Intersectant() &&
                            ball_line.IsPointOnLineOnSegment(danger_intersection.IntersectPoint()) &&
                            GOAL_LINE.IsPointOnLineOnSegment(danger_intersection.IntersectPoint()) &&
                            (ball_vel_dir - (danger_intersection.IntersectPoint() - ball).dir()) < PARAM::Math::PI/18;
    if (danger_to_our_goal && NewGoalie) {
        const MobileVisionT Ball = pVision->ball();
        double delT = -9999;
        CGeoPoint testPoint = Ball.Pos();
        double deltalength = 20;

        for (int index = 0; index < 32; index++) {
            if (_laststate == DANGER && dangercnt >= 8) {
                target_pos = DangerPoint;
                if (DEBUG) {
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-250 * 10, -160 * 10), QString("DangerPoint : %1, %2")
                                                        .arg(DangerPoint.x())
                                                        .arg(DangerPoint.y())
                                                        .toLatin1(), 0);
                }
                break;
            }

            testPoint = target_pos + Utils::Polar2Vector(deltalength * index, Ball.Vel().dir());
            if (abs(testPoint.x()) > 5850.0 * PARAM::Field::PITCH_LENGTH/12000 && !(target_pos == testPoint)) {
                break;
            }

            double time_ball_to_testpoint = BallSpeedModel::Instance()->timeForDist(Ball.Pos().dist(testPoint), pVision);
            double time_car_to_testPoint = getNoneZeroTime(testPoint, self);

            if (time_ball_to_testpoint - time_car_to_testPoint > delT) {
                delT = time_ball_to_testpoint - time_car_to_testPoint;
                target_pos = testPoint;
                DangerPoint = testPoint;
                dangerflag = index;
            }

            if (DEBUG) {
                GDebugEngine::Instance()->gui_debug_x(testPoint, 0);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4200, 200 + index * 200), QString("carT : %1")
                                                    .arg(time_car_to_testPoint)
                                                    .toLatin1(), 0);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, 200 + index * 200), QString("ballT : %1")
                                                    .arg(time_ball_to_testpoint)
                                                    .toLatin1(), 0);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1400, 200 + index * 200), QString("deltT : %1")
                                                    .arg(-time_car_to_testPoint + time_ball_to_testpoint)
                                                    .toLatin1(), 0);
            }
        }

        if (DEBUG) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -3800), QString("dangercnt : %1")
                                                .arg(dangercnt)
                                                .toLatin1(), 0);
        }

        if ((lastdangerflag == dangerflag) && dangerflag != 0) {
            dangercnt++;
        } else {
            dangercnt = 0;
        }
        lastdangerflag = dangerflag;

    }

    // judge state and set up task
    int flag = PlayerStatus::NOT_AVOID_PENALTY | PlayerStatus::NOT_AVOID_THEIR_VEHICLE | PlayerStatus::NOT_AVOID_OUR_VEHICLE;
    if (pVision->gameState().ballPlacement()) {
        flag |= PlayerStatus::AVOID_STOP_BALL_CIRCLE;
    }
    bool isShoot = isShooting(pVision);
    bool collision = checkCollision(pVision,player,ball_line) && !in_our_penalty(ball, 0);
    collision = false;
    double time_ball_point = calculateTime_Ball(ball, target_pos, pVision);
    double time_player_point = predictedTime(self, target_pos);
    if(DEBUG) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-200*10),QString("time: %1").arg(time_player_point).toLatin1(),0);
        auto goalie = pVision->ourPlayer(player);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-200*10 - 150),QString("vel: %1 %2 %3").arg(goalie.Vel().mod()).arg(goalie.VelX()).arg(goalie.VelY()).toLatin1(),0);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-200*10 - 150*2),QString("acc: %1 %2 %3").arg(goalie.Acc().mod()).arg(goalie.AccX()).arg(goalie.AccY()).toLatin1(),0);
    }

    bool can_inter = danger_intersection.Intersectant() &&
            GOAL_LINE.IsPointOnLineOnSegment(danger_intersection.IntersectPoint()) &&
            ball_line.IsPointOnLineOnSegment(danger_intersection.IntersectPoint()) &&
            (time_ball_point - time_player_point > SAFE_ARRIVED_TIME || (self.Pos().dist(target_pos)<=PARAM::Vehicle::V2::PLAYER_SIZE && self.Vel().mod()<1000));

    double clear_padding = -50;//-(PARAM::Field::BALL_SIZE+10);   
    int nearballNum = 0;      
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(pVision->ourPlayer(i).Valid() && TaskMediator::Instance()->isBack(i) && i != player){
            CVector back2Ball = ball - pVision->ourPlayer(i).Pos();
            if(back2Ball.mod() < PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + 100){
                nearballNum += 1;
            }
        }
    }
    if(nearballNum > 1) clear_padding = -160;
    bool need_clear = (in_our_penalty(ball,clear_padding) && (ball_vel < 20*10 || (lastNeedDribbleBack && ball_vel < 60*10)) && ball.dist(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos()) > PARAM::Vehicle::V2::PLAYER_SIZE)
            || (in_our_penalty(ball,-160) && _state == CLEAR && ball.dist(self.Pos()) < PARAM::Vehicle::V2::PLAYER_SIZE + 50 && ball_vel < 100*10);
    bool need_dribble_back;
    if(in_our_penalty(ball,15*10)&&!in_our_penalty(ball,25*10)){
        need_dribble_back = lastNeedDribbleBack;
    }else {
        need_dribble_back = in_our_penalty(ball,clear_padding) && !in_our_penalty(ball,20*10);
    }
    lastNeedDribbleBack = need_dribble_back;
    const auto& enemy = pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer());
    bool need_stand_closer = ((shouldDefend(enemy, ball_line, ball_vel,danger_to_our_goal) || shouldAttack(enemy, ball, ball_vel)) && !checkDanger(pVision)) && (ball.x() < 0);

    double stop_dist = ball_vel * ball_vel / FRICTION;
    CGeoPoint stop_pos = ball + Utils::Polar2Vector(stop_dist, ball_vel_dir);
    bool advance_clear = (in_our_penalty(ball,20*10) && in_our_penalty(stop_pos,20*10));

    if(USE_ADVANCE_CLEAR && advance_clear && !can_inter && !danger_to_our_goal){
        if(DEBUG) GDebugEngine::Instance()->gui_debug_line(ball,stop_pos, COLOR_GREEN);
        need_clear = true;
    }

    // Clear ball
    if (need_clear) {
        _state = CZGoalie::CLEAR;
        if (DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500 * 10, -160 * 10), "CLEAR_BALL", 0);
        if (need_dribble_back) {
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500 * 10, -120 * 10), "ndb YES!!!", 0); 
            if (DEBUG) {
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500 * 10, -140 * 10), QString("DRIBBLE_BACK : %1").arg(frared).toLatin1(), 0);
            }
            const CVector ball2self = (self_pos - ball);
            const CVector ball2point = ((ball.y() > 0 ? RIGHT_PENALTY_CENTER : LEFT_PENALTY_CENTER) - ball);
            const CGeoPoint dribble_pos(ball + ball2self.unit() * (PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER - 2 * 10));
            const CGeoPoint dribble_back_pos(ball + ball2point.unit() * 30 * 10);
            const CVector ball2target = (pos - ball);
            const double dribble_back_dir = ball.x() < DRIBBLE_TARGET_X ? ball2target.dir() : Utils::Normalize(ball2target.dir());
            DribbleStatus::Instance()->setDribbleCommand(player, 3);
            if (fraredOn > 60) {
            // setSubTask(PlayerRole::makeItGoto(player,dribble_back_pos,dribble_back_dir,CVector(0,0),0,200*10,15,50*10,5,flag));
                setSubTask(PlayerRole::makeItGoto(player, dribble_back_pos, dribble_back_dir, CVector(0, 0), 0, 100 * 10, 15, 30 * 10, 5, flag));
            } else {
                setSubTask(PlayerRole::makeItGoto(player, dribble_pos, Utils::Normalize(ball2self.dir() + PARAM::Math::PI), CVector(0, 0), 0, 300 * 10, 50, 200 * 10, 30, flag));
            }
        } else {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500 * 10, -120 * 10), "ndb NO!!!", 0); 
            TaskT playerTask = task();
            playerTask.player.kickpower = -9999 * 10;
            playerTask.player.chipkickpower = -9999 * 10;
            playerTask.player.rotdir = int(power);
            playerTask.player.kickprecision = 20;
            playerTask.player.kick_flag |= PlayerStatus::NO_RUSH + PlayerStatus::CHIP;
            setSubTask(TaskFactoryV2::Instance()->GetBallV4(playerTask));
        }
    }
    // Zero velocity to intercept the ball
    else if (can_inter && !collision && isShoot) {
        _state = CZGoalie::INTER;
        if (DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500 * 10, -160 * 10), "ZERO_INTER", 0);
        double target_dir = Utils::Normalize((ball - self.Pos()).dir());
        KickStatus::Instance()->setChipKick(player, 2700);
        setSubTask(PlayerRole::makeItGoto(player, target_pos, target_dir, flag));
    }
    // None zero velocity to save
    else if (danger_to_our_goal && !collision && isShoot) {
        _state = CZGoalie::DANGER;
        int mode = 0;
        rushSpeed = getNoneZeroSpeed(time_ball_point, target_pos, self, mode).rotate(-self.Dir());
        rushDir = target_pos.dist(self.Pos()) > 20 
                         ? ((ball - self.Pos()).unit() * ang_factor + (target_pos - self.Pos()).unit()).dir()
                         : ball_vel_dir + PARAM::Math::PI;
        if (self.Pos().dist(ball) < PARAM::Vehicle::V2::PLAYER_SIZE) {
            rushDir = ball_vel_dir + PARAM::Math::PI;
        }
        DribbleStatus::Instance()->setDribbleCommand(player, 3);
        if (pVision->ourPlayer(player).Dir() < M_PI / 2.0 && pVision->ourPlayer(player).Dir() > -M_PI / 2.0) {
            KickStatus::Instance()->setChipKick(player, 2700);
        }
        if (DEBUG) {
            GDebugEngine::Instance()->gui_debug_line(target_pos, target_pos + Utils::Polar2Vector(100, rushDir));
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500 * 10, -160 * 10), "NONE_ZERO_SAVE", 0);
        }
        // setSubTask(PlayerRole::makeItSimpleGoto(player, target_pos, target_dir, target_vel, 0, flag));
    }
    // Attack stand
    else if ((need_stand_closer || _state == CZGoalie::CLOSER) && (ATTACK_STAND)) {
        _state = CZGoalie::CLOSER;
        if (DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500 * 10, -160 * 10), "ATTACK_STAND", 0);
        const auto& enemy_inter_point =ZSkillUtils::instance()->getTheirInterPoint(ZSkillUtils::instance()->getTheirBestPlayer());
        CGeoLineRectangleIntersection attack_intersection(CGeoLine(in_our_penalty(enemy_inter_point,-100*10) ? enemy_inter_point : enemy.Pos(), get_defence_direction(in_our_penalty(enemy_inter_point,-100*10) ? enemy_inter_point : enemy.Pos())),  ATTACK_RECTANGLE);
        CGeoPoint attack_pos;
        GDebugEngine::Instance()->gui_debug_arc(ZSkillUtils::instance()->getTheirInterPoint(ZSkillUtils::instance()->getTheirBestPlayer()), 20 ,0, 360);
     if(attack_intersection.intersectant()){
        if(enemy.Pos().dist2(attack_intersection.point1())<enemy.Pos().dist2(attack_intersection.point2()))
            attack_pos = attack_intersection.point1();
        else
            attack_pos = attack_intersection.point2();
    }else{
        attack_pos = calculateStandPosition(ball, pVision);
    }
    double attack_dir = (ball-attack_pos).dir();
        setSubTask(PlayerRole::makeItGoto(player, attack_pos, attack_dir, flag));
    }
    // Normal stand
    else {
        _state = CZGoalie::NORMAL;
        if (DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500 * 10, -160 * 10), "NORMAL_STAND", 0);
        CGeoPoint stand_pos = calculateStandPosition(ball, pVision);
        double stand_dir = (ball - stand_pos).dir();
        setSubTask(PlayerRole::makeItGoto(player, stand_pos, stand_dir, flag));
    }

    // Update state tracking
    if(_laststate != _state){
        dangercnt = 0;
    }
    _laststate = _state;


    if((kick_flag & PlayerStatus::DRIBBLE) && _state==CZGoalie::CLEAR){
        DribbleStatus::Instance()->setDribbleCommand(player, 3);
    }

    // Debug state information
    if(DEBUG) {
        QString strState;
        switch(_state){
        case CZGoalie::CLEAR: strState = "clear"; break;
        case CZGoalie::CLOSER: strState = "closer"; break;
        case CZGoalie::DANGER: strState = "danger"; break;
        case CZGoalie::INTER: strState = "inter"; break;
        case CZGoalie::NORMAL: strState = "normal"; break;
        default: strState = "nothing";
        }
        CGeoLine ballLeft(ball,LEFT_GOAL);
        CGeoLine ballRight(ball,RIGHT_GOAL);
        CGeoPoint saveLeft = ballLeft.projection(self.Pos());
        CGeoPoint saveRight = ballRight.projection(self.Pos());
//        double time_ball = BallSpeedModel::Instance()->timeForVelocityDist(6500*(LEFT_GOAL_POST-ball).unit(), ball.dist(saveLeft));
//        int mode = 0;
//        getNoneZeroSpeed(time_ball, saveLeft, self, mode);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-240*10),
//            QString("mode: %1").arg(mode).toLatin1(),0);
        GDebugEngine::Instance()->gui_debug_arc(OUR_GOAL+CVector(-PARAM::Vehicle::V2::PLAYER_SIZE*2, PARAM::Field::GOAL_WIDTH/2), OUR_GOAL+CVector(PARAM::Vehicle::V2::PLAYER_SIZE*2, -PARAM::Field::GOAL_WIDTH/2), 0, 360);
    }

    // Update cycle and continue planning
    _lastCycle = pVision->getCycle();
    CStatedTask::plan(pVision);
}

CPlayerCommand* CZGoalie::execute(const CVisionModule* pVision){
    if (_state != CZGoalie::DANGER) return subTask()->execute(pVision);
    CCommandFactory* pCmdFactory = CmdFactory::Instance();
    const int vecNumber = task().executor;// 指向CommandFactoryV2的指针
    DribbleStatus::Instance()->setDribbleCommand(vecNumber, 3);
    auto& self = pVision->ourPlayer(vecNumber);
    bool use_imu_flag = USE_IMU && use_imu[vecNumber];
    double rotVel = use_imu_flag? Utils::Normalize(rushDir + pVision->ourPlayer(vecNumber).ImuDirBias()) : ang_pid.control(Utils::Normalize(rushDir - self.Dir()));
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000,-3000),QString("useIMU: %1 %2 %3 %4").arg(use_imu_flag).arg(USE_IMU).arg(vecNumber).arg(use_imu[vecNumber]).toLatin1(),COLOR_GREEN);
    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNumber,
                                                  rushSpeed.x(),
                                                  rushSpeed.y(),
                                                  rotVel/*Utils::Normalize(2 - task().player.dirBias)*/,
                                                  use_imu_flag,
                                                  2));
}

CGeoSegment CZGoalie::getBallLine(const CVisionModule* pVision, const CGeoPoint& ball) {
    CGeoSegment ball_line(ball, BallSpeedModel::Instance()->posForTime(9999, pVision));
    if (DEBUG) GDebugEngine::Instance()->gui_debug_line(ball_line.start(), ball_line.end(), COLOR_GREEN);
    return ball_line;
}

CGeoPoint CZGoalie::calculateStandPosition(const CGeoPoint& ball, const CVisionModule* pVision) {
    CGeoEllipse stand_ellipse(OUR_GOAL, PARAM::Vehicle::V2::PLAYER_SIZE * 2, PARAM::Field::GOAL_WIDTH / 2);
    CGeoLineEllipseIntersection stand_intersection(CGeoLine(ball, get_defence_direction(ball)), stand_ellipse);
    CGeoPoint stand_pos;

    if (stand_intersection.intersectant()) {
        stand_pos = (ball.dist2(stand_intersection.point1()) < ball.dist2(stand_intersection.point2())) 
                    ? stand_intersection.point1() : stand_intersection.point2();
        if (stand_pos.x() < MIN_X + PARAM::Vehicle::V2::PLAYER_SIZE) {
            stand_pos.setX(MIN_X + PARAM::Vehicle::V2::PLAYER_SIZE);
        }
    } else {
        stand_pos = CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2 + PARAM::Vehicle::V2::PLAYER_SIZE, 0);
    }
    return stand_pos;
}

CGeoPoint CZGoalie::calculateTargetPosition(const CVisionModule* pVision, const CGeoPoint& ball, const CGeoSegment& ball_line, const CGeoPoint& self_pos, double ball_vel_dir) {
    CGeoLineRectangleIntersection intersection(ball_line, PENALTY);
    auto& intersection_point1 = intersection.point1();
    auto& intersection_point2 = intersection.point2();
    CGeoPoint projection_pos = ball_line.projection(self_pos);
    bool projection_inside_penalty = in_our_penalty(projection_pos) && (ball_vel_dir - (projection_pos - ball).dir()) < PARAM::Math::PI / 18;
    
    CGeoPoint target_pos = calculateStandPosition(ball, pVision);;
    if (projection_inside_penalty) {
        target_pos = projection_pos;
    } else if (intersection.intersectant()) {
        if (projection_pos.dist2(intersection_point1) < projection_pos.dist2(intersection_point2)) {
            target_pos = (ball_vel_dir - (intersection_point1 - ball).dir() < PARAM::Math::PI / 18) ? intersection_point1 : intersection_point2;
        } else {
            target_pos = (ball_vel_dir - (intersection_point2 - ball).dir() < PARAM::Math::PI / 18) ? intersection_point2 : intersection_point1;
        }
    } 
    return target_pos;
}

double CZGoalie::calculateTime_Ball(const CGeoPoint& ball, const CGeoPoint& target_pos, const CVisionModule* pVision) {
    double time_ball_point = BallSpeedModel::Instance()->timeForDist(ball.dist(target_pos), pVision);
    return time_ball_point < 0 ? 9999 : time_ball_point;
}

bool CZGoalie::shouldDefend(const PlayerVisionT& enemy, const CGeoSegment& ball_line, double ball_vel, bool danger_to_our_goal) {
    const auto& enemy_projection = ball_line.projection(enemy.Pos());
    const auto& enemy_dist_to_ball = (enemy_projection - enemy.Pos()).mod();
    return ball_line.IsPointOnLineOnSegment(enemy_projection) && 
           in_our_penalty(enemy.Pos(), -PARAM::Field::PENALTY_AREA_DEPTH) && 
           !danger_to_our_goal && ball_vel > 50 * 10;
}

bool CZGoalie::shouldAttack(const PlayerVisionT& enemy, const CGeoPoint& ball, double ball_vel) {
    return in_our_penalty(enemy.Pos(), -PARAM::Field::PENALTY_AREA_DEPTH) && 
           ball_vel <= 50 * 10 && 
           (ball - enemy.Pos()).mod() < 50 * 10;
}

bool CZGoalie::checkDanger(const CVisionModule* pVision){
    CGeoLine shootLine;
    if(pVision->ball().Valid()){
        shootLine = CGeoLine(pVision->ball().Pos(), pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos());
    }
    else{
        CGeoPoint tempPoint(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos().x()+cos(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Dir()),
                            pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos().y()+sin(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Dir()));
        shootLine = CGeoLine(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos(), tempPoint);
    }
    int block = 0;
    for(int i=0;i<PARAM::ROBOTNUM;i++){
        if(!pVision->ourPlayer(i).Valid() || i==task().executor) continue;
        CGeoPoint tempPos = pVision->ourPlayer(i).Pos();
        CGeoPoint projection = shootLine.projection(tempPos);
        if(projection.dist(tempPos) <= PARAM::Vehicle::V2::PLAYER_SIZE*1.5) block ++;
    }
    if(block > 0) return true;
    return false;
}

namespace{

double getNoneZeroTime(CGeoPoint final, const PlayerVisionT& me){
    CVector me2target = final - me.Pos();
    double startVel = me.Vel() * me2target.unit();
    double wasteVel = me.Vel() * me2target.unit().rotate(M_PI/2.0);
    double t = (-startVel + sqrt(pow(startVel, 2.0) + 2 * GOALIE_CAPABILITY.maxAccel * me2target.mod())) / GOALIE_CAPABILITY.maxAccel;
    return t;
}

CVector getNoneZeroSpeed(double time_ball_point, CGeoPoint final, const PlayerVisionT& me, int& mode) {
    CVector me2target = final - me.Pos();
    double startVel = me.Vel() * me2target.unit();
    double wasteVel = me.Vel() * me2target.unit().rotate(M_PI/2.0);
    double factor = 0;
    if (time_ball_point < 1 && NewGoalie) factor = time_ball_factor;
    double needacc = (me2target.mod() - startVel * time_ball_point) * 2 * std::exp(factor * time_ball_point) / pow(time_ball_point, 2.0);
    double endVel = needacc * time_ball_point + startVel;
//    wasteVel
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-180*10),QString("time: %1").arg(time_ball_point).toLatin1(),0);
    if (endVel <= GOALIE_CAPABILITY.maxSpeed && needacc <= GOALIE_CAPABILITY.maxAccel){
        if(DEBUG) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-170*10),QString("OKK: %1").arg(needacc).toLatin1(),0);
        }
        needacc = needacc * 1.72;//1.1;
        mode = 1;
    }
    else if(needacc <= GOALIE_CAPABILITY.maxAccel){
        if(DEBUG) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-170*10),QString("ODK: %1").arg(needacc).toLatin1(),0);
        }
        needacc = pow(startVel-GOALIE_CAPABILITY.maxSpeed, 2.0) / (2.0 * GOALIE_CAPABILITY.maxSpeed*time_ball_point-me2target.mod());
        mode = 2;
    }
    else{
        if(DEBUG) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-170*10),QString("FUCK: %1").arg(needacc).toLatin1(),0);
        }
//        needacc = GOALIE_CAPABILITY.maxAccel;
        mode = 3;
    }
    if (NewGoalie){
        needacc = 1.1 * (me2target.mod() - startVel * time_ball_point) * 2 * std::exp(factor * time_ball_point) / pow(time_ball_point, 2.0);
    }
    CVector crossVel = (startVel + needacc / PARAM::Vision::FRAME_RATE) * me2target.unit();
    // if(needacc < 0)crossVel = needacc / PARAM::Vision::FRAME_RATE * me2target.unit();
    CVector paralVel = std::copysign(std::fmax(std::abs(wasteVel) - GOALIE_CAPABILITY.maxAccel / PARAM::Vision::FRAME_RATE, 0), wasteVel) * me2target.unit().rotate(M_PI/2.0);
    if(DEBUG) {
        GDebugEngine::Instance()->gui_debug_line(me.Pos(),me.Pos() + crossVel, COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(),me.Pos() + paralVel, COLOR_RED);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(),me.Pos()+me.RawVel(),COLOR_PURPLE);
    }
    return  crossVel + paralVel;
}

// padding positive means smaller area, padding negative means larger area
bool in_our_penalty(const CGeoPoint& pos,double padding){
    if(pos.x() > MIN_X + padding && pos.x() < MAX_X - padding && pos.y() > MIN_Y + padding && pos.y() < MAX_Y - padding)
        return true;
    return false;
}
double get_defence_direction(const CGeoPoint & pos){
    double leftPostToBallDir = (pos - LEFT_GOAL_POST).dir();
    double rightPostToBallDir = (pos - RIGHT_GOAL_POST).dir();
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_line(pos,LEFT_GOAL_POST,6);
        GDebugEngine::Instance()->gui_debug_line(pos,RIGHT_GOAL_POST,6);
    }
    return Utils::Normalize((leftPostToBallDir + rightPostToBallDir) / 2 + PARAM::Math::PI);
}
//CGeoPoint make_into_penalty(const CGeoPoint& pos,double distance){

//}
// avoid reflict from our defender's ass
bool checkOneCollision(const PlayerVisionT& test_robot,const CGeoSegment& ballLine){
    if(test_robot.Valid() && in_our_penalty(test_robot.Pos(),-100*10)){
        if(DEBUG) GDebugEngine::Instance()->gui_debug_robot(test_robot.RawPos(),test_robot.RawDir(),COLOR_CYAN);
        auto projection = ballLine.projection(test_robot.Pos());
        auto distance = (projection-test_robot.Pos()).mod();
        if(distance < PARAM::Vehicle::V2::PLAYER_SIZE){
            if(DEBUG){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500*10,-120*10),"CAN_INTER but COLLISION",COLOR_RED);
                GDebugEngine::Instance()->gui_debug_robot(test_robot.RawPos(),test_robot.RawDir(),COLOR_GREEN);
                GDebugEngine::Instance()->gui_debug_line(test_robot.RawPos(),projection,COLOR_GREEN);
            }
            return true;
        }
    }
    return false;
}
bool checkCollision(const CVisionModule* pVision,int goalie,const CGeoSegment& ballLine){
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(checkOneCollision(pVision->theirPlayer(i),ballLine)){
            return true;
        }
        if(i!= goalie && checkOneCollision(pVision->ourPlayer(i),ballLine)){
            return true;
        }
    }
    return false;
}
}
