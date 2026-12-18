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
#include "ChaseBall.h"
#include "ballmodel.h"
#include "parammanager.h"
#include "kickregulation.h"

#include "SkillUtils.h"


namespace  {
    const double radius = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    const double vball_thread = 50;
    const double angle_thread = 0.2;
    const bool chaseball_verbose = true;
    double CHASE_ACC = 4000;
    double CHASE_SPEED = 4000;
    double RUSH_SPEED = 1200;
    bool isSim = false;
    double FRICTION;
    double meDirRatio = 0.8;
    double kickPowerRatio = 0.5; //0.6
    double decDist = 300;
    double selfpassRelativeVel = 1000;
}

CChaseBall::CChaseBall()
{
    //initialize
    last_cycle = 0;
    _frared = false;
    startPos = endPos = CGeoPoint(9999,9999);
    _ball_vel = CVector(0,0);
    newRushStartPos = CGeoPoint(-9999,-9999);
    lastBallPos = CGeoPoint(-9999,-9999);   // fix bugs in new rush very ugly, need a more elegant way

    clearParams();
    ZSS::ZParamManager::instance()->loadParam(decDist, "GetBall/decDist", 400);
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    ZSS::ZParamManager::instance()->loadParam(CHASE_ACC,"CGotoPositionV2/MNormalAcc",4000);
    ZSS::ZParamManager::instance()->loadParam(CHASE_SPEED,"CGotoPositionV2/MNormalSpeed",4000);
    // ZSS::ZParamManager::instance()->loadParam(RUSH_SPEED, "GetBall/RushSpeed", 1200);
    ZSS::ZParamManager::instance()->loadParam(RUSH_SPEED, "CircleMotion/MaxtracklineVel", 1500);
    ZSS::ZParamManager::instance()->loadParam(selfpassRelativeVel, "GetBall/selfpassRelativeVel", 500);
    if (isSim)
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);
}

void CChaseBall::clearParams()
{
    kick_flag = 0;
    kick_cycle = 0;
    target_pos = CGeoPoint(0,0);
    if (chaseball_verbose)
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,3000),"chaseball_clear");
}

double CChaseBall::generateKickPower(const CVisionModule* pVision)
{
//    if (me.RawPos().dist(me_cutline_pro)<close_thread) kick_power = 0;
//    if (me.RawPos().dist(target_pos) < close_thread) kick_power = 0;
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(task().executor);
    double kick_power = 0;
    double need_power = 0;
    double target_dis = me.Pos().dist(target_pos);
    double ball_vel = ball.Valid()? ball.Vel().mod() : me.Vel().mod();
    if (isSim)
    {
        kick_power = me.Pos().dist(target_pos) - me.Vel().rotate(-me.Dir()).x();
        kick_power = fmin(kick_power, 4000);
        kick_power = fmax(kick_power, 2000);
        kick_power = kick_power / kickPowerRatio;
        kick_power = 3000;
    }
    else
    {
//         kick_power = ball.Valid()? me.Pos().dist(target_pos)-ball.Vel().mod() : me.Pos().dist(target_pos)-me.Vel().mod();
// //        double chaseTime = predictedTime(me, target_pos, (target_pos-me.Pos()).unit()*500);
// //        double target_ball_vel = me.Pos().dist(target_pos)/chaseTime + chaseTime*FRICTION/4;
// //        kick_power = target_ball_vel;

//         double max_power = 1800;
//         double min_power = me.RawVel().mod() > 1500 ? 600 : 800;
//         kick_power = min(kick_power, max_power);
//         kick_power = max(kick_power, min_power);
//         kick_power*=kickPowerRatio;

        need_power = std::sqrt(FRICTION * target_dis);
        double kick_W = 0.046 * (std::pow(need_power, 2) - std::pow(ball_vel, 2)) / 2 ;
        if(kick_W > 0){
            kick_power = std::sqrt(2 * kick_W / 0.046);
        }
        else{
            kick_power = 10;
        }
    }
    if (fabs(task().player.kickpower) > 1e-4) kick_power = task().player.kickpower;
    kick_power*=kickPowerRatio;
    if(!isSim)kick_power = 10;
    if (chaseball_verbose) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4500,3600), QString("chaseballPower: %1").arg(kick_power).toLatin1(),COLOR_WHITE);
    return kick_power;
}

void CChaseBall::plan(const CVisionModule* pVision)
{
    //clear
    if (pVision->getCycle()-last_cycle > 10*PARAM::Vision::FRAME_RATE * 0.1)
    {
        clearParams();
    }
    last_cycle = pVision->getCycle();

    if (target_pos.dist(task().player.pos) > radius)
    {
        clearParams();
    }
    target_pos = task().player.pos;

    TaskT myTask(task());

    myTask.player.style = 10; //default style = 10 (nextSpeed and rotVel won't change)
    const int robotNum = task().executor;
    myTask.executor = robotNum;
    myTask.player.flag = task().player.flag;
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    CVector me_dir = Utils::Polar2Vector(1, me.Dir());
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    int fraredOn = RobotSensor::Instance()->fraredOn(robotNum);

    bool chaseBallFix = false;
    if(ball.Valid() && (me.Pos().x() > PARAM::Field::PITCH_LENGTH/12.0*2.0 || me.RawVel().mod() > 3000)){ // 接近敌方禁区，确保控球稳定
        frared = fraredOn > 10 ? true : false;
    }
    static bool mild_rush = false;

    //can't see the ball
    CVector meFrontVec = Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, me.Dir());
    CGeoPoint ballPos = ball.Valid() ? ball.Pos() : me.RawPos() + meFrontVec;

    CGeoLine cutline(task().player.pos, (task().player.pos-me.RawPos()).dir()+PARAM::Math::PI/2);
    CGeoPoint me_cutline_pro = cutline.projection(me.RawPos());
    if (frared)
    {
        double kick_power = generateKickPower(pVision);
        if (canKick(pVision, target_pos, kick_power))
        {
            KickStatus::Instance()->setKick(robotNum, kick_power);
            myTask.player.style = 3; //style
            myTask.player.pos = ballPos;
            myTask.player.angle = (target_pos-me.RawPos()).dir();
            myTask.player.dribble_power = 0;
            kick_cycle = pVision->getCycle();
            locked_angle = (target_pos-me.RawPos()).dir();
            double vclose = ball.Vel().mod() > CHASE_ACC/PARAM::Vision::FRAME_RATE ? ball.Vel().mod()-CHASE_ACC/PARAM::Vision::FRAME_RATE : me.Vel().rotate(-me.Dir()).x()-CHASE_ACC/PARAM::Vision::FRAME_RATE;
            vclose = fmax(vclose, 0);
            myTask.player.vel = CVector(vclose,0).rotate(me.Dir());
            myTask.player.max_speed = 3000;
        }
        else
        {
            //turn
            double wmax = 10;
            CVector target_vec = (target_pos-me.RawPos()).unit();
            double angle_dist = target_vec.theta(me_dir);
            myTask.player.pos = ballPos;
            int rot_dir = 0;
            double rotate_radius = 100;

            CGeoPoint finalCarPos = ballPos + Utils::Polar2Vector(-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, (target_pos - ballPos).dir());
            double finalDir = (target_pos - ballPos).dir();

            CGeoPoint center;
            double radius = 0.0;
            bool ok = ZSkillUtils::instance()->solveBackCenterArcByBackwardRays(me.RawPos(), me.RawDir(), finalCarPos, finalDir, center, radius);

            bool useWeakDribbleBreak = false; // 6.14 mly, zbreak同款
            if (ok && useWeakDribbleBreak) {
                GDebugEngine::Instance()->gui_debug_msg(me.RawPos() + Utils::Polar2Vector(550, -0.7), "BackCenterRound!!!");
                myTask.player.pos = center;
                myTask.player.rotate_radius = radius;
                myTask.player.angle = (finalCarPos - center).dir();
                myTask.player.style = BackCenterRound;
                myTask.player.dribble_power = 3;
                myTask.player.max_speed = 1200;
                myTask.player.max_rot_speed = 20;
                myTask.player.rotdir = 1; // 暂定一直逆时针
            }

            else if (marseilleTurnCheck(pVision, target_pos, rot_dir, rotate_radius))
            {
                myTask.player.rotate_radius = rotate_radius;
                myTask.player.style = 0; //Xavi turn
                myTask.player.dribble_power = 3;    
                myTask.player.rotdir = rot_dir;
                myTask.player.max_rot_speed = wmax;
                if (chaseball_verbose)
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2400), "marseilleTurn!!!");
            }
            else
            {
                double aw_real, time_acc, time_dec, time_flat, time_all;
                double acc_factor = isSim ? 3.5 : 3.0;  //if not overshoot, acc_factor for sim should be 3.5
                double dot_vw = 20;
                compute_motion_1d(-angle_dist, me.RotVel(), 0, dot_vw, dot_vw, wmax, acc_factor, acc_factor, 1.0, aw_real, time_all, time_acc, time_dec, time_flat, ROTATE);
    //            double moveDist = BallModel::instance()->flatMoveDist(ball.Vel(), time_all);
    //            double rotate_radius = fmax(moveDist/2, radius);
    //            if (isSim) rotate_radius = radius;
                myTask.player.rotate_radius = 120;
                myTask.player.style = 2; //style
                myTask.player.dribble_power = isSim ? 2 : 1; //dribble_power
                double angle_dist_offset = 31.4 - fabs(angle_dist)*10;
                CVector ori_vx = (!ball.Valid() && Utils::IsInFieldV2(ball.Pos())) ? me.Vel() : ball.Vel();
                double ori_vx_offset = ori_vx.rotate(-me.Dir()).x() - CHASE_ACC/PARAM::Vision::FRAME_RATE;
                ori_vx_offset = fmax(ori_vx_offset, 300);
                double vx_offset = angle_dist_offset + ori_vx_offset;
                vx_offset = fmin(vx_offset, 1500);
                if (isSim) vx_offset /= 2;
                myTask.player.vel = CVector(vx_offset, 0).rotate(me.Dir());
                myTask.player.angle = (target_pos-me.RawPos()).dir(); //circle_out_angle
                myTask.player.max_rot_speed = wmax;
            }
            if (chaseball_verbose)
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,2800),"turning");          
        }
        mild_rush = false;
    }

    else //!frared
    {
        CVector me2ball = ballPos - me.Pos();
        double chaseAngDiff = fabs(Utils::Normalize(me2ball.dir() - me.Dir()));
        if((me.RawPos().dist(ballPos) <= PARAM::Vehicle::V2::PLAYER_SIZE + PARAM::Field::BALL_SIZE + 30)) {
            GDebugEngine::Instance()->gui_debug_line(me.RawPos(), ballPos, COLOR_ORANGE);
        }
        bool USE_CHSAE_FIX = false;
        bool USE_GETBALL_RUSH = true;
        // if((me.RawPos().dist(ballPos) <= (PARAM::Vehicle::V2::PLAYER_SIZE + PARAM::Field::BALL_SIZE)*2) && chaseAngDiff > PARAM::Vehicle::V2::DRIBBLE_ANGLE && USE_CHSAE_FIX) {
        //     // fix direction
        //     myTask.player.pos = ballPos;
        //     myTask.player.angle = ball.Vel().dir();
        //     // myTask.player.angle = me2ball.dir();
        //     myTask.player.flag = kick_flag;
        //     myTask.player.vel = ball.Vel()*0.8;
        //     chaseBallFix = true;
        //     setSubTask(PlayerRole::makeItGoto(robotNum, myTask.player.pos, myTask.player.angle, myTask.player.vel, 0, myTask.player.flag));
        //     GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,200), QString("ChaseBallFix").toLatin1(), COLOR_ORANGE);
        //     GDebugEngine::Instance()->gui_debug_line(myTask.player.pos, myTask.player.pos + myTask.player.vel, COLOR_ORANGE);
        // }
        // else 
        if(!USE_GETBALL_RUSH){
            //chaseball
            // ball almost static, added by wzf 2024.5.16
            double ballStaticVel = 20;
            if(ball.Vel().mod() < ballStaticVel && pVision->getCycle() - last_cycle < 10 && ball.Pos().dist(lastBallPos) < 6) {
                if(newRushStartPos == CGeoPoint(-9999,-9999) && Utils::IsInField(me.RawPos()))
                    newRushStartPos = me.RawPos();
            }
            else newRushStartPos = CGeoPoint(-9999,-9999);
            lastBallPos = ball.Pos();

            // CVector ballVel = ball.Vel().mod() > 10 && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ball.Vel() : ballPos-me.RawPos();
            CVector ballVel;
            if(newRushStartPos == CGeoPoint(-9999,-9999))
                ballVel = ball.Vel().mod() > ballStaticVel && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ball.Vel() : ballPos-me.RawPos();
            else ballVel = ball.Vel().mod() > ballStaticVel && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ball.Vel() : ballPos-newRushStartPos;

            if(chaseball_verbose && !(newRushStartPos == CGeoPoint(-9999,-9999))) {
                GDebugEngine::Instance()->gui_debug_x(newRushStartPos, COLOR_YELLOW);
                GDebugEngine::Instance()->gui_debug_line(newRushStartPos, ball.Pos(), COLOR_YELLOW);
            }

            CVector me2ball_vel = (ballPos-me.RawPos()).unit();
            // double meDirRatio = fmin(500, me2ball_vel.mod())/500;
            double meDirRatio = 0.5;
            double target_angle = (meDirRatio*me2ball_vel + (1-meDirRatio)*ballVel.unit()).dir();
    //        target_angle = (pVision->getCycle() - kick_cycle < 5) ? locked_angle : target_angle;
            CGeoLine target_line(ballPos, target_angle);
            CGeoPoint meProPoint = target_line.projection(me.Pos());
            double relative_vel0 = ball.Vel().mod() > 10 && ball.Vel().mod() < 7000 ? (me.Vel()-ball.Vel())*Utils::Polar2Vector(1, target_angle) : me.Vel()*Utils::Polar2Vector(1, target_angle);

            double traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat;
                        traj_time = 0;
            traj_time_acc = 0;
            traj_time_dec = 0;
            traj_time_flat = 0;
            compute_motion_1d(-meProPoint.dist(ballPos), relative_vel0, 0,
                            CHASE_ACC+FRICTION/2.0, CHASE_ACC-FRICTION/2.0, CHASE_SPEED, 1.0, 1.0, 1.0,
                            traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat,
                            MOVE_X, ACCURATE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2500),QString("traj_time_acc: %1 dec: %2 flat: %3 traj_time: %4").arg(traj_time_acc).arg(traj_time_dec).arg(traj_time_flat).arg(traj_time).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2700),QString("dist: %1 v0: %2 v1: %3").arg(-meProPoint.dist(ballPos)).arg(relative_vel0).arg(0).toLatin1());
            double run_dist = fmin(BallModel::instance()->flatMoveDist(ball.Vel(), traj_time), PARAM::Field::PENALTY_AREA_DEPTH) ;
            run_dist = fmax(0, run_dist);
            double vclose = fmin(ball.Vel().mod()+1000, 2*RUSH_SPEED);
            myTask.player.pos = ballPos + Utils::Polar2Vector(run_dist, target_angle);
            // myTask.player.pos = ZSkillUtils::instance()->getOurChasePoint(robotNum);
            myTask.player.angle = target_angle;
            myTask.player.style = 3; //onlytrackline
            myTask.player.vel = CVector(vclose, 0).rotate(me.Dir());
            myTask.player.max_speed = CHASE_SPEED;
            myTask.player.dribble_power = isSim ? 2 : 3;    // 3 before japan

            GDebugEngine::Instance()->gui_debug_msg(myTask.player.pos,"rush_pos",COLOR_GREEN);
            if (chaseball_verbose)
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,2800),"chaseball");
        }
        else{
            static int kickCycle = 0;
            if(RobotSensor::Instance()->IsKickerOn(robotNum)) kickCycle = pVision->getCycle();
            bool justKick = (pVision->getCycle() - kickCycle < 5) ? true : false;
            const CVector me2Ball = ball.RawPos() - me.RawPos();
            const CVector ball2Me = me.RawPos() - ball.RawPos();
            bool IF_DEBUG = true;
            // double meDirRatio = fmin(500, me2Ball.mod())/500;
            // double meDirRatio = 0.5;
            double meBallDist = me.Pos().dist(ball.Pos());
            // if(ballVel.mod()<1000)meDirRatio = std::fmin(std::fmax((-0.5/1000.0*(meBallDist-1000) + 1.0),0.5),1.0);   //越靠近越大
            double meDirRatio = (me.Pos().dist(ball.Pos()) < 150 )? (((ballPos-me.RawPos()).theta(Utils::Polar2Vector(1, me.RawDir())) < PARAM::Math::PI/180.0*20) ? 0.2 : 0.8) : 0; // 0.2
            // meDirRatio = 0;
            // double meDirRatio = 0;
            // double meDirRatio =  (fabs((ball.Pos()-me.Pos()).theta(Utils::Polar2Vector(1,me.Dir())) )> (45.0/180.0*PARAM::Math::PI)) ? 1.0 : 0.0;

            // ball almost static, added by wzf 2024.5.16
            double ballStaticVel = 20;
            if(ball.Vel().mod() < ballStaticVel && pVision->getCycle() - last_cycle < 10 && ball.Pos().dist(lastBallPos) < 6) {
                double rushAng = fabs(Utils::Normalize((newRushStartPos - ball.RawPos()).dir() - ball2Me.dir()));   // rush over the ball, reset the start pos
                if((newRushStartPos == CGeoPoint(-9999,-9999) || (!(newRushStartPos == CGeoPoint(-9999,-9999)) && rushAng > PARAM::Math::PI / 4.0)) && Utils::IsInField(me.RawPos()))
                    newRushStartPos = me.RawPos();
            }
            else newRushStartPos = CGeoPoint(-9999,-9999);

            CVector meFrontVec = Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, me.Dir());
            CGeoPoint ballPos = ball.Valid() ? ball.Pos() : me.RawPos() + meFrontVec;
            CVector ballVel;
            static CVector ballFiltered = ball.Vel();
            double newRatio = 0.2;
            double newDirRatio = 0.2;
            ballFiltered = (1-newRatio)*ballFiltered + newRatio*ball.Vel();
            if(justKick) {
                ballFiltered = ball.Vel();
            }
            if(newRushStartPos == CGeoPoint(-9999,-9999))
                ballVel = ball.Vel().mod() > ballStaticVel && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ballFiltered : ballPos-me.RawPos();
            else ballVel = ball.Vel().mod() > ballStaticVel && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ballFiltered : ballPos-newRushStartPos;
            if(IF_DEBUG && !(newRushStartPos == CGeoPoint(-9999,-9999))) {
                GDebugEngine::Instance()->gui_debug_x(newRushStartPos, COLOR_YELLOW);
                GDebugEngine::Instance()->gui_debug_line(newRushStartPos, ball.Pos(), COLOR_YELLOW);
            }
            static CVector me2ball_vel = (ballPos-me.RawPos());
            me2ball_vel = me2ball_vel*(1-newDirRatio) + (ballPos-me.RawPos())*newDirRatio;
            if(justKick) {
                me2ball_vel = ballVel;
            }
            // if((ballPos-me.RawPos()).theta(Utils::Polar2Vector(1, me.Dir())) < PARAM::Math::PI/180.0*10){
            //     me2ball_vel = (ballPos-me.RawPos()).unit();
            // }
            // static double last_target_angle, ballangle;
            // bool use_last_angle = false;
            // CGeoLine last_target_line(ballPos, last_target_angle);
            // CGeoPoint melastProPoint = last_target_line.projection(me.Pos());
            // double lla = last_target_angle;
            // double theta = std::atan(melastProPoint.dist(me.Pos()) / melastProPoint.dist(ballPos));
            // if(!ball.Valid())use_last_angle = true;
            // else if(fabs(Utils::Normalize((meDirRatio*(ballPos-me.RawPos()).unit() + (1-meDirRatio)*ballVel.unit()).dir() - last_target_angle))>PARAM::Math::PI/2.0){    //不合理
            //     use_last_angle = false;
            // }
            // else if(melastProPoint.dist(ballPos) < 250 && melastProPoint.dist(me.Pos())< 50){   //非常近
            //     use_last_angle = true;
            //     if(ball.Vel().mod()>300)last_target_angle = ballVel.dir();
            // }
            // else if(ball.Vel().mod()>300){
            //     use_last_angle = false;
            // }
            // else if(theta > (20.0/180.0*PARAM::Math::PI)) {
            //     use_last_angle = false;
            // }
            // else if(theta > (10.0/180.0*PARAM::Math::PI)){
            //     use_last_angle = true;
            //     if((meDirRatio*(ballPos-me.RawPos()).unit() + (1-meDirRatio)*ballVel.unit()).dir() > last_target_angle)last_target_angle = last_target_angle + 10.0/180.0*PARAM::Math::PI;
            //     else last_target_angle = last_target_angle - 10.0/180.0*PARAM::Math::PI;
            // }
            // else {
            //     use_last_angle = true;
            // }
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2500),QString("uselastangle: %1 tar:%2 initL:%3 lastAng:%4 ").arg(use_last_angle).arg((meDirRatio*(ballPos-me.RawPos()).unit() + (1-meDirRatio)*ballVel.unit()).dir()).arg(lla).arg(last_target_angle).toLatin1());


            double target_angle = (meDirRatio*me2ball_vel.unit() + (1-meDirRatio)*ballVel.unit()).dir();
            
            GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(1000, target_angle), COLOR_RED);
            GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(1000*meDirRatio, me2ball_vel.dir()), COLOR_RED);
            GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(1000*(1-meDirRatio), ballVel.dir()), COLOR_ORANGE);
            GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(2000, ball.Vel().dir()), COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_line(me.RawPos()+CVector(1000,-1000), me.RawPos()+CVector(1000,-1000) + Utils::Polar2Vector(2000, ballFiltered.dir()), COLOR_BLUE);
            
            // if(use_last_angle && ballPos.dist(me.RawPos()) < 200){//PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER){
            //     target_angle = last_target_angle;
            // }

            
            // if (needforcekick && me.RawPos().dist(ball.RawPos()) < 500) {           //penalty有bug！！！
            //     target_angle = Utils::Normalize((task().player.pos - ball.RawPos()).dir());
            // }
            CGeoLine target_line(ballPos, target_angle);
            CGeoPoint meProPoint = target_line.projection(me.Pos());
            double relative_vel0 = ball.Vel().mod() > 180 && ball.Vel().mod() < 7000 ? (me.RawVel()-ball.Vel())*Utils::Polar2Vector(1, target_angle) : me.RawVel()*Utils::Polar2Vector(1, target_angle);

            double traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat;
            traj_time = 0;
            traj_time_acc = 0;
            traj_time_dec = 0;
            traj_time_flat = 0;
            double final_relative_vel = selfpassRelativeVel;
            // if(me.Pos().dist(ball.Pos())>500) mild_rush = true;
            if(mild_rush){
                compute_motion_1d(-meProPoint.dist(ballPos), relative_vel0, 0,
                            4000+FRICTION/2.0, 4000-FRICTION/2.0, CHASE_SPEED, 1.0, 1.0, 1.0,
                            traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat,
                            MOVE_X, ACCURATE);                
            }
            else
                compute_motion_1d(-meProPoint.dist(ballPos), relative_vel0, final_relative_vel,
                            4000+FRICTION/2.0, 4000-FRICTION/2.0, CHASE_SPEED, 1.0, 1.0, 1.0,
                            traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat,
                            MOVE_X, ACCURATE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2500),QString("traj_time_acc: %1 dec: %2 flat: %3 traj_time: %4").arg(traj_time_acc).arg(traj_time_dec).arg(traj_time_flat).arg(traj_time).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2700),QString("dist: %1 v0: %2 v1: %3 mild_rush: %4").arg(-meProPoint.dist(ballPos)).arg(relative_vel0).arg(final_relative_vel).arg(mild_rush).toLatin1());
            // myTask.player.FORCE_ACC = true;
            // myTask.player.force_acc = traj_accel>0 ? 4000 : -4000; // 4000 for acc, -4000 for dec


            // double run_dist = fmin(BallModel::instance()->flatMoveDist(ball.Vel(), traj_time*0.8), PARAM::Field::PENALTY_AREA_DEPTH / 2.0)*0.9;
        //     run_dist = fmax(20, run_dist);
        //    if(me.Pos().dist(ball.Pos()) < 100){
        //        run_dist = 10.0;
        //    }

            double run_dist = fmin(BallModel::instance()->flatMoveDist(ball.Vel(), traj_time*0.8), 1360)*0.9;    //确保匀速跟球的速度在3500左右
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1000),QString("run_dist: %1").arg(run_dist).toLatin1());
            if (ball.Vel().mod()>2000 && me.Pos().dist(ball.Pos()) > decDist)run_dist = 1360*0.9;
            CGeoSegment runSeg(ballPos, ballPos + Utils::Polar2Vector(run_dist, target_angle));
            CGeoPoint theirProj = runSeg.projection(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos());
            bool onSeg = runSeg.IsPointOnLineOnSegment(theirProj);
            if (onSeg && theirProj.dist(pVision->theirPlayer(ZSkillUtils::instance()->getTheirBestPlayer()).Pos()) < 300) {    //防止目标点上存在障碍，导致不必要的避障
                run_dist = fmax(theirProj.dist(ballPos) - 200,20);
            }
            run_dist = fmax(20, run_dist);
            if(me.Pos().dist(ball.Pos()) < 200){
                run_dist = 10.0;
            }
            if(fraredOn>5)run_dist = 0;

            run_dist = fmin(BallModel::instance()->flatMoveDist(ball.Vel(), traj_time), PARAM::Field::PENALTY_AREA_DEPTH) ;
            run_dist = fmax(0, run_dist);

            if(!mild_rush){
                double acc_dist, flat_dist, dec_dist;
                if(relative_vel0>0){
                    acc_dist = me.RawVel().mod() * traj_time_acc + 0.5 * 4000 * std::pow(traj_time_acc, 2);
                    flat_dist = traj_time_flat * (me.RawVel().mod() + 4000 * traj_time_acc);
                    dec_dist = (me.RawVel().mod() + 4000 * traj_time_acc) * traj_time_dec - 0.5 * (4000) * std::pow(traj_time_dec, 2);
                }
                else{
                    double dec0 = fabs(relative_vel0)/(4000-FRICTION/2.0);
                    double dec1 = traj_time_dec - dec0;
                    double acc = dec0 + traj_time_acc;
                    acc_dist = me.RawVel().mod() * acc + 0.5 * 4000 * std::pow(acc, 2);
                    flat_dist = traj_time_flat * (me.RawVel().mod() + 4000 * acc);
                    dec_dist = (me.RawVel().mod() + 4000 * acc) * dec1 - 0.5 * (4000) * std::pow(dec1, 2);
                }
                run_dist = acc_dist + flat_dist + dec_dist;
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2900),QString("origin_dist: %1 acc:%2 flat:%3 dec:%4").arg(run_dist).arg(acc_dist).arg(flat_dist).arg(dec_dist).toLatin1());
                run_dist = run_dist - meProPoint.dist(ballPos);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-3100),QString("run_dist: %1").arg(run_dist).toLatin1());
            }
            // if(me.Pos().dist(ball.Pos()) < 150){
            //     run_dist = 10.0;
            // }
                    //   double vclose = fmin(fmax(ball.Vel().mod()+400, RUSH_SPEED), 4000);

            // do not avoid their vehicle when close to ball
            std::vector<int> enemiesAroundBall;
            bool enemyBlockBall = false;
            if(WorldModel::Instance()->getEnemyAmountInArea(ball.Pos(), 1000, enemiesAroundBall, 0)) {
                for(auto enemyNum : enemiesAroundBall) {
                    auto enemy = pVision->theirPlayer(enemyNum);
                    CVector ball2enemy = enemy.Pos() - ball.Pos();
                    CVector ball2Me = me.Pos() - ball.Pos();
                    double enemyBlockAngle = fabs(Utils::Normalize(ball2enemy.dir() - ball2Me.dir()));
                    if(enemyBlockAngle < PARAM::Math::PI/3.0) {
                        enemyBlockBall = true;
                        break;
                    }
                }
            }
            if(!enemyBlockBall && me2Ball.mod() < 1000 && me.RawVel().mod() < 1100) {
                myTask.player.flag |= PlayerStatus::NOT_AVOID_THEIR_VEHICLE;
                // GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 100), "NOT_AVOID_THEIR_VEHICLE", COLOR_YELLOW);
            }
            // last_target_angle = target_angle;

            double errorAngle = std::atan2(meProPoint.dist(me.Pos()) , meProPoint.dist(ball.Pos()));
            // double vclose = fmin(ball.Vel().mod()+me.Pos().dist(ball.Pos())*2.0, ((fraredOn>5) || (me.Pos().dist(ball.Pos()) < 300 && fabs(errorAngle) > (20.0/180.0*PARAM::Math::PI))) ? 1000 : fmin(ball.Vel().mod(), 3000));
            double vclose = fmin(ball.Vel().mod(), RUSH_SPEED);
            if (fabs(errorAngle)<10.0/180.0*PARAM::Math::PI && (fabs(Utils::Normalize(me.Dir() - target_angle)) < 10.0/180.0*PARAM::Math::PI)  ){
                vclose = fmin(ball.Vel().mod()+selfpassRelativeVel, RUSH_SPEED);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-3100),QString("high vclose!!").toLatin1(),COLOR_GREEN);
            }
            // else {
            //     vclose = ball.Vel().mod();
            //     if(me.RawVel().mod() > 2500 || me.Pos().dist(ball.Pos()) < 120)vclose = fmin(fmin(vclose-1000,0), 1000);
            //     run_dist = fmax(run_dist, 50.0);
            //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-3100),QString("low vclose...").toLatin1(),COLOR_GREEN);
            // }
            // if(fraredOn>1) {
            //     vclose = fmin(vclose, 1000);
            //     run_dist = fmax(run_dist, 50.0);
            //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2900),QString("slow down").toLatin1(),COLOR_GREEN);
            // }
            if(justKick) {
                vclose = fmin(vclose, 100);
                run_dist = fmax(run_dist, 50.0);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-2700),QString("JUST KICKED!!!").toLatin1(),COLOR_GREEN);
            }
            // vclose = fmin(ball.Vel().mod()+selfpassRelativeVel, RUSH_SPEED);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-3300),QString("vclose: %1").arg(vclose).toLatin1(),COLOR_GREEN);
            myTask.player.pos = ballPos + Utils::Polar2Vector(run_dist, target_angle);
            myTask.player.angle = target_angle;
            myTask.player.style = OnlyTrackLine;
            myTask.player.vel = CVector(vclose, 0).rotate(me.Dir());
            myTask.player.max_speed = CHASE_SPEED;
            myTask.player.dribble_power = 3;
            if(justKick) {
                myTask.player.dribble_power = 0;
            }
            myTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
//                    myTask.player.motion_mode = PlayerStatus::MotionMode::DEFAULT;
            if(!Utils::IsInField(myTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)){
                Utils::MakeInField(myTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE);
                myTask.player.vel = CVector(0,0);
            }
            // if(Utils::InOurPenaltyArea(myTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)  ) {
            //     Utils::MakeOutOfOurPenaltyArea(myTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE);
            // }
            // if ( Utils::InTheirPenaltyArea(myTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)) {
            //     Utils::MakeOutOfTheirPenaltyArea(myTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE);
            // }
            if(ball.Valid() && !Utils::IsInFieldV2(ball.Pos(),PARAM::Vehicle::V2::PLAYER_SIZE)){
                myTask.player.vel = CVector(0,0);
            }
            // if (!ballplacement && Utils::InTheirPenaltyArea(myTask.player.pos,AVOID_PENALTY)){
            //     myTask.player.pos = Utils::MakeOutOfTheirPenaltyArea(myTask.player.pos,AVOID_PENALTY);
            //     myTask.player.vel = CVector(0,0);
            // }
            // if (!ballplacement && robotNum != goalieNumber && Utils::InOurPenaltyArea(myTask.player.pos,PARAM::Vehicle::V2::PLAYER_SIZE)){
            //     myTask.player.pos = Utils::MakeOutOfOurPenaltyArea(ball.Pos(),PARAM::Vehicle::V2::PLAYER_SIZE);
            //     myTask.player.vel = CVector(0,0);
            // }
        
        }
    }

    if (kick_cycle+15 > pVision->getCycle()) kick_flag = 1;
    else kick_flag = 0;
    //judge dribble
    // if (kick_flag) myTask.player.dribble_power = 0;

    //debug
    if (chaseball_verbose)
    {
        GDebugEngine::Instance()->gui_debug_x(task().player.pos, 2);
        CGeoPoint target_plot_next(task().player.pos.x()+300*cos(task().player.angle), task().player.pos.y()+300*sin(task().player.angle));
        GDebugEngine::Instance()->gui_debug_line(task().player.pos, target_plot_next, 2);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-1400),QString("Chaseball_target(%1,%2)").arg(task().player.pos.x()).arg(task().player.pos.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-1600),QString("totarget_dist: %1").arg(me.RawPos().dist(task().player.pos)).toLatin1());
    }
    if(!chaseBallFix) {
        myTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(myTask));
    }
    last_cycle = pVision->getCycle();
    CStatedTask::plan(pVision);
}

CPlayerCommand* CChaseBall::execute(const CVisionModule *pVision){
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}

bool CChaseBall::marseilleTurnCheck(const CVisionModule *pVision, const CGeoPoint nextPos, int& rot_dir, double& radius)
{
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    const double enemy_close_thread = 500;
    const double enemy_infront_thread = PARAM::Math::PI/1.5;
    const double max_radius = 300;
    double radius_factor = max_radius/enemy_infront_thread;
    int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
    const auto& enemy = pVision->theirPlayer(bestEnemyNum);

    if (!enemy.Valid() || enemy.Pos().dist(me.RawPos()) > enemy_close_thread) return false;
    else
    {
        double enemyNext = (enemy.Pos() - me.RawPos()).theta(nextPos - me.RawPos());
        double enemyInfront = (enemy.Pos() - me.RawPos()).theta(meDir);

        if (chaseball_verbose)
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2600), QString("bestEnemyNum:%1").arg(bestEnemyNum).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2800), QString("enemyDist:%1").arg(enemy.Pos().dist(me.RawPos())).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-3000), QString("enemyInfront:%1").arg(enemyInfront).toLatin1());
        }

        if (fabs(enemyInfront) > enemy_infront_thread) return false;
        else
        {
//            radius = (fabs(enemyInfront))*radius_factor;
//            radius = fmax(radius, 50);
            rot_dir = enemyInfront > 0 ? -1 : 1;
            return true;
        }
    }
}

bool CChaseBall::canKick(const CVisionModule* pVision, const CGeoPoint targetPos, const double kickpower)
{
    if (kickpower < 1) return false;
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    CVector ball_predicted_vel = KickRegulation::instance()->predictWithKickPower(robotNum, kickpower);
    CVector composeVec = meDir.unit()*meDirRatio + ball_predicted_vel.unit()*(1-meDirRatio);
    CVector targetVec = targetPos-me.RawPos();
    if (fabs(composeVec.theta(targetVec)) > angle_thread) return false;

    // 增加一个逻辑判断：如果球踢出后，无法在球出界前拿到球，则返回false


    std::vector<int> enemyNumVec;
    if (fabs(me.RotVel()) > 1 && WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), 2000, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
            auto& enemy = pVision->theirPlayer(enemyNum);
            double enemyTheta = (enemy.RawPos() - me.RawPos()).theta(Utils::Polar2Vector(1,me.Dir()));
            if (fabs(enemyTheta)<3*PARAM::Math::PI/5) return false;
        }
    }
    if (me.Vel().rotate(-me.Dir()).x() < 0 || fabs(me.Vel().rotate(-me.Dir()).y()) > 1000) return false;
    return true;
}
