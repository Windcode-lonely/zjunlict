#include <fmt/core.h>
#include "ZBreak.h"
#include "GDebugEngine.h"
#include <VisionModule.h>
#include "RobotSensor.h"
#include "skill/Factory.h"
#include <utils.h>
#include "TaskMediator.h"
#include "SkillUtils.h"
#include "parammanager.h"
#include "BestPlayer.h"
#include "kickregulation.h"
#include "ShootModule.h"
#include "CircleMotionV2.h"
namespace {
    bool VERBOSE;
    double SHOOT_ACCURACY;
    double PASS_ACCURACY;
    double MAX_ACC;
    double MAX_VEL;
    double MAX_ROT_ACC;
    double MAX_ROT_SPEED;
    double CHECK_OBSTCLE_DIST;
    double DRIBBLE_DIST;
    double NEED_PUSH_DIST;
    double CHIP_ACCURACY = 5;
    bool USE_QUICK_KICK = true;
    bool safeMode;
    bool staticMode;
    bool aroundBallTurnMode;
    bool pushMode;
    bool testMode;
    enum {
        SIDEMOVE = 1,
        DRIBBLE = 2,
        MARSEILLETURN = 3,     //不用
        AroundBallTurn = 4,    //不用
        PUSHTURN = 5,          //不用
        QUICKKICK = 6          //不用
    };
    int maxFrared = 210;
    int MOVEPOINT_UPDATE_INTERVAL = 30;
    const double DEBUG_TEXT_HIGH = 23*10;
    const int MOD_NUM = 2;
    const int ANGEL_MOD[MOD_NUM+1] = {0,4,8};
    const int RADIUS = PARAM::Vehicle::V2::PLAYER_SIZE*1.4;
    const int MOVE_RADIUS = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    bool checkCanKick(const CGeoPoint& ballPos,const CGeoPoint& target,const double meDir, const CGeoPoint& enemy,const bool isChip = false,bool isShootGoal = false,const bool VERBOSE=false);
    CGeoPoint calc_point(const CVisionModule* pVision, const int vecNumber,const CGeoPoint& target ,const CGeoPoint& dribblePoint ,const bool isChip,bool& canShoot,bool& needBreakThrough, bool isShootGoal = false);
}

CZBreak::CZBreak():grabMode(DRIBBLE),last_mode(DRIBBLE){
    ZSS::ZParamManager::instance()->loadParam(VERBOSE,"Debug/ZBreak",false);
    ZSS::ZParamManager::instance()->loadParam(SHOOT_ACCURACY,"ZBreak/SHOOT_ACCURACY",5);
    ZSS::ZParamManager::instance()->loadParam(PASS_ACCURACY,"ZBreak/PASS_ACCURACY",3);
    ZSS::ZParamManager::instance()->loadParam(CHIP_ACCURACY,"ZBreak/CHIP_ACCURACY",5);
    ZSS::ZParamManager::instance()->loadParam(MAX_ACC,"ZBreak/MAX_ACC",350*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_VEL,"ZBreak/MAX_VEL",150*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_ROT_ACC,"ZBreak/MAX_ROT_ACC",20);
    ZSS::ZParamManager::instance()->loadParam(MAX_ROT_SPEED,"ZBreak/MAX_ROT_SPEED",20);
    ZSS::ZParamManager::instance()->loadParam(CHECK_OBSTCLE_DIST,"ZBreak/CHECK_OBSTCLE_DIST",150*10);
    ZSS::ZParamManager::instance()->loadParam(DRIBBLE_DIST,"ZBreak/DRIBBLE_DIST",70*10);
    ZSS::ZParamManager::instance()->loadParam(NEED_PUSH_DIST,"ZBreak/NEED_PUSH_DIST",700);
    ZSS::ZParamManager::instance()->loadParam(safeMode,"ZBreak/safeMode",false);
    ZSS::ZParamManager::instance()->loadParam(staticMode,"ZBreak/staticMode",false);
    ZSS::ZParamManager::instance()->loadParam(aroundBallTurnMode,"ZBreak/aroundBallTurnMode",false);
    ZSS::ZParamManager::instance()->loadParam(USE_QUICK_KICK,"ZBreak/USE_QUICK_KICK",true);
    ZSS::ZParamManager::instance()->loadParam(pushMode,"ZBreak/pushMode",true);
    ZSS::ZParamManager::instance()->loadParam(MOVEPOINT_UPDATE_INTERVAL, "ZBreak/MPInterVal", 30);
    ZSS::ZParamManager::instance()->loadParam(testMode,"ZBreak/testMode",false);
    // ZSS::ZParamManager::instance()->loadParam(MARKING_DIST, "ZAttackNew/MARKING_DIST", 800);
    // ZSS::ZParamManager::instance()->loadParam(MARKING_ANGLE, "ZAttackNew/MARKING_ANGLE", PARAM::Math::PI/2.2);

    rotdir = 0;
}
void CZBreak::plan(const CVisionModule* pVision) {
    if ((pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1)){
        grabMode = DRIBBLE;
        last_mode = DRIBBLE;
        move_point = CGeoPoint(-9999*10, -9999*10);
        dribblePoint = CGeoPoint(-9999*10,-9999*10);
        isDribble = false;
        fraredOn = 0;
        fraredOff = 0;
    }
    const MobileVisionT& ball = pVision->ball();
    const CGeoPoint passTarget = task().player.pos;
    int vecNumber = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNumber);
    const int oppNum = ZSkillUtils::instance()->getTheirBestPlayer();
    const PlayerVisionT& enemy = pVision->theirPlayer(oppNum);
    double power = task().player.kickpower;
    const bool isChip = (task().player.kick_flag & PlayerStatus::CHIP);
    const bool setKick = (task().player.kick_flag & PlayerStatus::KICK);
    const bool forceKick = (task().player.kick_flag & PlayerStatus::FORCE_KICK);

    const CVector me2Ball = ball.Pos() - me.RawPos();
    const CVector me2enemy = enemy.RawPos() - me.RawPos();
    const CVector me2target = passTarget - me.RawPos();
//    double finalDir;
    CGeoPoint final_target = passTarget;
    bool canShoot = true;
    bool needBreakThrough = task().player.ispass;
    if(VERBOSE) GDebugEngine::Instance()->gui_debug_msg(ball.Pos(), QString("needBreakThrough: %1").arg(needBreakThrough).toLatin1());
    if(testMode) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 600), QString("ZBreak in testMode!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!").toLatin1(), COLOR_GREEN);
    bool shootGoal = Utils::InTheirPenaltyArea(final_target, 0);
    bool canShootGoal = false;
    if(shootGoal) {
//        final_target = CGeoPoint(PARAM::Field::PITCH_LENGTH/2,0);
//        canShootGoal = ShootModule::Instance()->generateBestTarget(pVision,final_target,ball.Pos());
        final_target = ShootModule::Instance()->getBestTarget();
        canShootGoal = ShootModule::Instance()->canShoot();
    }

    // 传球精度控制
    double precision = isChip ? CHIP_ACCURACY : (shootGoal ? SHOOT_ACCURACY : PASS_ACCURACY);

    bool frared = RobotSensor::Instance()->IsInfraredOn(vecNumber);
    if((dribblePoint-RobotSensor::Instance()->dribblePoint(vecNumber)).mod()>0.1){
        dribblePoint = RobotSensor::Instance()->dribblePoint(vecNumber);
    }
    fraredOn = RobotSensor::Instance()->fraredOn(vecNumber);
    fraredOff = RobotSensor::Instance()->fraredOff(vecNumber);

    // calculate move point
    CGeoPoint realTimeMovePoint = calc_point(pVision, vecNumber, final_target, dribblePoint, isChip, canShoot, needBreakThrough);
    if(testMode){
        realTimeMovePoint = calc_point(pVision, vecNumber, final_target, dribblePoint, isChip, canShoot, needBreakThrough);
    }
    if(pVision->getCycle() - movePointCycle > MOVEPOINT_UPDATE_INTERVAL) {
        move_point = realTimeMovePoint;
        movePointCycle = pVision->getCycle();
    }

    TaskT grabTask(task());
    /*********************** judge mode ********************/
    if(fraredOn > 30 /*|| needBreakThrough*/) {
        grabMode = SIDEMOVE;
    } else if(fraredOff > 7) {
        grabMode = DRIBBLE;
    }
    if(frared && last_mode == SIDEMOVE) grabMode = SIDEMOVE;

    //can see ball but has frared, sucking some robot's ass
    bool ballInfront = me2Ball.mod() < 20*10 && fabs(Utils::Normalize(me.Dir() - me2Ball.dir())) < PARAM::Math::PI/4;
    if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,40*10),QString("j:%1 %2 %3").arg(frared).arg(!ballInfront).arg(fabs(me.RotVel())).toLatin1());
    if(frared && me2enemy.mod() < 24*10 && ball.Valid() && !ballInfront){
        fraredOn  = 0;
        fraredOff = 0;
        frared = false;
        grabMode = DRIBBLE;
    }

    int selfpass_rotdir = 0;
    double selfpass_radius = 100;
    // if (marseilleTurnCheck(pVision, selfpass_rotdir, selfpass_radius)) grabMode = MARSEILLETURN;
    // else if (aroundBallTurnCheck(pVision, passTarget)) grabMode = AroundBallTurn;
    if (aroundBallTurnCheck(pVision, passTarget)) grabMode = AroundBallTurn;

    // check quick kick
    if(fraredOn > 10 && USE_QUICK_KICK) {
        bool canQuickKick = true;

        std::vector<int> enemyNumVec;
        if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), 1000, enemyNumVec, 0)) {
            for(auto enemyNum : enemyNumVec) {
                auto enemy = pVision->theirPlayer(enemyNum);
                CVector me2enemy = enemy.Pos() - me.Pos();
                double toTargetEnemyDirDiff = fabs(Utils::Normalize(me2enemy.dir() - me2target.dir()));
                double toMeEnemyDirDiff = fabs(Utils::Normalize(me2enemy.dir() - me.Dir()));

                bool enemyBlockTarget = toTargetEnemyDirDiff < PARAM::Math::PI/5 && checkCanKick(ball.Pos(), final_target, me.Dir(), enemy.Pos(), isChip,shootGoal);
                bool enemyInFront = toMeEnemyDirDiff < PARAM::Math::PI/3;
                bool enemyTooClose = me2enemy.mod() < PARAM::Vehicle::V2::PLAYER_SIZE*2 && toMeEnemyDirDiff < PARAM::Math::PI/1.5;

                if(enemyBlockTarget/*  || enemyInFront */ || enemyTooClose) {
                    canQuickKick = false;
                    break;
                }
            }
        }

        if(canQuickKick) {
            grabMode = QUICKKICK;
        }
    }

    // check push turn
    if((grabMode == SIDEMOVE || (frared && last_mode == PUSHTURN)) && pushMode) {
        grabMode = PUSHTURN;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1000,-1000),QString("pushMode: %1").arg(pushMode).toLatin1(),0);
    }

    last_mode = grabMode;

    if(Utils::InOurPenaltyArea(passTarget,0))
        canShoot = false;
    /*********************** set subTask ********************/
    if(grabMode == SIDEMOVE) {
        if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Side Move", COLOR_CYAN);
        if(VERBOSE) GDebugEngine::Instance()->gui_debug_arc(move_point, 8*10, 0.0, 360.0, COLOR_GREEN);
        if(VERBOSE) GDebugEngine::Instance()->gui_debug_line(dribblePoint, move_point, COLOR_ORANGE);

        auto target_ball_pos = move_point;
        auto target_dir = (final_target-move_point).dir();
        qDebug() << target_dir << final_target.x() << final_target.y();
        if(safeMode) {
            if((move_point - me.Pos()).mod() > NEED_PUSH_DIST){
                target_dir = (move_point-me.Pos()).dir();
            }
        }
        grabTask.player.pos = target_ball_pos+Utils::Polar2Vector(-MOVE_RADIUS,me.Dir());


        bool emergencyKick = false; // 有人来抢，紧急出球 mly 6.11 同理getball
        double sectorHalfAng = 45.0 * PARAM::Math::PI / 180.0;
        double sectorDist = 800.0;
        for (int i = 0; i < PARAM::Vehicle::V2::PLAYER_SIZE; ++i) {
            const PlayerVisionT &enemy = pVision->theirPlayer(i);
            if (!enemy.Valid()) continue;
            double enemyPredictDist = enemy.Vel().mod() * PARAM::Vision::FRAME_RATE * 5;
            CGeoPoint enemyFuturePos = enemy.Pos() + Utils::Polar2Vector(enemyPredictDist, enemy.Vel().dir());
            CVector rel = enemyFuturePos - me.RawPos();
            if (rel.mod() > sectorDist) continue;
            double angDiff = fabs(Utils::Normalize(rel.dir() - me.Dir()));
            if (angDiff <= sectorHalfAng) { emergencyKick = true; break; }
            if (rel.mod() < PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER + PARAM::Field::BALL_SIZE + 50) { emergencyKick = true; break; }
        }

        double me2target_dir_diff = fabs(Utils::Normalize(me.Dir() - (passTarget - me.Pos()).dir()));
        if(emergencyKick && me2target_dir_diff < PARAM::Math::PI/6) {
            grabTask.player.pos = me.Pos() + Utils::Polar2Vector(MOVE_RADIUS, me.Dir());
        }

        grabTask.player.angle = Utils::Normalize(target_dir + KickRegulation::instance()->getZbreakRegulateAngle(vecNumber));
        // grabTask.player.angle = dir ? dir.value() : target_dir;
        if(staticMode){
            grabTask.player.pos = me.Pos();
        }
        if(Utils::InTheirPenaltyArea(grabTask.player.pos, 40*10) || Utils::InTheirPenaltyArea(me.Pos(), 40*10)) {
            grabTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(grabTask.player.pos, 40*10);
        }
        //wang lijie find: bug!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        // force BREAK_THROUGH
        if((shootGoal && canShootGoal)){
            grabTask.player.flag = PlayerStatus::DRIBBLING;
        }else{
            grabTask.player.flag = PlayerStatus::DRIBBLING | PlayerStatus::BREAK_THROUGH;
        }
        grabTask.player.max_acceleration = MAX_ACC;
        grabTask.player.max_deceleration = MAX_ACC;
        grabTask.player.max_speed = MAX_VEL;
        grabTask.player.max_rot_acceleration = MAX_ROT_ACC;
        grabTask.player.max_rot_speed = MAX_ROT_SPEED;
        // if(isChip){
        //     grabTask.player.max_acceleration = MAX_ACC + 500;
        //     grabTask.player.max_deceleration = MAX_ACC + 500;
        //     grabTask.player.max_speed = MAX_VEL + 500;
        //     grabTask.player.max_rot_acceleration = MAX_ROT_ACC + 10;
        //     grabTask.player.max_rot_speed = MAX_ROT_SPEED + 10;
        // }
        grabTask.player.path_plan_in_circle = true;
        grabTask.player.path_plan_circle_center = dribblePoint;
        grabTask.player.path_plan_circle_radius = 100*10; // 防止挤出去
        grabTask.player.use_dir = false;
        grabTask.player.need_rot_to_angle = (canShoot && setKick) || shootGoal;
        // if(staticMode) {
        //     double radius = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
        //     grabTask.player.pos = ball.Pos();
        //     grabTask.player.rotate_radius = radius;
        //     grabTask.player.style = 2; //ronaldo turn
        //     grabTask.player.dribble_power = 1; //dribble_power
        //     grabTask.player.angle = (final_target-me.RawPos()).dir(); //circle_out_angle
        //     grabTask.player.max_rot_speed = 15; //wmax

        //     if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "SideMode", COLOR_CYAN);
        //     grabTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
        // }
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(grabTask));
//        setSubTask(TaskFactoryV2::Instance()->StopRobot(grabTask));
        GDebugEngine::Instance()->gui_debug_arc(dribblePoint,100*10,0,360,COLOR_BLACK);
    }

    if(grabMode == DRIBBLE) {
        // move_point = calc_point(pVision, vecNumber, final_target, dribblePoint, isChip, canShoot, needBreakThrough);
        if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Dribble", COLOR_CYAN);
        CGeoPoint target = final_target;
//        double dir;
//        if(ball.Valid()) target = ball.Pos() + Utils::Polar2Vector(5*10, enemy.Dir());
//        else target = enemy.Pos() + Utils::Polar2Vector(5*10, enemy.Dir());
//        if(ball.Valid()) dir = me2Ball.dir();
//        else dir = me2enemy.dir();
        // if(me2Ball.mod() > 50*10 || ball.Vel().mod() > 50*10){
            setSubTask(PlayerRole::makeItGetBallV4(vecNumber, PlayerStatus::RUSH|PlayerStatus::DRIBBLE|PlayerStatus::SAFE, target, CGeoPoint(999*10, 999*10), 0));
        // }else{
        //     if(!Utils::IsInField(target,PARAM::Vehicle::V2::PLAYER_SIZE+PARAM::Field::BALL_SIZE*2))
        //         target = Utils::MakeInField(target,PARAM::Vehicle::V2::PLAYER_SIZE+PARAM::Field::BALL_SIZE*2);
        //     setSubTask(PlayerRole::makeItGoto(vecNumber, target, dir, ballInfront ? PlayerStatus::NOT_AVOID_THEIR_VEHICLE : 0));
        // }
    }

    if (grabMode == MARSEILLETURN) {
        grabTask.player.pos = ball.Pos();
        grabTask.player.rotate_radius = selfpass_radius;
        grabTask.player.style = 0; //Xavi turn
        grabTask.player.dribble_power = 3;
        grabTask.player.rotdir = selfpass_rotdir;
        if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "Marseilleturn", COLOR_CYAN);
        grabTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(grabTask));
    }

    if (grabMode == AroundBallTurn) {
        double radius = 120;
        double angleDiff = Utils::Normalize((final_target - me.RawPos()).dir()-me.Dir());
        grabTask.player.pos = ball.Pos();
        grabTask.player.rotate_radius = radius;
        grabTask.player.style = fabs(angleDiff) > PARAM::Math::PI / 4 ? AroundTurnV2 : Cristiano_Ronaldo_dos_Santos_Aveiro_Turn;
        grabTask.player.dribble_power = 3; //dribble_power
        grabTask.player.angle = (final_target-me.RawPos()).dir(); //circle_out_angle
        grabTask.player.max_rot_speed = 15; //wmax

        if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "AroundBallTurn", COLOR_CYAN);
        grabTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(grabTask));
    }

    if (grabMode == PUSHTURN) {
        // double radius = 120;
        // CVector meVec = Utils::Polar2Vector(1, me.Dir());
        // double angleDiff = (final_target - me.RawPos()).theta(meVec);
        // int rotdir = angleDiff > 0 ? 1 : -1;
        // CGeoPoint rot_center = me.RawPos() + meVec.rotate(rotdir*PARAM::Math::PI/2).unit()*radius;
        // grabTask.player.rotate_radius = radius;
        // grabTask.player.style = 0; //Xavi turn
        // grabTask.player.pos = rot_center;
        // grabTask.player.angle = (final_target - me.RawPos()).dir();
        // grabTask.player.dribble_power = 3;
        // grabTask.player.max_speed = 1000;

        // if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "PUSHTURN_SAFE", COLOR_CYAN);
        // grabTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
        // setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(grabTask));

        // CVector me2MovePoint = move_point - me.RawPos();
        // CGeoSegment me2movePointSeg = CGeoSegment(me.RawPos(), move_point);
        // CGeoPoint enemyProj = me2movePointSeg.projection(enemy.RawPos());
        // CVector enemy2Proj = enemyProj - enemy.RawPos();
        // bool enemyOnMoveLine = (enemy2Proj.mod() < PARAM::Vehicle::V2::PLAYER_SIZE && me2movePointSeg.IsPointOnLineOnSegment(enemyProj)) || (me2enemy.dir() - me.Dir() < PARAM::Math::PI/3 && me2enemy.mod() < PARAM::Vehicle::V2::PLAYER_SIZE*3);
        // CGeoPoint pushTarget = move_point;
        // TaskT myTask(task());

        // double push_thres = 300;

        // if(enemyOnMoveLine) {
        //     CGeoPoint candidate_pos1 = me.RawPos() + Utils::Polar2Vector(1000,me2enemy.dir() + PARAM::Math::PI/2.5);
        //     CGeoPoint candidate_pos2 = me.RawPos() + Utils::Polar2Vector(1000,me2enemy.dir() - PARAM::Math::PI/2.5);

        //     double candi2me_1 = (candidate_pos1 - me.RawPos()).mod();
        //     double candi2me_2 = (candidate_pos2 - me.RawPos()).mod();
        //     double candi2dribble_1 = (candidate_pos1 - dribblePoint).mod();
        //     double candi2dribble_2 = (candidate_pos2 - dribblePoint).mod();



        //     pushTarget = candi2me_1 * candi2dribble_1 < candi2me_2 * candi2dribble_2 ? candidate_pos1 : candidate_pos2;


        //     if(VERBOSE) {
        //         GDebugEngine::Instance()->gui_debug_line(me.RawPos(), candidate_pos1, COLOR_ORANGE);
        //         GDebugEngine::Instance()->gui_debug_line(me.RawPos(), candidate_pos2, COLOR_ORANGE);
        //         GDebugEngine::Instance()->gui_debug_x(pushTarget, COLOR_ORANGE);

        //         GDebugEngine::Instance()->gui_debug_line(enemy.RawPos(), enemyProj, COLOR_GREEN);
        //         GDebugEngine::Instance()->gui_debug_line(me.RawPos(), move_point, COLOR_GREEN);
        //     }
        // }

        // // push vel calculate
        // double basic_vel = 1500;
        // double pushAngle = (pushTarget-me.RawPos()).dir();
        // double pushAngleDiff = fabs(Utils::Normalize(pushAngle - me.Dir()));

        // double push_vel = basic_vel * me2MovePoint.mod() / 600 * (M_PI/2 - std::min(pushAngleDiff, M_PI/2)) / M_PI/2;
        // push_vel = std::min(push_vel, basic_vel);

        // if((me2MovePoint.mod() < push_thres || aroundBallTurnCheck(pVision, passTarget)) && !enemyOnMoveLine) {

        //     myTask.player.vel = CVector(0, 0);
        //     myTask.player.angle = (final_target-me.RawPos()).dir();
        //     if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "        Toward", COLOR_CYAN);

        // }
        // // else if(enemyOnMoveLine) {
        // //         double markingAngle = (ball.RawPos() - enemy.RawPos()).dir();
        // //         double pushAngle = (pushTarget-me.RawPos()).dir();
        // //         double markingRatio = 0.5;

        // //         myTask.player.vel = CVector(push_vel, 0).rotate(me.Dir());
        // //         myTask.player.angle = markingAngle * markingRatio + pushAngle * (1 - markingRatio);
        // //         if (VERBOSE) {
        // //             GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "        Marking", COLOR_CYAN);
        // //         }
        // // }
        // else {
        //     myTask.player.vel = CVector(push_vel, 0).rotate(me.Dir());
        //     myTask.player.angle = (pushTarget-me.RawPos()).dir();

        //     if(VERBOSE) {
        //         GDebugEngine::Instance()->gui_debug_x(pushTarget, COLOR_ORANGE);
        //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "        Forward", COLOR_CYAN);
        //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(1.4*DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), QString("p: %1 %2 %3").arg(push_vel).arg(pushAngleDiff).arg(me2MovePoint.mod()).toLatin1(), COLOR_CYAN);
        //     }
        // }
        // // if(true) {

        // //         double markingAngle = (ball.RawPos() - enemy.RawPos()).dir();
        // //         double pushAngle = (pushTarget-me.RawPos()).dir();
        // //         double markingRatio = 0.5;

        // //         myTask.player.vel = CVector(push_vel, 0).rotate(me.Dir());
        // //         myTask.player.angle = markingAngle * markingRatio + pushAngle * (1 - markingRatio);
        // //         if (VERBOSE) {
        // //             GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "        Marking", COLOR_CYAN);
        // //         }
        // // }

        // myTask.player.pos = ball.RawPos();
        // myTask.player.rotate_radius = 200;
        // myTask.player.style = 2; //style
        // myTask.player.dribble_power = 2;
        // myTask.player.max_rot_speed = 5; //wmax
        // setSubTask(TaskFactoryV2::Instance()->CircleMoveV2(myTask));

        double dirDiff = Utils::Normalize(me2enemy.dir() - me2target.dir());
        double dir_switch_thres = PARAM::Math::PI/5;
        if(rotdir == 0) rotdir = dirDiff > 0 ? -1 : 1;
        else if (rotdir == -1) rotdir = dirDiff > -dir_switch_thres ? -1 : 1;
        else if (rotdir == 1) rotdir = dirDiff > dir_switch_thres ? -1 : 1;

        if(fabs(dirDiff) > PARAM::Math::PI/4) {
            double radius = 120;
            grabTask.player.rotate_radius = radius;
            grabTask.player.style = 2; //ronaldo turn
            grabTask.player.max_rot_speed = 15; //wmax
            if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "        Rotate", COLOR_CYAN);
        }

        double pushAngOffset = PARAM::Math::PI / 3;
        double pushAng = enemy.Dir()+PARAM::Math::PI+pushAngOffset*rotdir;

        CGeoPoint ballPushPos = enemy.Pos()+Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER,enemy.Dir())+Utils::Polar2Vector(120,enemy.Dir()-PARAM::Math::PI/2);
        CGeoPoint mePushPos = ballPushPos + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER,pushAng+PARAM::Math::PI);
        

        CGeoPoint kissPos = enemy.Pos()+Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER*2,enemy.Dir());

        // grabTask.player.pos = kissPos;
        grabTask.player.pos = mePushPos;
        grabTask.player.angle = pushAng;

        // setSubTask(PlayerRole::makeItGoto(vecNumber, mePushPos, pushAng, task().player.flag));
        // setSubTask(PlayerRole::makeItGoto(vecNumber, kissPos, enemy.Dir()+PARAM::Math::PI+pushAngOffset*rotdir, task().player.flag));
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(grabTask));

        if (VERBOSE) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "PushTurn", COLOR_CYAN);
        }
    }

    if(grabMode == QUICKKICK) {
        int quickKickFlag = task().player.kick_flag | PlayerStatus::RUSH | PlayerStatus::DRIBBLE;
        setSubTask(PlayerRole::makeItGetBallV4(vecNumber,quickKickFlag, final_target, CGeoPoint(999*10, 999*10), power, precision));

        if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos() + Utils::Polar2Vector(DEBUG_TEXT_HIGH, -PARAM::Math::PI/1.5), "QuickKick", COLOR_CYAN);
    }

    if (grabMode == MARSEILLETURN || grabMode == AroundBallTurn || grabMode == PUSHTURN)
        {
            canShoot = true;
            for (int i=0;i<PARAM::Field::MAX_PLAYER;i++)
            {
                auto enemy = pVision->theirPlayer(i);
                if (me.Pos().dist(enemy.Pos()) > CHECK_OBSTCLE_DIST) continue;
                canShoot &= checkCanKick(me.Pos(),final_target,me.Dir(),enemy.Pos(),isChip,shootGoal);
            }
        }

    /******************************/
    if (VERBOSE) {
        GDebugEngine::Instance()->gui_debug_line(me.Pos(),final_target, COLOR_GREEN);
    }
    
    auto vel_vertical_target = std::sin(me.Vel().dir()-me2target.dir())*me.Vel().mod();
    if(Utils::InOurPenaltyArea(final_target,0))
        canShoot = false;
//     if(Utils::InTheirPenaltyArea(passTarget, 0)){
// //        canShoot = KickDirection::Instance()->getKickValid();
//         power = ZSS::ZParamManager::instance()->value("Shoot/FlatKickMax",630*10).toInt();
//     }
    // if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,50*10),QString("s:%1 %2 %3 %4").arg(canShoot).arg(vel_vertical_target).arg(fabs(me.RotVel())).arg(ballInfront).toLatin1(),COLOR_GREEN);
    if(!testMode){
        if(forceKick){
            if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,20*10),QString("Force kick!!! power:%1").arg(power).toLatin1(),COLOR_GREEN);
            KickStatus::Instance()->setKick(vecNumber, power);
        }
        else{
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,20*10),"ZBreak 1",COLOR_GREEN);
            bool isTurnAroundBall = (grabMode == AroundBallTurn || last_mode == AroundBallTurn);
            double origin_power = power;
            power = KickRegulation::instance()->regulateCheck(vecNumber, power, (final_target-me.Pos()).dir(), isChip, precision*PARAM::Math::PI/180.0, isTurnAroundBall,true);
            if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,20*10),QString("ss:%1 %2 %3 %4 %5").arg(canShoot).arg(setKick).arg(power).arg(canShootGoal).arg(isChip).toLatin1(),COLOR_GREEN);
            
            if ((setKick && canShoot) && ((shootGoal && canShootGoal) || !shootGoal)) {
                if((shootGoal && canShootGoal) && !(power > 0.1)){  // 射门时只要能踢就踢
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,40*10),"ZBreak 2",COLOR_GREEN);

                    double shootDir = KickRegulation::instance()->getBallVel(vecNumber, origin_power, (final_target - me.Pos()).dir(), true);
                    CGeoLine shootLine(ball.Pos(), shootDir);
                    CGeoLine goalLine(CGeoPoint(PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::GOAL_WIDTH/2), CGeoPoint(PARAM::Field::PITCH_LENGTH/2, PARAM::Field::GOAL_WIDTH/2));
                    CGeoPoint shootTarget = shootLine.Intersection(goalLine);
                    if(abs(shootTarget.y()) < PARAM::Field::GOAL_WIDTH/2 - 50){ // 朝向在球门内
                        std::vector<CGeoPoint> enemy_points;
                        static double PREDICT_ENEMY_FRAME = ZSS::ZParamManager::instance()->value("ZBreak/predictEnemyFrame",1.5).toDouble();
                        bool ableToShoot = true;
                        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
                            auto test_enemy = pVision->theirPlayer(i);
                            // int goalienum = ZSkillUtils::instance()->getTheirGoalie();
                            // if(Utils::InTheirPenaltyArea(test_enemy.Pos(), -20) && (i != goalienum) ) continue;  
                            if(test_enemy.Valid() && test_enemy.Pos().x() > me.Pos().x()){  // 检查是否会被拦截
                                const CGeoPoint predictEnemyPos = test_enemy.Pos() + PREDICT_ENEMY_FRAME*test_enemy.Vel()*1.0/PARAM::Vision::FRAME_RATE;
                                enemy_points.push_back(predictEnemyPos);
                            }
                            for(auto& test_enemy : enemy_points){
                                ableToShoot &= checkCanKick(ball.Pos(), shootTarget, shootDir, test_enemy, false, true, true);
                            }
                        }
                        if(ableToShoot){
                            KickStatus::Instance()->setKick(vecNumber, origin_power);
                            if (VERBOSE) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,40*10),QString("Can shoot NOW!!! power:%1").arg(origin_power).toLatin1(),COLOR_GREEN);
                        }
                    }
                }
                else if(power > 0.1){
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,40*10),"ZBreak 3",COLOR_GREEN);
                    if(!isChip) KickStatus::Instance()->setKick(vecNumber, power);
                    else if(fraredOn >= 20) KickStatus::Instance()->setChipKick(vecNumber, power);
                    // else if(fraredOn >= 1  /*&&  (me.Pos().dist(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos())) > 240 */ ) KickStatus::Instance()->setChipKick(vecNumber, power);
                }
            }
        }
    }

//    double predictDir=0.0;
//    auto predictBallVel = KickRegulation::instance()->predictWithKickPower(vecNumber,1000);
//    predictDir = predictBallVel.dir();
//    GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(-500,-500),me.RawPos()+CVector(-500,-500)+Utils::Polar2Vector(1000,predictDir),4);
//    GDebugEngine::Instance()->gui_debug_line(me.RawPos(),me.RawPos()+Utils::Polar2Vector(3000,predictDir),8);
//    GDebugEngine::Instance()->gui_debug_msg(me.RawPos()+CVector(-500,-500),fmt::format("pd:{:.0f}",predictDir*180/M_PI).c_str(),4);
    if(grabMode != PUSHTURN)
        DribbleStatus::Instance()->setDribbleCommand(vecNumber,3);
    _lastCycle = pVision->getCycle();
    return CStatedTask::plan(pVision);
}

CPlayerCommand* CZBreak::execute(const CVisionModule* pVision) {
    if (subTask()) {
        return subTask()->execute(pVision);
    }
    return nullptr;
}

namespace  {
    //calc_point(pVision, vecNumber, final_target, dribblePoint, isChip, canShoot, needBreakThrough);
    bool checkCanKick(const CGeoPoint& ballPos,const CGeoPoint& target,const double meDir, const CGeoPoint& enemy,const bool isChip, const bool isShootGoal,const bool VERBOSE){  
        
        // if(!isShootGoal){
        //     if(Utils::InTheirPenaltyArea(enemy, -20)) return true;
        // }

         // do not check their goalie
        if(Utils::InTheirPenaltyArea(enemy, -20)) return true;

        const CGeoSegment test_seg(ballPos,target);
        const auto projection = test_seg.projection(enemy);
        const auto projection_dist = (projection-enemy).mod();
        const auto to_projection_dist = (projection-ballPos).mod();
        const auto straight_dist = (enemy-ballPos).mod();
        bool canKick = true;
        double dir = (target - ballPos).dir();
        CVector ball2enemy = enemy - ballPos;

        // if(ballPos.x() > PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH){
        //     if (std::fabs(Utils::Normalize(meDir - dir)) > 10 * PARAM::Math::PI / 180){
        //         canKick = false;
        //     }
        // }
        // else if(std::fabs(Utils::Normalize(meDir - dir)) > 30 * PARAM::Math::PI / 180){
        //     canKick = false;
        // }

        if(isChip){
            if(ball2enemy.mod() < 240 && fabs(ball2enemy.theta(Utils::Polar2Vector(1,dir))) < 25 * PARAM::Math::PI /180) canKick = false;
        }else{
            double proj_factor, to_proj_factor;
            if(isShootGoal) {
                proj_factor = 2.0;
                to_proj_factor = 1.0;
            }
            else {
                proj_factor = 0.6;
                to_proj_factor = 1.0;
            }
            bool enemyMayBlock = projection_dist<std::max(/*straight_dist*0.28,*/0.0,proj_factor*RADIUS);
            // bool enemyTooClose = to_projection_dist > to_proj_factor*PARAM::Vehicle::V2::PLAYER_SIZE;
            bool enemyInWay = to_projection_dist > to_proj_factor*PARAM::Vehicle::V2::PLAYER_SIZE;
            if(test_seg.IsPointOnLineOnSegment(projection) &&
                enemyMayBlock /*&& enemyInWay*/){
                canKick = false;

                if (VERBOSE) {
                    GDebugEngine::Instance()->gui_debug_line(enemy,projection,COLOR_RED);
                    GDebugEngine::Instance()->gui_debug_msg(enemy+CVector(-100,100), "BLOCK!!",COLOR_ORANGE);
                    GDebugEngine::Instance()->gui_debug_msg(enemy,fmt::format("{:.2f},{:.2f}",projection_dist/RADIUS,projection_dist/straight_dist).c_str(),COLOR_PURPLE);
                }
            }
            
        }
        return canKick;
    }

    CGeoPoint calc_point(const CVisionModule* pVision, const int vecNumber,const CGeoPoint& target ,const CGeoPoint& dribblePoint,const bool isChip,bool& canShoot,bool& needBreakThrough, bool isShootGoal){
        static double PREDICT_ENEMY_FRAME = ZSS::ZParamManager::instance()->value("ZBreak/predictEnemyFrame",1.5).toDouble();
        canShoot = false;
        std::vector<CZBreak::GeneratedPoint> test_points;
        const PlayerVisionT& me = pVision->ourPlayer(vecNumber);
        auto move_point = me.RawPos()+Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER,me.RawDir());
        std::vector<CGeoPoint> enemy_points;
        CVector me2target = target - dribblePoint;
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
            auto test_enemy = pVision->theirPlayer(i);
            if(test_enemy.Valid() /*&& (test_enemy.Pos()-dribblePoint).mod()<CHECK_OBSTCLE_DIST*/ /*&& !Utils::InTheirPenaltyArea(test_enemy.Pos(),0)*/) {
                const CGeoPoint predictEnemyPos = test_enemy.Pos() + PREDICT_ENEMY_FRAME*test_enemy.Vel()*1.0/PARAM::Vision::FRAME_RATE;
                enemy_points.push_back(predictEnemyPos);
            }
        }
        if(VERBOSE){
            for(auto test_enemy : enemy_points) GDebugEngine::Instance()->gui_debug_arc(test_enemy,RADIUS,0.0f,360.0f,COLOR_BLACK);
        }
        for(int j=MOD_NUM; j>0; j--){
            for(int i=-ANGEL_MOD[j]; i<ANGEL_MOD[j]; i++){
                CZBreak::GeneratedPoint newPos;
                auto test_point = dribblePoint+Utils::Polar2Vector(double(j*DRIBBLE_DIST/MOD_NUM), Utils::Normalize(me2target.dir() + i*PARAM::Math::PI/ANGEL_MOD[j]));
                if(!Utils::IsInField(test_point, 30*10)) test_point = Utils::MakeInField(test_point,30*10);
                if(Utils::InTheirPenaltyArea(test_point, 50*10)) test_point = Utils::MakeOutOfTheirPenaltyArea(test_point,50*10);
                if(Utils::InOurPenaltyArea(test_point, 50*10)) test_point = Utils::MakeOutOfOurPenaltyArea(test_point,50*10);
                if(needBreakThrough && test_point.x()<pVision->ball().X()) continue;
                newPos.point = test_point;
                if(isChip){
                    newPos.isChip = true;
                }
                else{
                    newPos.isChip = false;                   
                }
                if (VERBOSE) GDebugEngine::Instance()->gui_debug_x(test_point, COLOR_PURPLE);
                test_points.push_back(std::move(newPos));
            }
        }
        for(auto& test_g_point : test_points){
            const auto test_point = test_g_point.point;
            test_g_point.toTargetDist = (test_point-target).mod();
            test_g_point.canKick = true;
            test_g_point.enemyInterDist = 999999;
            auto test_seg = CGeoSegment(test_point, target);
            for(auto& test_enemy : enemy_points){
                auto projection = test_seg.projection(test_enemy);
                auto projection_dist = (projection-test_enemy).mod();
                // auto straight_dist = (test_enemy - test_point).mod();
                auto straight_dist = (me.Pos()- test_point).mod();
                test_g_point.straightDist = std::min(test_g_point.straightDist,straight_dist);
                if(test_seg.IsPointOnLineOnSegment(projection)){
                    test_g_point.enemyInterDist = std::min(test_g_point.enemyInterDist,projection_dist);
                }
                test_g_point.canKick &= checkCanKick(test_point,target,me.Dir(),test_enemy,isChip,isShootGoal);
            }
        }

        CZBreak::GeneratedPoint bestPoint;
        if(isChip){
            bestPoint.isChip = true;
        }
        else{
            bestPoint.isChip = false;                   
        }                 
        int noEnemyCnt = 0;
        for(auto& test_g_point : test_points){
            if(VERBOSE){
                if(isChip){
                    GDebugEngine::Instance()->gui_debug_msg(test_g_point.point,fmt::format("{},{:.0f}",(test_g_point.canKick?"1":"0"),test_g_point.straightDist).c_str(),10,255255,50);
                }
                else{
                    GDebugEngine::Instance()->gui_debug_msg(test_g_point.point,fmt::format("{},{:.0f}",(test_g_point.canKick?"1":"0"),test_g_point.enemyInterDist).c_str(),1,0,50);
                }
            }
            if(bestPoint < test_g_point)
                bestPoint = test_g_point;

            if(test_g_point.enemyInterDist == 999999)
                noEnemyCnt++;
        }

        if(noEnemyCnt == test_points.size()) bestPoint.point = me.Pos()+Utils::Polar2Vector(MOVE_RADIUS,me.Dir());

        canShoot = true;
        for(auto& test_enemy : enemy_points){
            canShoot &= checkCanKick(move_point,target,me.Dir(),test_enemy,isChip,isShootGoal,true);
        }
        GDebugEngine::Instance()->gui_debug_msg(move_point,canShoot?"1":"0",6);
        return bestPoint.point;

    //        if(fabs(temp_max_straight_dist-9999*10)<0.1)temp_max_straight_dist = -9999*10;
            // update
    //        if(canShoot){
    //            if(temp_canShoot){
    //                if(max_straight_dist - temp_max_straight_dist < -0.1*10){
    //                    max_straight_dist = temp_max_straight_dist;
    //                    move_point = test_point;
    //                    to_target_dist = temp_to_target_dist;
    //                }else if(fabs(max_straight_dist - temp_max_straight_dist)<0.01*10 && to_target_dist > temp_to_target_dist){
    //                    max_straight_dist = temp_max_straight_dist;
    //                    move_point = test_point;
    //                    to_target_dist = temp_to_target_dist;
    //                }
    //            }
    //        }else{
    //            if(temp_canShoot){
    //                canShoot = true;
    //                max_straight_dist = temp_max_straight_dist;
    //                move_point = test_point;
    //                to_target_dist = temp_to_target_dist;
    //            }else if(max_straight_dist - temp_max_straight_dist < -0.1*10){
    //                canShoot = false;
    //                max_straight_dist = temp_max_straight_dist;
    //                move_point = test_point;
    //                to_target_dist = temp_to_target_dist;
    //            }else if(fabs(max_straight_dist - temp_max_straight_dist)<0.01*10 && to_target_dist > temp_to_target_dist){
    //                canShoot = false;
    //                max_straight_dist = temp_max_straight_dist;
    //                move_point = test_point;
    //                to_target_dist = temp_to_target_dist;
    //            }
    //        }
    //    canShoot = true;
    //    if(canShoot){
    //        auto ball = pVision->ball();
    //        CGeoPoint test_point = ball.Valid() ? ball.RawPos() : ball.Pos();
    //        auto test_seg = CGeoSegment(test_point, target);
    //        for(auto test_enemy : enemy_points){
    //            auto projection = test_seg.projection(test_enemy);
    //            auto projection_dist = (projection-test_enemy).mod();
    //            auto to_projection_dist = (projection-move_point).mod();
    //            auto straight_dist = (test_enemy - test_point).mod();
    //            if(isChip){
    //                if((test_seg.IsPointOnLineOnSegment(projection)&&projection_dist<RADIUS)&&to_projection_dist<RADIUS){
    //                    if (VERBOSE) GDebugEngine::Instance()->gui_debug_line(dribblePoint, test_point, COLOR_CYAN);
    //                    if (VERBOSE) GDebugEngine::Instance()->gui_debug_line(test_enemy, test_point, COLOR_CYAN);
    //                    canShoot = false;
    //                    break;
    //                }
    //            }else{
    //                if((test_seg.IsPointOnLineOnSegment(projection)&&projection_dist<std::max(straight_dist*0.2,1.0*RADIUS))){
    //                    if (VERBOSE) {
    //                        GDebugEngine::Instance()->gui_debug_arc(test_enemy,20,0.0f,360.0f,COLOR_CYAN);
    //                        GDebugEngine::Instance()->gui_debug_line(projection,test_enemy,COLOR_CYAN);
    //                    }
    //                    canShoot = false;
    //                    break;
    //                }
    //            }
    //        }
    //    }

        return move_point;
    }

}

bool CZBreak::marseilleTurnCheck(const CVisionModule *pVision, int& rotate_dir, double& radius)
{
    if (task().player.kick_flag > 0) return false;
    bool frared = RobotSensor::Instance()->IsInfraredOn(task().executor);
    if (!frared) return false;
    const auto& me = pVision->ourPlayer(task().executor);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    if (Utils::InTheirPenaltyArea(me.Pos(), 1000)) return false;
    const double enemy_close_thread = 500;
//    const double enemy_infront_thread = PARAM::Math::PI/1.5;
//    const double max_radius = 300;
//    double radius_factor = max_radius/enemy_infront_thread;
    std::vector<int> enemyNumVec;

    if (WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), enemy_close_thread, enemyNumVec, 0) > 1) return false;
    else {
        int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
        const auto& enemy = pVision->theirPlayer(bestEnemyNum);
        double enemyInfront = (enemy.Pos() - me.RawPos()).theta(meDir);
//        radius = (enemy_infront_thread - fabs(enemyInfront))*radius_factor;
        rotate_dir = enemyInfront > 0 ? -1 : 1;
        CVector me2center = meDir.rotate(-rotate_dir*PARAM::Math::PI/2);
        CGeoPoint center = me.RawPos()+me2center;
        CGeoCirlce circle(center, radius);
        if (!Utils::IsCirCleInField(circle, 500)) return false;
        CGeoPoint dribblePoint = RobotSensor::Instance()->dribblePoint(task().executor);
        if (me.Pos().dist(dribblePoint) > DRIBBLE_DIST+radius) return false;
    }
    return true;
}

bool CZBreak::aroundBallTurnCheck(const CVisionModule *pVision, const CGeoPoint& passTarget)
{
    const double enemy_close_thred = 1000;
    const double enemy_pro_thred = PARAM::Vehicle::V2::PLAYER_SIZE*4;
    double angle_thred = atan2(PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER/2.0, PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER);
    bool frared = RobotSensor::Instance()->IsInfraredOn(task().executor);
    const auto& me = pVision->ourPlayer(task().executor);
    CGeoSegment meSeg(me.Pos(), me.Pos()+Utils::Polar2Vector(enemy_close_thred, me.Dir()));
    CGeoSegment meTar(me.Pos(), me.Pos() + (passTarget-me.Pos()).unit()*enemy_close_thred);
    if(Utils::InTheirPenaltyArea(me.Pos(), 1000)) return false;
    if (!frared || !aroundBallTurnMode) return false;
//    const double enemy_infront_thread = PARAM::Math::PI/1.5;
    std::vector<int> enemyNumVec;
    if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), enemy_close_thred, enemyNumVec, 0)) {
        for (auto enemyNum : enemyNumVec) {
            auto enemy = pVision->theirPlayer(enemyNum);
//            if(Utils::InTheirPenaltyArea(enemy.Pos(), 200)) continue;
            if(enemy.Pos().dist(me.Pos()) > enemy_close_thred) continue;
            CGeoPoint enemyPro = meSeg.projection(enemy.Pos());
            if(enemyPro.dist(enemy.Pos()) < PARAM::Vehicle::V2::PLAYER_SIZE*1.5 && meSeg.IsPointOnLineOnSegment(enemyPro)){
                return false;
            }
            enemyPro = meTar.projection(enemy.Pos());
            if(enemyPro.dist(enemy.Pos()) < PARAM::Vehicle::V2::PLAYER_SIZE*1.5 && meSeg.IsPointOnLineOnSegment(enemyPro)){
                return false;
            }
            CVector enemy2me = enemy.Pos() - me.Pos();
            GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(enemy_close_thred, me.Dir()+angle_thred), 2);
            GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(enemy_close_thred, me.Dir()-angle_thred), 2);

            if (fabs(enemy2me.theta(Utils::Polar2Vector(enemy_close_thred, me.Dir()))) < angle_thred){
                return false;
            }

            double enemyMeDiff = (enemy.Pos() - me.Pos()).theta(Utils::Polar2Vector(enemy_close_thred, me.Dir()));
            double enemyTargetDiff = (enemy.Pos() - me.Pos()).theta(passTarget - me.Pos());
            if(enemyTargetDiff * enemyMeDiff <= 0)
                return false;
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -2000),QString("enemyNum: %1").arg(enemyNum).toLatin1());
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -2200),QString("enemyprodist: %1").arg(meSeg.projection(enemy.Pos()).dist(me.Pos())).toLatin1());
//            if (meSeg.projection(enemy.Pos()).dist(me.Pos()) < enemy_pro_thred)
//            {
//                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -2000),QString("enemyNum: %1").arg(enemyNum).toLatin1());
//                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -2200),QString("enemyprodist: %1").arg(meSeg.projection(enemy.Pos()).dist(me.Pos())).toLatin1());
//                return false;
//            }
        }
    }
    return true;
}