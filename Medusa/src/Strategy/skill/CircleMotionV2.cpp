#include "CircleMotionV2.h"
#include "CommandFactory.h"
#include "VisionModule.h"
#include "WorldDefine.h"
#include "Factory.h"
#include "utils.h"
#include "GDebugEngine.h"
#include <math.h>
#include "Global.h"
#include <ControlModel.h>
#include "staticparams.h"
#include "CMmotion.h"
#include "RobotSensor.h"
#include "parammanager.h"
#include "DynamicsSafetySearch.h"
#include <iostream>
#include <fstream>
#include <string>
#include <QDateTime>

namespace  {
    double MAX_ACC = 4000;
    const double delt = 1/PARAM::Vision::FRAME_RATE;
    const double I_car = 700169*1e-3; //kg*mm^2
    const double m_car = 3.6;
    const double ffmax = 15*1000; //kg*mm/s^2  real = 10000
    double vnmax = 1500;

    // trackline
    double Kp_angle_l_sim = 5;
    double Ki_angle_l_sim = 0;
    double Kd_angle_l_sim = 30;

    double Kp_angle_l_real = 10;
    double Ki_angle_l_real = 0;
    double Kd_angle_l_real = 10;

    double Kp_dist_l_sim = 2;
    double Ki_dist_l_sim = 0;
    double Kd_dist_l_sim = 0;

    double Kp_dist_l_real = 5;
    double Ki_dist_l_real = 0;
    double Kd_dist_l_real = 5;

    double TRACKLINE_ACC = 4000;
    double tracklineDec = 4000;
    bool velDebug = true;

    double nearline_dirdiff_vnmax = 100;
    double nearline_vnmax = 50;
    double nearline_dist_vnmax = 200;
    double nearline_largedirdiff_vnmax = 500;
    double farline_vnmax = 1500;
    // double nearpos_vnmax = 100;

    double Kp_largedirdiff = 6;
    double Kd_largedirdiff = 0.5;
    double Kp_farline = 2;
    double Kd_farline = 5;
    double Kp_nearline = 1;
    double Kd_nearline = 5;
    bool use_expert_pid = false;
    

    // trackcircle
    double Kp_angle_c_sim = 2;
    double ki_angle_c_sim = 0.3;
    double kd_angle_c_sim = 1.0;
    
    double Kp_angle_c_real = 3;
    double ki_angle_c_real = 0.001;
    double kd_angle_c_real = 0.5;

    double Kp_dist_c_sim = 5;
    double ki_dist_c_sim = 0.35;
    double kd_dist_c_sim = 1.0;

    double Kp_dist_c_real = 8;
    double ki_dist_c_real = 0.01;
    double kd_dist_c_real = 0.5;
    
    double a_factor = 1.0;

    const double dist_thread_small = 80;
    bool show_CircleMotionV2_state = false;
    bool show_CircleMotionV2_msg = false;
    bool show_CircleMotionV2_plot = false;
    bool new_debug = false;
    bool isSim = false;
    bool globalImu = false;
    bool use_imu[PARAM::Field::MAX_PLAYER];
    bool show_circlemode_debug = true;
    bool show_imu_debug = true;
    // bool useDSS = false;

    double rawRotVelRatio;
    double rotateMaxAcc;
    bool forceIMU=false;
    double selfpassRelativeVel = 1000;

    const double halfsqrt2 = sqrt(2)/2;
    bool AkiyamaDebug;  // 你知道的太多了
    const int PENALTY_X = -PARAM::Field::PITCH_LENGTH / 2 + PARAM::Field::PENALTY_AREA_DEPTH;
    const int PENALTY_Y = PARAM::Field::PENALTY_AREA_WIDTH / 2;
}
bool isCloseSide(CGeoPoint pos);

CCircleMotionV2::CCircleMotionV2()
{
    clearParam();
    lastcycle = 0;
    nextSpeed = CVector(0,0);
    rotVel = 0;

    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    ZSS::ZParamManager::instance()->loadParam(MAX_ACC, "CircleMotion/ACC", 3000);
    ZSS::ZParamManager::instance()->loadParam(TRACKLINE_ACC, "CGotoPositionV2/MNormalAcc", 4000);
    ZSS::ZParamManager::instance()->loadParam(tracklineDec, "CircleMotion/tracklineDec", 4000);
    ZSS::ZParamManager::instance()->loadParam(show_CircleMotionV2_msg, "CircleMotion/DebugMsg", false);
    ZSS::ZParamManager::instance()->loadParam(show_CircleMotionV2_state, "CircleMotion/DebugState", false);
    ZSS::ZParamManager::instance()->loadParam(show_CircleMotionV2_plot, "CircleMotion/DebugPlot", false);
    ZSS::ZParamManager::instance()->loadParam(new_debug, "CircleMotion/Debug", false);
    ZSS::ZParamManager::instance()->loadParam(AkiyamaDebug, "CircleMotion/DebugBackShift", true);
    // ZSS::ZParamManager::instance()->loadParam(useDSS, "CircleMotion/useDSS", false);
    ZSS::ZParamManager::instance()->loadParam(rawRotVelRatio, "CircleMotion/rawRotVelRatio", 0.7);
    ZSS::ZParamManager::instance()->loadParam(vmax, "CircleMotion/MaxtracklineVel", 0.7);

    ZSS::ZParamManager::instance()->loadParam(Kp_dist_l_sim, "CircleMotion/Kp_d_l_sim", 2);
    ZSS::ZParamManager::instance()->loadParam(Ki_dist_l_sim, "CircleMotion/Ki_d_l_sim", 0);
    ZSS::ZParamManager::instance()->loadParam(Kd_dist_l_sim, "CircleMotion/Kd_d_l_sim", 0);

    ZSS::ZParamManager::instance()->loadParam(Kp_dist_l_real, "CircleMotion/Kp_d_l_real", 5);
    ZSS::ZParamManager::instance()->loadParam(Ki_dist_l_real, "CircleMotion/Ki_d_l_real", 0);
    ZSS::ZParamManager::instance()->loadParam(Kd_dist_l_real, "CircleMotion/Kd_d_l_real", 5);

    ZSS::ZParamManager::instance()->loadParam(Kp_angle_l_sim, "CircleMotion/Kp_a_l_sim", 5);
    ZSS::ZParamManager::instance()->loadParam(Ki_angle_l_sim, "CircleMotion/Ki_a_l_sim", 0);
    ZSS::ZParamManager::instance()->loadParam(Kd_angle_l_sim, "CircleMotion/Kd_a_l_sim", 30);

    ZSS::ZParamManager::instance()->loadParam(Kp_angle_l_real, "CircleMotion/Kp_a_l_real", 10);
    ZSS::ZParamManager::instance()->loadParam(Ki_angle_l_real, "CircleMotion/Ki_a_l_real", 0);
    ZSS::ZParamManager::instance()->loadParam(Kd_angle_l_real, "CircleMotion/Kd_a_l_real", 10);

    
    ZSS::ZParamManager::instance()->loadParam(Kp_angle_c_sim, "CircleMotion/Kp_a_c_sim", 2);
    ZSS::ZParamManager::instance()->loadParam(ki_angle_c_sim, "CircleMotion/Ki_a_c_sim", 0);
    ZSS::ZParamManager::instance()->loadParam(kd_angle_c_sim, "CircleMotion/Kd_a_c_sim", 0);

    ZSS::ZParamManager::instance()->loadParam(Kp_dist_c_sim, "CircleMotion/Kp_d_c_sim", 5);
    ZSS::ZParamManager::instance()->loadParam(ki_dist_c_sim, "CircleMotion/Ki_d_c_sim", 0);
    ZSS::ZParamManager::instance()->loadParam(kd_dist_c_sim, "CircleMotion/Kd_d_c_sim", 0);

    ZSS::ZParamManager::instance()->loadParam(Kp_dist_c_real, "CircleMotion/Kp_d_c_real", 8);
    ZSS::ZParamManager::instance()->loadParam(ki_dist_c_real, "CircleMotion/Ki_d_c_real", 0);
    ZSS::ZParamManager::instance()->loadParam(kd_dist_c_real, "CircleMotion/Kd_d_c_real", 0);

    ZSS::ZParamManager::instance()->loadParam(Kp_angle_c_real, "CircleMotion/Kp_a_c_real", 3);
    ZSS::ZParamManager::instance()->loadParam(ki_angle_c_real, "CircleMotion/Ki_a_c_real", 0);
    ZSS::ZParamManager::instance()->loadParam(kd_angle_c_real, "CircleMotion/Kd_a_c_real", 0);

    ZSS::ZParamManager::instance()->loadParam(nearline_dirdiff_vnmax, "CircleMotion/nearline_dirdiff_vnmax", 100);
    ZSS::ZParamManager::instance()->loadParam(nearline_vnmax, "CircleMotion/nearline_vnmax", 50);
    ZSS::ZParamManager::instance()->loadParam(nearline_largedirdiff_vnmax, "CircleMotion/nearline_largedirdiff_vnmax", 500);
    ZSS::ZParamManager::instance()->loadParam(nearline_dist_vnmax, "CircleMotion/nearline_dist_vnmax", 200);
    ZSS::ZParamManager::instance()->loadParam(farline_vnmax, "CircleMotion/farline_vnmax", 1500);
    ZSS::ZParamManager::instance()->loadParam(Kp_largedirdiff, "CircleMotion/Kp_largedirdiff", 6);
    ZSS::ZParamManager::instance()->loadParam(Kd_largedirdiff, "CircleMotion/Kd_largedirdiff", 0.5);
    ZSS::ZParamManager::instance()->loadParam(Kp_farline, "CircleMotion/Kp_farline", 2);
    ZSS::ZParamManager::instance()->loadParam(Kd_farline, "CircleMotion/Kd_farline", 5);
    ZSS::ZParamManager::instance()->loadParam(Kp_nearline, "CircleMotion/Kp_nearline", 1);
    ZSS::ZParamManager::instance()->loadParam(Kd_nearline, "CircleMotion/Kd_nearline", 5);
    ZSS::ZParamManager::instance()->loadParam(use_expert_pid, "CircleMotion/use_expert_pid", false);
    // if(isSim)use_expert_pid = false;
    ZSS::ZParamManager::instance()->loadParam(show_imu_debug, "CircleMotion/ShowIMUDebug", false);
    ZSS::ZParamManager::instance()->loadParam(globalImu, "IMU/useIMU", false);
    ZSS::ZParamManager::instance()->loadParam(a_factor, "CircleMotion/trackline_a_factor", 1.0);
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        ZSS::ZParamManager::instance()->loadParam(use_imu[i], QString("IMU/use_imu%1").arg(i), false);
    }
    if(use_imu[task().executor]!=true)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,400+task().executor*100),QString("ID:%1 IMU flag is 0!!!!!!!!!!!!!!!!!!!!").arg(task().executor).toLatin1(),COLOR_GREEN);

    imu_flag = false;

    ZSS::ZParamManager::instance()->loadParam(rotateMaxAcc,"GetBall/RotateMaxAcc",20);
    ZSS::ZParamManager::instance()->loadParam(selfpassRelativeVel, "GetBall/selfpassRelativeVel", 500);
    if(isSim)selfpassRelativeVel = 0;

    // pid controller init
    if(isSim) {
        trackCircle_AngController.set_param(Kp_angle_c_sim, ki_angle_c_sim, kd_angle_c_sim, -wmax, wmax);
        trackCircle_DistController.set_param(Kp_dist_c_sim, ki_dist_c_sim, kd_dist_c_sim, -vnmax, vnmax);

        trackLine_AngController.set_param(Kp_angle_l_sim, Ki_angle_l_sim, Kd_angle_l_sim, -wmax, wmax);
        trackLine_DistController.set_param(Kp_dist_l_sim, Ki_dist_l_sim, Kd_dist_l_sim, -vnmax, vnmax);
    } else {
        trackCircle_AngController.set_param(Kp_angle_c_real, ki_angle_c_real, kd_angle_c_real, -wmax, wmax);
        trackCircle_DistController.set_param(Kp_dist_c_real, ki_dist_c_real, kd_dist_c_real, -vnmax, vnmax);

        trackLine_AngController.set_param(Kp_angle_l_real, Ki_angle_l_real, Kd_angle_l_real, -wmax, wmax);
        trackLine_DistController.set_param(Kp_dist_l_real, Ki_dist_l_real, Kd_dist_l_real, -vnmax, vnmax);
    }

    // trackCircle_AngController.enable_file_output(true, "trackCircleAng.txt");
    // trackCircle_DistController.enable_file_output(true, "trackCircleDist.txt");
    // trackLine_AngController.enable_file_output(true, "trackLineAng.txt");
    // trackLine_DistController.enable_file_output(true, "trackLineDist.txt");
}

void CCircleMotionV2::clearParam()
{
    state_c2l_s1 = 0;
    state_c2l_s2 = 0;
    state_c2c = 0;
    state_l2c = 0;
    radius_fixed_s1 = 0;
    radius_fixed_s2 = 0;
    radius_fixed_s3 = 0;
    radius_fixed_s4 = 0;
    center_fixed_s1 = CGeoPoint(0,0);
    center_fixed_s2 = CGeoPoint(0,0);
    center_fixed_s4 = CGeoPoint(0,0);
    me_fixed_angle = 0;
    angle_fixed_l = 9999;
    shiftstate = true;
    onlytrackline = false;
    stateline1 = 0;
    stateline2 = 0;
    stateline3 = 0;
    stateline4 = 0;
    state1_lock = false;
    // vmax = 4000;
    wmax = 10;
    circleMode = 0;
    vx_offset = 0;
    circle_out_angle = 0;
    keep_danger = false;
    vn0_vec = CVector(0, 0);
    last_vn = CVector(0, 0);
    deltheta_l_0 = 0;
    nextAccLocal = CVector(0, 0);
    trackLineYIntegral = CVector(0, 0);
}

void CCircleMotionV2::plan(const CVisionModule *pVision){
    if (pVision->getCycle() - lastcycle > 10) {
        clearParam();
    }
    lastcycle = pVision->getCycle();
    const PlayerVisionT& me = pVision->ourPlayer(task().executor);
    if(!RobotSensor::Instance()->IsIMUAvailable(task().executor)){
        use_imu[task().executor] = false;
        forceIMU = false;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,400+task().executor*100),QString("ID:%1 IMU not available!!!!!!!!!!!!!!!!!!!!").arg(task().executor).toLatin1(),COLOR_GREEN);
    }
    else forceIMU = true;
    if(forceIMU)use_imu[task().executor] = true;

    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
    //     use_imu[task().executor] = false;
    // }
    // if(use_imu[task().executor]!=true)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,400+task().executor*100),QString("ID:%1 IMU flag is 0!!!!!!!!!!!!!!!!!!!!").arg(task().executor).toLatin1(),COLOR_GREEN);
    style = task().player.style;
    vx_offset = task().player.vel.rotate(-me.Dir()).x(); //player.speed_x
    if (task().player.max_speed!=0) vmax = task().player.max_speed;
    if (task().player.max_rot_speed!=0) wmax = task().player.max_rot_speed;
    if (style == Cristiano_Ronaldo_dos_Santos_Aveiro_Turn) circleMode = Cristiano_Ronaldo_dos_Santos_Aveiro_Turn;
    else if (style == XaviTurn) circleMode = XaviTurn;
    else if (style == AroundTurnV2) circleMode = AroundTurnV2;
    else if (style == XaviTurnV2) circleMode = XaviTurnV2;
    else if (style == BackShift) circleMode = BackShift;
    else circleMode = AroundTurn;

    _predictedTargetPos = task().player.pos;
    _predictedTargetVel = task().player.vel;

//    if (predictDanger(pVision) && !task().player.specify_path_plan_area)
//    {
//        setSubTask(PlayerRole::makeItSmartGoto(vecNum, task().player.pos, me.Dir(), task().player.flag));
//        CStatedTask::plan(pVision);
//    }
//    else
//    {
//        setSubTask(nullptr);
//    }

}


CPlayerCommand* CCircleMotionV2::execute(const CVisionModule *pVision){
    const int vecNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    CCommandFactory* pCmdFactory = CmdFactory::Instance();
    CGeoPoint contact_l;
    if (style == XaviTurn || style == Cristiano_Ronaldo_dos_Santos_Aveiro_Turn || style == AroundTurn || style == AroundTurnV2 || style == XaviTurnV2)  //circle track
    {
        const CGeoPoint target_point_c = task().player.pos;
        const double radius_c = task().player.rotate_radius;
        circle_out_angle = task().player.angle;
        if(show_imu_debug)        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000,0),QString("task angel:%1").arg(circle_out_angle).toLatin1());
        }
        if (task().player.rotdir == 0) trackCircle(target_point_c, radius_c, circleMode, pVision);
        else trackCircle(target_point_c, radius_c, circleMode, pVision, true, task().player.rotdir);

    }
    else if (style == TrackLine || style == OnlyTrackLine) //line track
    {
        const CGeoPoint target_cutpoint_l = task().player.pos; //red
        const double target_angle_l = task().player.angle;
         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000,0),QString("task angel:%1").arg(target_angle_l).toLatin1());
        CGeoLine targetline_l(target_cutpoint_l,target_angle_l); // can change
        double me_angle_l = Utils::Normalize(me.Dir());
        CVector me_dir = Utils::Polar2Vector(10,me.Dir());
        CVector target_dir = Utils::Polar2Vector(10,target_angle_l);
        double deltheta_l = me_dir.theta(target_dir);
        if (me_fixed_angle==0) me_fixed_angle = me_angle_l;
        if (me_fixed_point == CGeoPoint(0,0)) me_fixed_point = me.RawPos();
        CGeoLine meline_l(me.RawPos(),me.Dir());
        CGeoLine meline_fixed_l(me_fixed_point,me_fixed_angle);
        CGeoPoint intersect_point_l = targetline_l.Intersection(meline_l);  //black (can change)
        CGeoLine tocenter_l1(me.RawPos(), me.Dir()-PARAM::Math::PI/2);
        CGeoLine tocenter_l2(intersect_point_l, target_angle_l-(PARAM::Math::PI-deltheta_l)/2);
        CGeoPoint cen_l = tocenter_l1.Intersection(tocenter_l2);
        CGeoPoint cal_cut_l = targetline_l.projection(cen_l); //white
        CGeoPoint me_project_line  = targetline_l.projection(me.RawPos());

        if (state1_lock) shiftstate = false;
        if(me.RawPos().dist(me_project_line)<= dist_thread_small || style == OnlyTrackLine) onlytrackline = true;
        else onlytrackline = false;

        //judge the state(4)
        if (shiftstate)
        {
            if ((intersect_point_l-cal_cut_l)*(target_cutpoint_l-cal_cut_l)<0) //state 1
            {
                stateline1 = 1;
                stateline2 = 0;
                stateline3 = 0;
                state1_lock = true;
            }
            else if ((intersect_point_l-target_cutpoint_l)*(cal_cut_l-target_cutpoint_l)<0) //state 2
            {
                stateline1 = 0;
                stateline2 = 1;
                stateline3 = 0;
            }

            else if ((target_cutpoint_l-intersect_point_l)*(cal_cut_l-intersect_point_l)<0) //state 3
            {
                stateline1 = 0;
                stateline2 = 0;
                stateline3 = 1;
            }
        }

        if(me_dir*(intersect_point_l-me.RawPos())<0)
        {
            stateline1 = 0;
            stateline2 = 0;
            stateline3 = 0;
            stateline4 = 1;
        }

        if(onlytrackline)
        {
            trackLine(target_cutpoint_l, target_angle_l, vx_offset, pVision);
            stateline1 = 0;
            stateline2 = 0;
            stateline3 = 0;
            stateline4 = 0;
        }

        //debug
        if (show_CircleMotionV2_state)
        {
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2800),QString("state1_lock: %1").arg(state1_lock).toLatin1());
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2600),QString("stateline1: %1").arg(stateline1).toLatin1());
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2400),QString("stateline2: %1").arg(stateline2).toLatin1());
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2200),QString("stateline3: %1").arg(stateline3).toLatin1());
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1900),QString("stateline4: %1").arg(stateline4).toLatin1());
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1700),QString("shift: %1").arg(shiftstate).toLatin1());
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-3000),QString("onlytrackline: %1").arg(onlytrackline).toLatin1());
        }
        if (show_CircleMotionV2_plot)
        {
            GDebugEngine::Instance()->gui_debug_x(target_cutpoint_l, 2);
            GDebugEngine::Instance()->gui_debug_line(target_cutpoint_l,CGeoPoint(target_cutpoint_l.x()+1000*cos(target_angle_l), target_cutpoint_l.y()+1000*sin(target_angle_l)), 2);
        }

        //don't enter below
        //state execute
        if (stateline1 && !(stateline2 || stateline3)) //state 1
        {
            CGeoPoint intersect_point_s1 = targetline_l.Intersection(meline_l);
            CGeoLine tocenter_l1_s1(me.RawPos(), me.Dir()+PARAM::Math::PI/2);
            CGeoLine tocenter_l2_s1(intersect_point_s1, target_angle_l-(PARAM::Math::PI-deltheta_l)/2);
            CGeoPoint center_s1 = tocenter_l1_s1.Intersection(tocenter_l2_s1);
            double radius_s1 = center_s1.dist(target_cutpoint_l);
//            if (radius_s1 <= 50) radius_s1 = 150;
            if (radius_fixed_s1 == 0) radius_fixed_s1 = radius_s1;
            if (center_fixed_s1 == CGeoPoint(0,0)) center_fixed_s1 = center_s1;
            CGeoPoint contact_s1 = targetline_l.projection(center_fixed_s1);

            //circle2line
            CGeoPoint melast_s1 = pVision->ourPlayer(pVision->getCycle()-2,vecNum).Pos();
            CGeoLine cutline_s1(contact_s1,CGeoPoint(contact_s1.x()+5000*cos(target_angle_l+PARAM::Math::PI/2), contact_s1.y()+5000*sin(target_angle_l+PARAM::Math::PI/2)));
            CVector centers1_me_vec = me.RawPos()-center_fixed_s1;
            CVector centers1_contact1_vec = contact_s1-center_fixed_s1;
            if (( (melast_s1.x()*cutline_s1.a()+melast_s1.y()*cutline_s1.b()+cutline_s1.c()) * (me.X()*cutline_s1.a()+me.Y()*cutline_s1.b()+cutline_s1.c()) < 0 ) &&  pVision->ourPlayer(pVision->getCycle()-2,vecNum).Valid() && centers1_me_vec*centers1_contact1_vec>0)
            {
                state_c2l_s1 = 1;
            }

            if (state_c2l_s1 == 1)
            {
                trackLine(target_cutpoint_l, target_angle_l, vx_offset, pVision);
            }
            else if (state_c2l_s1 == 0)
            {
                if (radius_fixed_s1 < 100) driftTurn(target_cutpoint_l, pVision);
                else trackCircle(center_fixed_s1, radius_fixed_s1, circleMode, pVision);
            }
            if (show_CircleMotionV2_state)
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),"State1!!!");
        }
        else if (stateline2 && !(stateline1 || stateline3)) //state 2
        {
            CGeoPoint contact_s2 = target_cutpoint_l;
            CGeoPoint melast_s2 = pVision->ourPlayer(pVision->getCycle()-2,vecNum).Pos();
            CVector oppo_inter2me = (me.RawPos()-intersect_point_l).unit()*(intersect_point_l.dist(target_cutpoint_l)); //4.21
            CGeoPoint meStart(intersect_point_l.x()+oppo_inter2me.x(), intersect_point_l.y()+oppo_inter2me.y());

            if (angle_fixed_l == 9999) angle_fixed_l = (meStart-me_fixed_point).dir();

            CGeoLine cutline_s2_l2c(meStart, me.Dir()+PARAM::Math::PI/2);
            CGeoPoint intersect_point_s2 = targetline_l.Intersection(meline_l);
            CGeoLine tocenter_l1_s2(target_cutpoint_l, target_angle_l+PARAM::Math::PI/2);
            CGeoLine tocenter_l2_s2(intersect_point_s2, target_angle_l-(PARAM::Math::PI-deltheta_l)/2);
            CGeoPoint center_s2 = tocenter_l1_s2.Intersection(tocenter_l2_s2);
            double radius_s2 = center_s2.dist(target_cutpoint_l);
//            if (radius_s2 <= 100) radius_s2 = 150;
            if (radius_fixed_s2 ==0) radius_fixed_s2 = radius_s2;
            if (center_fixed_s2 == CGeoPoint(0,0)) center_fixed_s2 = center_s2;
            CGeoLine cutline_s2_c2l(contact_s2, target_angle_l+PARAM::Math::PI/2);
            CVector centers2_me_vec = me.RawPos()-center_fixed_s2; //4.21
            CVector centers2_mestart_vec = meStart-center_fixed_s2;
            CVector centers2_contact2_vec = contact_s2-center_fixed_s2;

            if (((melast_s2.x()*cutline_s2_l2c.a()+melast_s2.y()*cutline_s2_l2c.b()+cutline_s2_l2c.c()) * (me.X()*cutline_s2_l2c.a()+me.Y()*cutline_s2_l2c.b()+cutline_s2_l2c.c()) < 0 ) &&  pVision->ourPlayer(pVision->getCycle()-2,vecNum).Valid() && centers2_me_vec*centers2_mestart_vec>0)
            {
                state_l2c = 1;
                if (show_CircleMotionV2_state)
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2400),"Line2Circle!!!");
            }
            if (state_l2c == 0)
            {
                double vlim_tocircle = radius_s2<100? 1000 : sqrt(ffmax*radius_s2/(4*m_car));
                trackLine(meStart, (intersect_point_l-me.RawPos()).dir(), vlim_tocircle, pVision); //4.21
            }

            if ( ((melast_s2.x()*cutline_s2_c2l.a()+melast_s2.y()*cutline_s2_c2l.b()+cutline_s2_c2l.c()) * (me.X()*cutline_s2_c2l.a()+me.Y()*cutline_s2_c2l.b()+cutline_s2_c2l.c()) < 0 ) &&  pVision->ourPlayer(pVision->getCycle()-2,vecNum).Valid() && centers2_me_vec*centers2_contact2_vec>0)
            {
                state_c2l_s2 = 1;
                if (show_CircleMotionV2_state)
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2400),"Circle2Line!!!");
            }
            if (state_c2l_s2 == 1 && state_l2c ==1) trackLine(contact_s2, target_angle_l, vx_offset, pVision);
            else if (state_c2l_s2 == 0 && state_l2c ==1)
            {
                if (radius_fixed_s2 < 100) driftTurn(target_cutpoint_l, pVision);
                else trackCircle(center_s2, radius_s2, circleMode, pVision);
            }

            //debug
            if (show_CircleMotionV2_plot)
            {
                GDebugEngine::Instance()->gui_debug_line(meStart,CGeoPoint(meStart.x()+1000*cos(me.Dir()+PARAM::Math::PI/2), meStart.y()+1000*sin(me.Dir()+PARAM::Math::PI/2)));
                GDebugEngine::Instance()->gui_debug_line(contact_s2, CGeoPoint(contact_s2.x()+1000*cos(target_angle_l+PARAM::Math::PI/2), contact_s2.y()+1000*sin(target_angle_l+PARAM::Math::PI/2)));

            }
            if (show_CircleMotionV2_state)
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2200),QString("state_l2c: %1").arg(state_l2c).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2000),QString("state_c2l_s2: %1").arg(state_c2l_s2).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),"State2!!!");

        }
        else if (stateline3 && !(stateline2 || stateline1)) //state 3
        {
//            CVector me2contact_vec = target_cutpoint_l-me.RawPos(); //4.21
//            double deltheta_s3 = me_dir.theta(me2contact_vec);
//            deltheta_s3 = deltheta_s3+(PARAM::Math::PI/6)*(deltheta_s3/fabs(deltheta_s3));
//            nextSpeed.setVector(nextSpeed.x(),nextSpeed.y());
//            rotVel = -deltheta_s3*Kp_angle_l_real*2;
            driftTurn(target_cutpoint_l, pVision);

            //clear
            clearParam();
            //debug
            if (show_CircleMotionV2_state) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),"State3!!!");
        }

        else if(stateline4) //state 4
        {
//            CGeoPoint center_s4;
//            double radius_s4 = pow(nextSpeed.x(),2)*m_car/ffmax;
//            if (radius_s4 < 50) radius_s4 = 150;
//            if (radius_fixed_s4==0) radius_fixed_s4 = radius_s4;
//            CVector me_verti1_vec = Utils::Polar2Vector(1,me.Dir()+PARAM::Math::PI/2);
//            if (target_dir*me_verti1_vec>0)
//            {
//                center_s4 = CGeoPoint(me.X()+radius_fixed_s4*cos(me.Dir()+PARAM::Math::PI/2), me.Y()+radius_fixed_s4*sin(me.Dir()+PARAM::Math::PI/2));
//            }
//            else center_s4 = CGeoPoint(me.X()+radius_fixed_s4*cos(me.Dir()-PARAM::Math::PI/2), me.Y()+radius_fixed_s4*sin(me.Dir()-PARAM::Math::PI/2));
//            if(center_fixed_s4==CGeoPoint(0,0)) center_fixed_s4 = center_s4;
//            trackCircle(center_fixed_s4, radius_fixed_s4, circleMode, pVision);
            driftTurn(target_cutpoint_l, pVision);

            //clear
            clearParam();
            //debug
            if (show_CircleMotionV2_state) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),"State4!!!");
        }
    }
    // else if (style == BackShift) // 后卫快速过禁区角点任务
    // {
    //     // 任务参数解析
    //     const CGeoPoint target = task().player.pos;
    //     const double target_angle = task().player.angle;
    //     const bool use_dir_pid = task().player.flag & PlayerStatus::USE_DIR;
    //     bool isSuccess = backshift(
    //         target,
    //         target_angle,
    //         use_dir_pid,
    //         pVision
    //     );
    //     if(!isSuccess) {
    //         return subTask()->execute(pVision);
    //     }
    // }

    if (show_CircleMotionV2_msg)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2700),QString("vmax: %1").arg(vmax).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2900),QString("style: %1").arg(task().player.style).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-3100),QString("target_cutpoint_l.x: %1").arg(task().player.pos.x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-3300),QString("target_cutpoint_l.y: %1").arg(task().player.pos.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-3500),QString("target_angle_l: %1").arg(task().player.angle).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-3700),QString("vx_offset: %1").arg(vx_offset).toLatin1());
    }
    if(me.RawPos().dist(task().player.pos)<1e-4 && !imu_flag)
    {
        nextSpeed = CVector(0,0);
        rotVel = 0;
    }
    //limit rotvel
    else if (imu_flag) {
        rotVel = Utils::Normalize(rotVel);
    }
    else {
        rotVel = fmax(rotVel, -wmax);
        rotVel = fmin(rotVel, wmax);
    }
    // std::random_device rd;
    // std::mt19937 gen(rd());
    // std::uniform_real_distribution<> dis(-80.0/180.0*3.14, 80.0/180.0*3.14);
    // rotVel = dis(gen);
    // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(500,rotVel), COLOR_YELLOW);

    // check dss only write trackline
    if (task().player.flag & PlayerStatus::ALLOW_DSS) {
        int priority = 0;
        double future_comp = imu_flag ? 0 : rotVel*delt;
        CVector globalVel = nextSpeed.rotate((me.Dir()+future_comp));
        CVector finalVel = Utils::Polar2Vector(vx_offset, task().player.angle);
        CGeoPoint finalPos = task().player.pos;
        double usedtime = predictedTime(me, finalPos, finalVel);// use compute motion 2d ,may not be accurate
        CVector tempVel = DynamicSafetySearch::Instance()->SafetySearch(vecNum, globalVel, pVision, priority, finalPos, task().player.flag, usedtime, vmax); //may wrong
        if (WorldModel::Instance()->CurrentRefereeMsg() == "GameStop" && tempVel.mod() > 150*10) {
        }
        else {
            if (new_debug){
                GDebugEngine::Instance()->gui_debug_msg(me.Pos(), QString("[circle] DSS: (%1 %2) -> (%3 %4)").arg(globalVel.x()).arg(globalVel.y()).arg(tempVel.x()).arg(tempVel.y()).toLatin1());
            }
            globalVel = tempVel;
        }
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(),me.Pos() +nextSpeed.rotate(me.Dir()),COLOR_RED);
        // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+nextSpeed.rotate(me.Dir()),"GlbVel",COLOR_RED);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(),me.Pos() +tempVel,COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+tempVel,"DSSVel",COLOR_GREEN);
        // To avoid reducing the velocity suddenly to zero, or the player will accelerate from zero.
        // if(globalVel.mod() > 1e-4)
            nextSpeed = globalVel.rotate(-(me.Dir()+future_comp));
    }

    imu_flag =  globalImu && use_imu[vecNum] ? imu_flag : false;
    bool writeFile = false;
    if(writeFile){
        if(isSim){
            std::ofstream outFile("circle_vel_sim", std::ios::out | std::ios::app); 
            QDateTime UTC(QDateTime::currentDateTimeUtc());
            long long int nowTime = UTC.toMSecsSinceEpoch();
            outFile << nowTime << std::endl;
            outFile << rotVel << " " << me.RawRotVel() << std::endl;
            outFile.close();
        }else{
            std::ofstream outFile("circle_vel", std::ios::out | std::ios::app); 
            QDateTime UTC(QDateTime::currentDateTimeUtc());
            long long int nowTime = UTC.toMSecsSinceEpoch();
            outFile << nowTime << std::endl;
            outFile << rotVel << " " << me.RawRotVel() << std::endl;
            outFile.close();
        }
    }

    if(show_CircleMotionV2_msg)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,2000),QString("cirMove IMU: %1 %2 %3 %4").arg(imu_flag).arg(globalImu).arg(use_imu[vecNum]).arg(pVision->ourPlayer(vecNum).ImuDirBias(), 0, 'f', 2).toLatin1());
    
    if(vecNum == 11) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1800, -4700), QString("vx:%1, vy%2").arg(nextSpeed.x()).arg(nextSpeed.y()).toLatin1(), COLOR_ORANGE);

    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNum, nextSpeed.x(), nextSpeed.y(), rotVel, imu_flag, task().player.dribble_power,
        0, NULL, NULL, NULL, false, nextAccLocal.x(), nextAccLocal.y()));
//    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNum, 0, 0, 0, 0, 0));
}

bool CCircleMotionV2::predictDanger(const CVisionModule* pVision)
{
    CGeoPoint myGoalPos(-PARAM::Field::PITCH_LENGTH/2, 0);
    CGeoPoint theirGoalPos(PARAM::Field::PITCH_LENGTH/2, 0);
    bool isDanger = false;
    const int vecNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    double buffer = 50;
    double vx = me.Vel().rotate(-me.Dir()).x();
    double x_offset = vx > 0 ? pow(vx,2)/(2*0.9*MAX_ACC) : -pow(vx,2)/(2*0.9*MAX_ACC);
    CVector me2emergency = Utils::Polar2Vector(x_offset, me.Dir());
    CGeoPoint emergencyPos(me.RawPos()+me2emergency);
    if (!Utils::IsInFieldV2(emergencyPos, buffer) || !Utils::IsInFieldV2(me.RawPos(), buffer))
    {
        isDanger = true;
    }

    if (Utils::InOurPenaltyArea(emergencyPos, buffer)||Utils::InOurPenaltyArea(me.RawPos(), buffer))
    {
        isDanger = true;
    }

    if (Utils::InTheirPenaltyArea(emergencyPos, buffer)||Utils::InTheirPenaltyArea(me.RawPos(), buffer))
    {
        isDanger = true;
    }

    return isDanger;
}

void CCircleMotionV2::driftTurn(const CGeoPoint targetPoint, const CVisionModule* pVision)
{
    const int vecNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    CVector me_dir = Utils::Polar2Vector(1, me.Dir());
    double target_vel = me.Vel().mod() < 500? 500 : me.Vel().mod();
    double acc = target_vel - VisionModule::Instance()->previousLocalCommand(task().executor,1).x();
    acc = std::copysign(std::fmin(std::abs(acc), 20), acc);
    target_vel = VisionModule::Instance()->previousLocalCommand(task().executor,1).x() + acc;
    vx_offset = std::fmin(target_vel, 500);
    if (vx_offset < 0) vx_offset = 0;
    circle_out_angle = (targetPoint-me.RawPos()).dir();
    circleMode = 1;
    double radius = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    CVector me2step = Utils::Polar2Vector(radius, me.Dir());
    CGeoPoint center(me.RawPos() + me2step);
    trackCircle(center, radius, circleMode, pVision);
}

void CCircleMotionV2::trackCircle(
    const CGeoPoint& center, 
    const double radius, 
    const int circleMode, 
    const CVisionModule *pVision, 
    bool inverse, 
    int isAntiCircle
)
{
    imu_flag = false;
    const double rawRotVelRatio = 0.2;
    const int vecNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    CVector me_dir = Utils::Polar2Vector(1, me.Dir());
    CVector me2center = center-me.RawPos();
    if (isAntiCircle == 0) // havn't specified turnning direction
    {
        if (me_dir.theta(me2center)>0) isAntiCircle = -1;
        else isAntiCircle = 1;
    }
    CGeoPoint mecirclecenter;
    double dotv2 = 0;
    double angle_dist = 0;
    bool has_imu_target_angle = false;
    double imu_target_angle = me.Dir();
    const bool use_imu_mode = globalImu && use_imu[vecNum] && !isSim;
    bool speed_in_target_frame = false;
    double speed_frame_angle = me.Dir();
    if (circleMode == AroundTurn)
    {
        if(show_circlemode_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000,400),QString("AroundTurn").toLatin1());
        if (inverse)
        {
            CVector new_me_dir = me_dir.rotate(PARAM::Math::PI/2);
            double vt2 = me.Vel()*new_me_dir;
            dotv2 = (pow(ffmax/(0.9*m_car),2)-pow(vt2,4)/pow(radius,2))/(1+pow(I_car,2)/pow(m_car*radius,2)); //1.1
            // debugEngine->gui_debug_msg(CGeoPoint(-3500,-2800),QString("nextSpeed: %1 %2").arg(nextSpeed.x()).arg(nextSpeed.y()).toLatin1());
            // debugEngine->gui_debug_msg(CGeoPoint(-3500,-3000),QString("before vt0: %1").arg(vt0).toLatin1());
            if (isAntiCircle == 1)
                vt0 = -abs(nextSpeed.y());
            else if (isAntiCircle == -1)
                vt0 = abs(nextSpeed.y());
            // vt0 = nextSpeed.y();
            // debugEngine->gui_debug_msg(CGeoPoint(-3500,-2600),QString("vt0: %1").arg(vt0).toLatin1());
            double dotv = dotv2>=0 ? sqrt(dotv2) : 0;
            double vt1;
            if (isAntiCircle == 1)
                vt1 = vt0 - delt*dotv;
            else if(isAntiCircle == -1)
                vt1 = vt0 + delt*dotv;
            //vlim
            if (fabs(vt1) >= vmax)
            {
                vt1 = vt1 >0 ? vmax : -vmax;
            }
            vt0 = vt1;
            CVector tocenter = Utils::Polar2Vector(radius, 1*me.Dir());
            mecirclecenter.fill(me.X()+tocenter.x(),me.Y()+tocenter.y());
            CVector dist_err_vec = center-mecirclecenter;
            // CVector vn1_vec = isSim ? (center-mecirclecenter)*Kp_dist_c_sim : (center-mecirclecenter)*Kp_dist_c_real;
            double vn1 = trackCircle_DistController.control(dist_err_vec.mod(), 0);
            CVector vn1_vec = dist_err_vec.unit()*vn1;
            if (vn1_vec.mod() >= vnmax) vn1_vec = vn1_vec.unit()*vnmax;
            // vn1_vec = vn1_vec.rotate(-me.Dir());
            vn1_vec = vn1_vec.rotate(-dist_err_vec.dir());
            vn1_vec.setVector(vn1_vec.x(),0);
            rotVel = -1*vt1/radius;
            CVector me2center = center-me.RawPos();
            CVector me_dir_target = me2center.rotate(0);
            imu_target_angle = me_dir_target.dir();
            has_imu_target_angle = true;
            speed_frame_angle = imu_target_angle;
            speed_in_target_frame = true;
            angle_dist = me_dir_target.theta(1*me_dir);
            double rotVelComp = trackCircle_AngController.control(angle_dist, 0);
            // rotVel += isSim ? angle_dist*Kp_angle_c_sim : angle_dist*Kp_angle_c_real;
            rotVel += rotVelComp;
            nextSpeed = CVector(0,vt1) + vn1_vec; 
        }
        else
        {
            CVector new_me_dir = me_dir.rotate(PARAM::Math::PI/2);
            double vt2 = me.Vel()*new_me_dir;
            dotv2 = (pow(ffmax/(0.9*m_car),2)-pow(vt2,4)/pow(radius,2))/(1+pow(I_car,2)/pow(m_car*radius,2)); //1.1
            vt0 = nextSpeed.y();
            double dotv = dotv2>=0 ? sqrt(dotv2) : 0;
            double vt1 = vt0 - delt*dotv;
            //vlim
            if (fabs(vt1) >= vmax)
            {
                vt1 = vt1 >0 ? vmax : -vmax;
            }
            vt0 = vt1;
            CVector tocenter = Utils::Polar2Vector(radius, 1*me.Dir());
            mecirclecenter.fill(me.X()+tocenter.x(),me.Y()+tocenter.y());
            CVector dist_err_vec = center-mecirclecenter;
            // CVector vn1_vec = isSim ? (center-mecirclecenter)*Kp_dist_c_sim : (center-mecirclecenter)*Kp_dist_c_real;
            double vn1 = trackCircle_DistController.control(dist_err_vec.mod(), 0);
            CVector vn1_vec = dist_err_vec.unit()*vn1;
            if (vn1_vec.mod() >= vnmax) vn1_vec = vn1_vec.unit()*vnmax;
            // vn1_vec = vn1_vec.rotate(-me.Dir());
            vn1_vec = vn1_vec.rotate(-dist_err_vec.dir());
            vn1_vec.setVector(vn1_vec.x(),0);
            rotVel = -1*vt1/radius;
            CVector me2center = center-me.RawPos();
            CVector me_dir_target = me2center.rotate(0);
            imu_target_angle = me_dir_target.dir();
            has_imu_target_angle = true;
            speed_frame_angle = imu_target_angle;
            speed_in_target_frame = true;
            angle_dist = me_dir_target.theta(1*me_dir);
            // rotVel += isSim ? angle_dist*Kp_angle_c_sim : angle_dist*Kp_angle_c_real;
            double rotVelComp = trackCircle_AngController.control(angle_dist, 0);
            rotVel += rotVelComp;
            nextSpeed = CVector(0,vt1) + vn1_vec; 
        }   
    }
    else if (circleMode == AroundTurnV2)
    {
        if(show_circlemode_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000,400),QString("AroundTurnV2").toLatin1());
        int vecNum = task().executor;
        const PlayerVisionT& me = pVision->ourPlayer(vecNum);
        CVector me2center = center-me.RawPos();
        CGeoPoint me_stable_pos = center + Utils::Polar2Vector(radius, me2center.dir()+PARAM::Math::PI);
        CGeoPoint me_target_pos = center + Utils::Polar2Vector(radius, circle_out_angle+PARAM::Math::PI);
        

        // y direction: planning
        // consider the circle motion as a line motion
        const double vertical_vmax = vmax;
        CVector stable_vec = me_stable_pos - center;
        CVector target_vec = me_target_pos - center;
        double dir_dist = Utils::Normalize(target_vec.dir() - stable_vec.dir());
        double vertical_dist = radius * dir_dist;
        int rotdir = dir_dist > 0 ? 1 : -1;
        CVector rot_unit = Utils::Polar2Vector(1, me2center.dir() + rotdir*PARAM::Math::PI/2);

        double acc, time_all, time_acc, time_dec, time_flat;
        double acc_factor = isSim ? 2.0 : 0.7;  // temp 2.0 0.7
        double raw_vel_factor = 0.4;
        CVector meVelNow = raw_vel_factor * me.RawVel() + (1-raw_vel_factor) * me.Vel();
        double cur_vel_y = meVelNow * Utils::Polar2Vector(1, me2center.dir() + PARAM::Math::PI/2);
        if(fabs(cur_vel_y) < 1.0) cur_vel_y = 0.0;
        compute_motion_1d(vertical_dist, cur_vel_y, 0, 4000, 4000, vertical_vmax, acc_factor, acc_factor, 1.0, acc, time_all, time_acc, time_dec, time_flat, MOVE_Y); // vel factor 1.0 4000 4000
        double vy = cur_vel_y + acc*delt;
        // if(fabs(dir_dist) < PARAM::Math::PI/9) vy /= 2.0;
        vy *= fmax(0.2,fmin(1.0,fabs(dir_dist)/(PARAM::Math::PI/10)));
        vy = vy > vertical_vmax ? vertical_vmax : vy;
        vy = vy < -vertical_vmax ? -vertical_vmax : vy;


        CVector vy_vec = CVector(0, vy);
        
        // rot: pid control
        double dir_comp = fabs(dir_dist) > M_PI/2 ? M_PI - fabs(dir_dist) : fabs(dir_dist);
        double future_t = delt * 10 * fmin(1.0,fmax((fabs(dir_comp)/PARAM::Math::PI*2), 0.1)); // 10s
        double me_future_angle_comp = (cur_vel_y*future_t + 0.5*acc*future_t*future_t) / radius;
        CGeoPoint me_future_pos = center + Utils::Polar2Vector(radius, me2center.dir() - me_future_angle_comp + PARAM::Math::PI);
        double target_angle_l = (center - me_future_pos).dir();
        CVector me_dir = Utils::Polar2Vector(1,me.Dir());
        CVector target_dir = Utils::Polar2Vector(1,target_angle_l);
        imu_target_angle = target_angle_l;
        has_imu_target_angle = true;

        if(globalImu && use_imu[vecNum] && !isSim) {
            imu_flag = true;
            rotVel = Utils::Normalize(target_angle_l + pVision->ourPlayer(vecNum).ImuDirBias());
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,2200),QString("IMU Dir Bias: %1").arg(pVision->ourPlayer(vecNum).ImuDirBias(), 0, 'f', 2).toLatin1());
        }
        else {
            imu_flag = false;
            double deltheta_l = target_dir.theta(me_dir);
            double D_theta = deltheta_l - deltheta_l_0;
            if (fabs(deltheta_l_0) < 1e-4) D_theta = 0;
            if (isSim) rotVel = deltheta_l*Kp_angle_c_sim + D_theta*kd_angle_c_sim;
            else rotVel = deltheta_l*Kp_angle_c_real + D_theta*kd_angle_c_real;

            rotVel = fmin(rotVel, wmax);
            rotVel = fmax(rotVel, -wmax);
            deltheta_l_0 = deltheta_l;
        }

        // x direction: pid control
        CVector dist_target_vec = center - me_stable_pos;
        CVector dist_err_vec = me2center - dist_target_vec;
        CVector dist_err_vec_dot = dist_err_vec - dist_err_vec_0;
        dist_err_vec_0 = dist_err_vec;
        if(dist_err_vec_0.mod() < 1e-4) dist_err_vec_dot = CVector(0,0);

        CVector vn_vec = isSim ? dist_err_vec*Kp_dist_c_sim + dist_err_vec_dot*kd_dist_c_sim : dist_err_vec*Kp_dist_c_real + dist_err_vec_dot*kd_dist_c_real;
        if (vn_vec.mod() >= vnmax) vn_vec = vn_vec.unit()*vnmax;
        double yaw_future_comp = use_imu_mode ? 0 : rotVel*delt;
        vn_vec = vn_vec.rotate(-(me.Dir() + yaw_future_comp));

        // calculate nextSpeed
        nextSpeed = vy_vec + vn_vec;

        // tangential acceleration from compute_motion_1d
        nextAccLocal = CVector(0, acc);

        // debug
        if (show_CircleMotionV2_plot)
        {
            GDebugEngine::Instance()->gui_debug_line(center, me_stable_pos, 0);
            GDebugEngine::Instance()->gui_debug_line(center, me_target_pos, 0);
            GDebugEngine::Instance()->gui_debug_line(center, center + Utils::Polar2Vector(radius, me2center.dir()), 0);
            GDebugEngine::Instance()->gui_debug_line(center, center + Utils::Polar2Vector(radius, circle_out_angle), 0);
            GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + rot_unit*(-fabs(vy)), 0);
            GDebugEngine::Instance()->gui_debug_x(me_stable_pos, 0);
            GDebugEngine::Instance()->gui_debug_x(me_target_pos, 1);
            GDebugEngine::Instance()->gui_debug_x(me_future_pos, COLOR_GREEN);
        }
        if (show_CircleMotionV2_msg) 
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),QString("vx: %1 %2").arg(vn_vec.x()).arg(vn_vec.y()).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2400),QString("vy: %1 %2 %3 %4").arg(cur_vel_y).arg(acc*delt).arg(rotdir).arg(dir_dist).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2200),QString("nextSpeed: %1 %2").arg(nextSpeed.x()).arg(nextSpeed.y()).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2000),QString("rotVel: %1").arg(rotVel).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-1800),QString("rotComp: %1").arg(future_t/delt).toLatin1());
        }
    }
    else if (circleMode == XaviTurn)
    {
        if(show_circlemode_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000,400),QString("XaviTurn").toLatin1());
        if (inverse)
        {
            vt0 = me.Vel()*me_dir;
            dotv2 = (pow(ffmax/(0.9*m_car),2)-pow(vt0,4)/pow(radius,2))/(1+pow(I_car,2)/pow(m_car*radius,2));
            double dotv = dotv2>=0 ? sqrt(dotv2) : 0;
            double vt1 = vt0 - delt*dotv;
            if (vt1 > 0) vt1 = -delt*dotv;
            //vlim
            if (fabs(vt1) >= vmax)
            {
                vt1 = vt1 >0 ? vmax : -vmax;
            }
            vt0 = vt1;
            rotVel = -isAntiCircle*vt1/radius;
            imu_target_angle = (center - me.RawPos()).rotate(-isAntiCircle*PARAM::Math::PI/2).dir();
            has_imu_target_angle = true;
            speed_frame_angle = imu_target_angle;
            speed_in_target_frame = true;
            nextSpeed = CVector(vt1,0);
        }
        else
        {
            vt0 = me.Vel()*me_dir;
            dotv2 = (pow(ffmax/(0.9*m_car),2)-pow(vt0,4)/pow(radius,2))/(1+pow(I_car,2)/pow(m_car*radius,2)); //1.1
            double dotv = dotv2>=0 ? sqrt(dotv2) : 0;
            double vt1 = vt0 + delt*dotv;
            //vlim
            if (vt1 >= vmax)
            {
                vt1 = vmax;
            }
            vt0 = vt1;
            CVector tocenter = Utils::Polar2Vector(radius, me.Dir()+isAntiCircle*PARAM::Math::PI/2);
            mecirclecenter.fill(me.X()+tocenter.x(),me.Y()+tocenter.y());
            CVector vn1_vec = isSim ? (center-mecirclecenter)*Kp_dist_c_sim : (center-mecirclecenter)*Kp_dist_c_real;
            if (vn1_vec.mod() >= vnmax) vn1_vec = vn1_vec.unit()*vnmax;
            vn1_vec = vn1_vec.rotate(-me.Dir());
            vn1_vec.setVector(0,vn1_vec.y());
            rotVel = isAntiCircle*vt1/radius;
            CVector me2center = center-me.RawPos();
            CVector me_dir_target = me2center.rotate(-isAntiCircle*PARAM::Math::PI/2);
            imu_target_angle = me_dir_target.dir();
            has_imu_target_angle = true;
            speed_frame_angle = imu_target_angle;
            speed_in_target_frame = true;
            angle_dist = me_dir_target.theta(me_dir);
            rotVel += isSim ? angle_dist*Kp_angle_c_sim : angle_dist*Kp_angle_c_real;
            nextSpeed = CVector(vt1,0) + vn1_vec;
        }

    }
    else if (circleMode == Cristiano_Ronaldo_dos_Santos_Aveiro_Turn) //rot around the center
    {
        if(show_circlemode_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000,400),QString("CR7Turn").toLatin1());
        double rotVelNow = rawRotVelRatio*me.RawRotVel() + (1-rawRotVelRatio)*rotVel;
        angle_dist = Utils::Normalize(circle_out_angle - me.RawDir());
        imu_target_angle = circle_out_angle;
        has_imu_target_angle = true;
        // double vy_factor = fabs(angle_dist)/PARAM::Math::PI;
        double vy_factor = 1;
        double dot_vw_2 = pow(ffmax,2)/(m_car*radius*radius+I_car);
        double dot_vw = dot_vw_2>0? sqrt(dot_vw_2) : 0;
        if (radius > 110)
        {
            vy_factor = 1.0;
            dot_vw*=1.2;
        }
        dot_vw = rotateMaxAcc;
        double aw_real, time_acc, time_dec, time_flat, time_all;
        // double acc_factor = isSim ? 3.5 : 3-0.9*log2(fabs(angle_dist));  //if not overshoot ,acc_factor for sim should be 3.5
        double acc_factor = isSim ? 3.5 : 2-0.001*log2(fabs(angle_dist));  //if not overshoot ,acc_factor for sim should be 3.5
        if(task().player.FORCE_ACC)dot_vw = task().player.force_acc;
        compute_motion_1d(-angle_dist, rotVelNow, 0, dot_vw, dot_vw, wmax, acc_factor, acc_factor, 1.0, aw_real, time_all, time_acc, time_dec, time_flat, ROTATE);
        rotVel = rotVelNow + aw_real*delt;
        double ct, st;
        st = sin(0.23515097);
        ct = cos(0.23515097);
        double l = sqrt(pow(23,2)+pow(96,2));
        double vx, vy;
        if(rotVel > 0){
            vx = rotVel*l*st;
            vy = -rotVel*l*ct;
        }
        else{
            vx = -rotVel*l*st;
            vy = -rotVel*l*ct;
        }
        // if (fabs(angle_dist)<0.2) rotVel /= 1.4;    // 2.0
        // nextSpeed = CVector(vx_offset, -rotVel*radius*vy_factor);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2500,-1500),QString("afactor:%1 w_acc: %2").arg(acc_factor).arg(aw_real).toLatin1());
        nextSpeed = CVector(vx + vx_offset, vy);
    }
    else if (circleMode == XaviTurnV2) 
    {
        if(show_circlemode_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000,400),QString("XaviTurnV2").toLatin1());
        double rotVelNow = rawRotVelRatio*me.RawRotVel() + (1-rawRotVelRatio)*rotVel;
        double angle_dist = Utils::Normalize(circle_out_angle - me.Dir());
        imu_target_angle = circle_out_angle;
        has_imu_target_angle = true;
        double x_dist = fabs(angle_dist * radius);

        // x direction: planning
        double acc, time_all, time_acc, time_dec, time_flat;
        double acc_factor = isSim ? 1.5 : 1.0-0.1*log2(fabs(angle_dist));
        double cur_vel_x = me.Vel() * Utils::Polar2Vector(1, me.Dir());
        compute_motion_1d(-x_dist, cur_vel_x, 0, MAX_ACC, MAX_ACC, vmax, acc_factor, acc_factor, 1.0, acc, time_all, time_acc, time_dec, time_flat, MOVE_X);
        double vx = cur_vel_x + acc*delt;
        if(fabs(angle_dist) < PARAM::Math::PI/9) vx /= 1.5;
        vx = vx > vmax ? vmax : vx;
        vx = vx < -vmax ? -vmax : vx;
        CVector vx_vec = CVector(vx, 0);

        // y direction: should be zero theoretically

        // rot:
        rotVel = (cur_vel_x + acc*delt*6) / radius * (angle_dist > 0 ? 1 : -1);

        nextSpeed = vx_vec;

        // x acceleration: reflect speed reduction when close to target
        nextAccLocal = CVector((vx - cur_vel_x) / delt, 0);

        if (show_CircleMotionV2_msg)
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),QString("vx: %1").arg(vx).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2400),QString("rotVel: %1").arg(rotVel).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2200),QString("nextSpeed: %1 %2").arg(nextSpeed.x()).arg(nextSpeed.y()).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2000),QString("angle_dist: %1").arg(angle_dist).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-1800),QString("acc:%1 %2").arg(acc).arg(acc_factor).toLatin1());
        }
    }
    
    if(show_imu_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4000,4000),QString("use_imu_mode:%1 IMU Target Angle: %2").arg(use_imu_mode).arg(imu_target_angle).toLatin1());

    if(use_imu_mode && speed_in_target_frame) {
        nextSpeed = nextSpeed.rotate(Utils::Normalize(speed_frame_angle - me.Dir()));
    }

    if(use_imu_mode && has_imu_target_angle) {
        imu_flag = true;
        rotVel = Utils::Normalize(imu_target_angle + pVision->ourPlayer(vecNum).ImuDirBias());
    }
    // if(use_imu_mode && circleMode == Cristiano_Ronaldo_dos_Santos_Aveiro_Turn) {
    // // IMU 模式下固件自行处理旋转，策略只下发纯平动速度
    // nextSpeed = CVector(vx_offset, 0);
    // }
    //debug
    if (show_CircleMotionV2_plot)
    {
        if (circleMode == 0) GDebugEngine::Instance()->gui_debug_arc(mecirclecenter,radius,0,360,1);
        GDebugEngine::Instance()->gui_debug_arc(center,radius,0,360,2);
    }
    if (show_CircleMotionV2_state) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2800),"Track Circle!!!");
    if (show_CircleMotionV2_msg)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2800),QString("isAntiCircle: %1").arg(isAntiCircle).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2600),QString("center.x: %1").arg(center.x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2400),QString("center.y: %1").arg(center.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2200),QString("radius: %1").arg(radius).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2000),QString("angle_dist: %1").arg(angle_dist).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,1800),QString("style: %1").arg(circleMode).toLatin1());
    }
}

void CCircleMotionV2::trackLine(const CGeoPoint& contact_l, const double angle_l,  double v_closetarget, const CVisionModule *pVision)
{
    if(show_CircleMotionV2_state) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2800),"Track Line!!!");
    // v_closetarget = selfpassRelativeVel;
    const int vecNum = task().executor;
    double linewmax = 8;  //角度pid速度阈值
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    double target_angle_l = angle_l;
    CVector me_dir = Utils::Polar2Vector(1,me.RawDir());
    // CVector me_dir = Utils::Polar2Vector(1,(pVision->ball().Valid() ? (pVision->ball().Pos()-me.Pos()).dir() : target_angle_l));
    CVector target_dir = Utils::Polar2Vector(1,target_angle_l);
    double theta_me2target = (contact_l-me.RawPos()).theta(target_dir); //我与目标线的夹角
    double deltheta_l = target_dir.theta(me_dir);   //我的朝向误差
    // double D_theta = deltheta_l - deltheta_l_0;
    double D_theta = -me.RawRotVel();    //微分先行，使用角速度作为微分项，而非朝向差的微分，以避免目标角度突变带来的朝向突变
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,1700),QString("dTheta: %1").arg(D_theta).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,1500),QString("Theta: %1").arg(deltheta_l).toLatin1());
    if(fabs(deltheta_l) < PARAM::Math::PI* 45.0 / 180.0 ) linewmax = 3;
    if(fabs(deltheta_l) < PARAM::Math::PI* 20.0 / 180.0 ) linewmax = 1;
    if(globalImu && use_imu[vecNum]){
        if(show_imu_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,2400),QString("USE IMU  IMU Dir Bias: %1").arg(pVision->ourPlayer(vecNum).ImuDirBias(), 0, 'f', 2).toLatin1());
        imu_flag = true;
        rotVel = Utils::Normalize(target_angle_l + pVision->ourPlayer(vecNum).ImuDirBias());
        // rotVel = Utils::Normalize( (pVision->ball().Valid() ? (pVision->ball().Pos()-me.Pos()).dir() : target_angle_l) + pVision->ourPlayer(vecNum).ImuDirBias());
    }
    else {
        imu_flag = false;
        //calculate rotVel
        if (fabs(deltheta_l_0) < 1e-4) D_theta = 0;
        if (isSim) rotVel = deltheta_l*Kp_angle_l_sim + D_theta*Kd_angle_l_sim;
        else {
            bool BAN_KD = false;
            if(me.Pos().dist(contact_l) < 200 && BAN_KD) rotVel = deltheta_l*Kp_angle_l_real;
            else rotVel = deltheta_l*Kp_angle_l_real + D_theta*Kd_angle_l_real;
        }
        rotVel = fmin(rotVel, linewmax);
        rotVel = fmax(rotVel, -linewmax);
        deltheta_l_0 = deltheta_l;

        // rotVel = trackLine_AngController.control(deltheta_l, 0);
    }
    
    // calculate vy compensate
    CGeoLine targetline_l(contact_l,target_angle_l);

    // add predict compensation in pid: predict my future pos
    bool USE_FUTURE_PREDICT = false;
    double future_t = 10*delt; // 5ms
    CVector delta_x = me.RawVel() * future_t;
    CGeoPoint me_future_pos = me.RawPos() + delta_x;
    CGeoPoint me_future_pro_l = targetline_l.projection(me_future_pos);

    // static CGeoPoint lastPos[PARAM::ROBOTNUM];
    // static bool _init = true;
    // if(_init){
    //         for(int j = 0; j < PARAM::ROBOTNUM; j++){
    //             lastPos[j] = CGeoPoint(0,0);
    //         }
    //     _init = false;
    // }
    // CVector realVel = (me.Pos() - lastPos[vecNum])*PARAM::Vision::FRAME_RATE;
    CVector realVel = me.RawVel();

    CGeoPoint mepro_l = targetline_l.projection(me.RawPos());
    CVector vn1_vec = mepro_l-me.RawPos();  //y方向误差
    vnmax = 1500;   //y方向pid速度限制
    // 分情况选择pid参数、速度限制
    bool isnearpos = me.Pos().dist(contact_l) < 1000 ? true : false;
    bool largedirdiff = ((fabs(Utils::Normalize(me.Dir()-angle_l))>0.6||me.Pos().dist(mepro_l)>500||fabs(realVel*Utils::Polar2Vector(1,angle_l+PARAM::Math::PI/2))>500) &&me.Pos().dist(contact_l) > 1000) ? true : false;
    bool farline = (me.Pos().dist(mepro_l) > 500&&me.Pos().dist(contact_l) > 1000) ? true : false;
        
    if(use_expert_pid){
        if(fabs(me.Pos().dist(mepro_l))/fabs(contact_l.dist(mepro_l)) > tan(20.0/180.0*PARAM::Math::PI)) farline = true;

        if(isnearpos /*&& fabs(Utils::Normalize(me.Dir()-angle_l))<0.1*/ && me.Pos().dist(mepro_l) < 10)vnmax = nearline_vnmax;    //nearpos
        else if(isnearpos /*&& me.Pos().dist(mepro_l) > 10*/)vnmax = nearline_dirdiff_vnmax;
        else if(farline) vnmax = farline_vnmax;                                                 //farline
        else if(largedirdiff) vnmax = nearline_largedirdiff_vnmax;                              //not that far
        else if(fabs(Utils::Normalize(me.Dir()-angle_l))>0.1||me.Pos().dist(mepro_l)>50&&fabs(realVel*Utils::Polar2Vector(1,angle_l+PARAM::Math::PI/2))<500)vnmax = nearline_dist_vnmax;    //nearline
        else if(fabs(Utils::Normalize(me.Dir()-angle_l))>0.1||me.Pos().dist(mepro_l)>10)vnmax = nearline_dirdiff_vnmax;
        else vnmax = nearline_vnmax;

        if(farline){                                //far away
            Kp_dist_l_real = Kp_farline;
            Kd_dist_l_real = Kd_farline;
        }
        else if(largedirdiff){                      //not that far
            Kp_dist_l_real = Kp_largedirdiff;
            Kd_dist_l_real = Kd_largedirdiff;
        }
        else if(me.Pos().dist(mepro_l) > 10 || fabs(Utils::Normalize(me.Dir()-angle_l))>0.6){       //near
            Kp_dist_l_real = Kp_nearline;
            Kd_dist_l_real = Kd_nearline;
        }else{                                      //really near
            Kp_dist_l_real = Kp_largedirdiff;
            Kd_dist_l_real = Kd_largedirdiff;
        }
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,3000),QString("ldirdiff: %1 %2 %3 %4 %5").arg(largedirdiff).arg(fabs(Utils::Normalize(me.Dir()-angle_l))>0.6).arg(me.Pos().dist(mepro_l)>500).arg(fabs(realVel*Utils::Polar2Vector(1,angle_l+PARAM::Math::PI/2))>500).arg(me.Pos().dist(contact_l) > 1000).toLatin1());
    }
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,2500),QString("vnmax: %1").arg(vnmax).toLatin1());
    
    if(USE_FUTURE_PREDICT) {
        mepro_l = me_future_pro_l;
        vn1_vec = mepro_l - me_future_pos;
        GDebugEngine::Instance()->gui_debug_x(me_future_pos, COLOR_GREEN);
    }

    CVector D_vn;

    // vn0_vec = vn1_vec*vn0_vec > 0 ? Utils::Polar2Vector(vn0_vec.mod(),vn1_vec.dir()) : Utils::Polar2Vector(vn0_vec.mod(),-vn1_vec.dir());   //防止target angle变化过大导致vn不垂直于line
    // D_vn = vn1_vec - vn0_vec;
    // if (vn0_vec.mod() < 1e-4) D_vn = CVector(0,0);

    D_vn = Utils::Polar2Vector(me.RawVel() * Utils::Polar2Vector(1,angle_l-PARAM::Math::PI/2) / 70.0 , angle_l+PARAM::Math::PI/2);  //微分先行，使用y方向速度作为微分项


    CVector vn_vec;
    if(isSim) {
        vn_vec = vn1_vec*Kp_dist_l_sim + D_vn*Kd_dist_l_sim;
    }
    else {
        // if close to target, ban kd
        bool BAN_KD = false;
        if(me.Pos().dist(contact_l) < 200 && BAN_KD) vn_vec = vn1_vec*Kp_dist_l_real;
        else vn_vec = vn1_vec*Kp_dist_l_real + D_vn*Kd_dist_l_real;

        // integral term to eliminate steady-state error
        
        trackLineYIntegral = trackLineYIntegral + vn1_vec * Ki_dist_l_real * delt;
        // anti-windup: clamp integral magnitude
        double integralMax = 500;
        if (trackLineYIntegral.mod() > integralMax)
            trackLineYIntegral = trackLineYIntegral.unit() * integralMax;
        vn_vec = vn_vec + trackLineYIntegral;
    }
    // CVector vn_vec = trackCircle_DistController.control(vn1_vec, CVector(0,0));

    // if((vn_vec-last_vn).mod() > TRACKLINE_ACC*delt && vn1_vec.mod() < 300){
    //     vn_vec = last_vn + (vn_vec-last_vn).unit()*TRACKLINE_ACC*delt;
    // }

    vn0_vec = vn1_vec;
    last_vn = vn_vec;

    //calculate vx
    double  vel_factor = (fabs(v_closetarget) > 1e-8 ? 2 : 1.3);; //vel_factor used to be 2.8
    // a_factor = 2.5;
    double aw_real, time_acc, time_dec, time_flat, time_all;
    time_acc = 0;
    time_dec = 0;
    time_flat = 0;
    time_all = 0;
    double reverse = 0; //是否已经冲过目标点，需要后退
    if (fabs((contact_l - mepro_l).theta(Utils::Polar2Vector(1, target_angle_l))) > PARAM::Math::PI/2) reverse = PARAM::Math::PI;

    // compute_motion_1d(-me.RawPos().dist(contact_l)*fabs(cos(theta_me2target)), me.RawVel()*target_dir.rotate(reverse).unit(), Utils::Polar2Vector(v_closetarget,me.RawDir())*target_dir.rotate(reverse).unit(), 4000/*TRACKLINE_ACC*/, 4000/*tracklineDec*/, vmax, a_factor, vel_factor, aw_real, time_all, time_acc, time_dec, time_flat, MOVE_X);
    compute_motion_1d(-me.Pos().dist(contact_l)*fabs(cos(theta_me2target)), me.Vel()*target_dir.rotate(reverse).unit(), v_closetarget, TRACKLINE_ACC, tracklineDec, vmax, a_factor, a_factor, vel_factor, aw_real, time_all, time_acc, time_dec, time_flat, MOVE_X);
    
    // used to be debug information
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-0),QString("traj_time_acc: %1 dec: %2 flat: %3 traj_time: %4").arg(time_acc).arg(time_dec).arg(time_flat).arg(time_all).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-200),QString("dist: %1 v0: %2 v1: %3").arg(-me.RawPos().dist(contact_l)*fabs(cos(theta_me2target))).arg(me.Vel()*target_dir.rotate(reverse).unit()).arg( v_closetarget).toLatin1());
            
    double v_alongline;

    // control strategy: if pid in y and rot direction haven't converge, then lower the speed in x direction
    double rot_decay_limit = PARAM::Math::PI/16;
    double y_decay_limit = 30;
    double decay_rot = fmax(0, fabs(deltheta_l)-rot_decay_limit);
    double rot_decay_factor = fmax(fmin(1.0, ((M_PI/2)-fabs(Utils::Normalize(decay_rot)))/(M_PI/2)), 0.0);
    double decay_y = fmax(0,vn1_vec.mod() - y_decay_limit);
    double y_decay_factor = fmax(fmin(1.0, fabs(200-decay_y)/200), 0.3);

    // if is closer to the target, then enhance the effect of factor
    double to_target_dist = mepro_l.dist(pVision->ball().Pos());
    double dist_factor = fmin(1.0, fmax(to_target_dist-PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER,0.0) / 500);
    rot_decay_factor = (1-dist_factor) * rot_decay_factor + dist_factor;
    y_decay_factor = (1-dist_factor) * y_decay_factor + dist_factor;
    
    
    // v_alongline = (me.Vel()*target_dir.rotate(reverse).unit()+aw_real*delt) * rot_decay_factor * y_decay_factor;
    v_alongline = (me.Vel()*target_dir.rotate(reverse).unit()+aw_real*delt);
    if(task().player.FORCE_ACC && !farline && !largedirdiff){
        double dvel = task().player.force_acc * delt;
        if(fabs(reverse)>1e-2) v_alongline = std::clamp(me.Vel()*target_dir.rotate(reverse).unit() + dvel, -vmax, 0.0);
        else v_alongline = std::clamp(me.Vel()*target_dir.rotate(reverse).unit() + dvel, 0.0, vmax);
    }
    // v_alongline = 3000;
    // if(me.Pos().dist(contact_l) < 40 && realVel*Utils::Polar2Vector(1,angle_l)>1000) v_alongline = 0;

    // used to be debug information
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,2100),QString("realVelY: %1").arg(fabs(realVel*Utils::Polar2Vector(1,angle_l+PARAM::Math::PI/2))/*me.Vel()*target_dir.unit()*/).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,2300),QString("reverse: %1").arg(reverse).toLatin1());
    double vel_comp = globalImu && use_imu[vecNum] ? 0 : rotVel * delt;
    CVector v_alongline_vec = Utils::Polar2Vector(v_alongline, target_angle_l + reverse);

    // used to be debug information
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,1900),QString("alongVel: %1, %2").arg(v_alongline_vec.x()).arg(v_alongline_vec.y()).toLatin1());
    CVector v_along_local_vec = v_alongline_vec.rotate(-(me.Dir()+vel_comp));
    v_along_local_vec = v_alongline_vec;    // 全局坐标系下
    
    CVector vn = vn_vec;    // only for dubug

    // vn_vec = vn_vec.rotate(-(me.Dir()+rotVel * delt));
    // vn_vec = vn_vec.rotate(-me.Dir());  //use imu

    
    


    // compose nextSpeed
    // vn_vec = CVector(0,0);
    nextSpeed = v_along_local_vec + vn_vec; // 全局坐标系下
    
    if(velDebug){
        // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,-500),QString("nSx:%1 v:%2").arg(nextSpeed.x()).arg(v_alongline_vec.x()).toLatin1(),COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + v_along_local_vec, COLOR_GREEN);  //沿目标线方向（x方向）的速度
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + vn_vec, COLOR_GREEN);
    }
    nextSpeed = nextSpeed.rotate(-me.Dir());    // 局部坐标系下
    //temp
    if(velDebug){
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(nextSpeed.x(),me.Dir()), COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(nextSpeed.y(),me.Dir()+PARAM::Math::PI/2), COLOR_GREEN);
    }

    // if (nextSpeed.y() > vnmax){
    //     double vn_remain = vnmax;// - v_along_local_vec.y();
    //     if (vn_remain < 0 ) nextSpeed = v_along_local_vec.rotate(-me.Dir());
    //     // 按比例缩放vn_vec
    //     else{
    //         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,1500),QString("beforevnvec: %1").arg(vn_vec.mod()).toLatin1());
    //         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,1300),QString("vnremain: %1").arg(vn_remain).toLatin1());
    //         if(vn_vec.mod()>1e-9)vn_vec = vn_remain/(vn_vec.mod()) * vn_vec;
    //         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,1700),QString("vnvec: %1").arg(vn_vec.mod()).toLatin1());
    //         nextSpeed = v_along_local_vec + vn_vec;
    //         nextSpeed = nextSpeed.rotate(-me.Dir());
    //     }
        

    //     // nextSpeed = vnmax/nextSpeed.y() * nextSpeed;



    //     // nextSpeed.setVector(nextSpeed.x(), vnmax);
    // }
    // else if (nextSpeed.y() < -vnmax){
    //     double vn_remain = -vnmax;// - v_along_local_vec.y();
    //     if (vn_remain > 0 ) nextSpeed = v_along_local_vec.rotate(-me.Dir());
    //     else{
    //         // 按比例缩放vn_vec
    //         if(vn_vec.mod()>1e-9)vn_vec = vn_remain/(-vn_vec.mod()) * vn_vec;
    //         nextSpeed = v_along_local_vec + vn_vec;
    //         nextSpeed = nextSpeed.rotate(-me.Dir());
    //     }
        
    //     // nextSpeed = -vnmax/nextSpeed.y() * nextSpeed;




    //     // nextSpeed.setVector(nextSpeed.x(), -vnmax);
    // }
    // if(me.Pos().dist(contact_l) < 600){
    //     CVector vn_vec_new = (vn_vec.mod())>nearline_dirdiff_vnmax ? nearline_dirdiff_vnmax/(vn_vec.mod()) * vn_vec;
    //     if(vn_vec_new*vn_vec < 0){
    //         vn_vec_new = vn_vec_new.rotate(PARAM::Math::PI);
    //     }
    //     vn_vec = vn_vec_new;
    // }

    // 对vn_vec限幅
    CVector vn_vec_new = (vn_vec.mod())>vnmax ? vnmax/(vn_vec.mod()) * vn_vec : vn_vec;
    if(vn_vec_new*vn_vec < 0){
        vn_vec_new = vn_vec_new.rotate(PARAM::Math::PI);
    }
    vn_vec = vn_vec_new;
    nextSpeed = v_along_local_vec + vn_vec;
    nextSpeed = nextSpeed.rotate(-me.Dir());

    // acceleration feedforward: X direction along line (from compute_motion_1d)
    CVector accAlongLineGlobal = Utils::Polar2Vector(aw_real, target_angle_l + reverse);
    nextAccLocal = accAlongLineGlobal.rotate(-me.Dir());

    if(velDebug){
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + nextSpeed, COLOR_RED);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(nextSpeed.x(),me.Dir()), COLOR_RED);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + Utils::Polar2Vector(nextSpeed.y(),me.Dir()+PARAM::Math::PI/2), COLOR_RED);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + nextSpeed.rotate(me.Dir()), COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,-300),QString("nSx:%1 v:%2").arg(nextSpeed.rotate(me.Dir()).x()).arg(v_alongline_vec.x()).toLatin1());
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + v_alongline_vec, COLOR_RED);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + vn, COLOR_RED);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + realVel, COLOR_PURPLE);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + pVision->ourPlayer(vecNum).RawVel(), COLOR_CYAN);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + me.Vel(), COLOR_PURPLE);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + nextSpeed.rotate(me.Dir()), COLOR_BLUE);
        // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + v_along_local_vec, COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos() + vn_vec, COLOR_YELLOW);    // 沿y方向的速度
    }
    // lastPos[vecNum] = me.Pos();
    if (show_CircleMotionV2_plot)
    {
        GDebugEngine::Instance()->gui_debug_line(mepro_l, contact_l, 6);
        GDebugEngine::Instance()->gui_debug_msg(mepro_l + CVector(100, 100),"Target_Line_l");
        GDebugEngine::Instance()->gui_debug_msg(contact_l + CVector(100, 100),"contact_l");
        GDebugEngine::Instance()->gui_debug_x(mepro_l, 2);
    }
    if (show_CircleMotionV2_state)
    {
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2800),"Track Line!!!");
    }
    if (show_CircleMotionV2_msg)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-1800),QString("nextSpeed:%1 %2").arg(nextSpeed.x()).arg(nextSpeed.y()).toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-1600),QString("v_along_local_vec:%1 %2 %3 %4 %5 %6").arg(v_along_local_vec.x()).arg(v_along_local_vec.y()).arg(me.Vel()*target_dir.unit()).arg(aw_real*delt).arg(me.Vel().mod()).arg(me.RawVel().mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-1400),QString("aw_real:%1").arg(aw_real).toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-2000),QString("decay_factor:%1 %2").arg(rot_decay_factor).arg(y_decay_factor).toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-2200),QString("cs:%1 %2 %3").arg(decay_rot).arg(decay_y).arg(dist_factor).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-2400),QString("vn:%1 vn1:%2 dvn:%3").arg(vn_vec.mod()).arg(vn1_vec.y()).arg(D_vn.y()).toLatin1());


        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2800),QString("contact.x: %1").arg(contact_l.x()).toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2600),QString("contact.y: %1").arg(contact_l.y()).toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2400),QString("target_angle_l: %1").arg(target_angle_l).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2200),QString("deltheta_l: %1").arg(deltheta_l).toLatin1());
    }

    bool writeFile = false;
    if(writeFile){
        if(isSim){
            std::ofstream outFile("trackLine_vel_sim", std::ios::out | std::ios::app); 
            QDateTime UTC(QDateTime::currentDateTimeUtc());
            long long int nowTime = UTC.toMSecsSinceEpoch();
            CVector lastCom = VisionModule::Instance()->previousLocalCommand(task().executor,1).rotate(pVision->ourPlayer(pVision->getCycle()-1,vecNum).RawDir());
            CVector realVel = pVision->ourPlayer(vecNum).RawVel();
            double comX = lastCom*target_dir.unit();
            double realX = realVel*target_dir.unit();
            outFile << nowTime << std::endl;
            outFile << comX << " " << realX << std::endl;
            double comY = lastCom*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            double realY = realVel*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            outFile << comY << " " << realY << std::endl;
            double comw = VisionModule::Instance()->previousRotCommand(task().executor,1);
            double realw = pVision->ourPlayer(vecNum).RawRotVel();
            outFile << comw << " " << realw << std::endl;
            CVector dist = contact_l - me.RawPos();
            double distX = dist*target_dir.unit();
            double distY = dist*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            double distW = Utils::Normalize(target_angle_l - me.Dir());
            outFile << distX << " " << distY << " " << distW << std::endl;
            outFile.close();
        }else{
            std::ofstream outFile("trackLine_vel_real", std::ios::out | std::ios::app);
            QDateTime UTC(QDateTime::currentDateTimeUtc());
            long long int nowTime = UTC.toMSecsSinceEpoch();
            CVector lastCom = VisionModule::Instance()->previousLocalCommand(task().executor,1).rotate(pVision->ourPlayer(pVision->getCycle()-1,vecNum).RawDir());
            CVector realVel = pVision->ourPlayer(vecNum).RawVel();
            double comX = lastCom*target_dir.unit();
            double realX = realVel*target_dir.unit();
            outFile << nowTime << std::endl;
            outFile << comX << " " << realX << std::endl;
            double comY = lastCom*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            double realY = realVel*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            outFile << comY << " " << realY << std::endl;
            double comw = VisionModule::Instance()->previousRotCommand(task().executor,1);
            double realw = pVision->ourPlayer(vecNum).RawRotVel();
            outFile << comw << " " << realw << std::endl;
            CVector dist = contact_l - me.RawPos();
            double distX = dist*target_dir.unit();
            double distY = dist*Utils::Polar2Vector(1, target_angle_l + PARAM::Math::PI/2);
            double distW = Utils::Normalize(target_angle_l - me.Dir());
            outFile << distX << " " << distY << " " << distW << std::endl;
            outFile.close();
        }
    }
}

/**
 * @brief 执行后卫快速过禁区角点任务. 如果不用走弧线, 则直接调用GotoPosition任务. 否则走弧线. 
 * @return true: 算出nextSpeed, 走弧线; false: 指示外层代码直接调用GotoPosition任务
 */
// bool CCircleMotionV2::backshift(
//     const CGeoPoint& target_pos, 
//     const double target_dir,
//     const bool use_dir_pid, 
//     const CVisionModule* pVision
// ){
//     // 获取机器人信息
//     const int robotid = task().executor;
//     const PlayerVisionT& me = pVision->ourPlayer(robotid);
//     const CGeoPoint me_pos = me.Pos();
//     const double me_dir = me.Dir();
    
//     // 1. 规划弧形轨迹
//     // 1.1 禁区角点
//     const CGeoPoint penaltyAreaCorner = CGeoPoint(
//         -PARAM::Field::PITCH_LENGTH / 2 + PARAM::Field::PENALTY_AREA_DEPTH + PARAM::Vehicle::V2::PLAYER_SIZE * halfsqrt2,
//         (PARAM::Field::PENALTY_AREA_WIDTH / 2 + PARAM::Vehicle::V2::PLAYER_SIZE * halfsqrt2) * std::copysign(1, fabs(target_pos.y()) > fabs(me_pos.y()) ? target_pos.y() : me_pos.y())
//     );
//     // 1.2. 求解圆心
//     CGeoPoint center = Utils::calcCircleCenter(
//         me_pos, 
//         penaltyAreaCorner,
//         target_pos
//     );
//     if (
//         center.dist(Utils::INVALID_POINT) < 1   // 三点共线, 无法规划弧形轨迹
//         // or
//         // not Utils::InBetween(
//         //     penaltyAreaCorner - center, 
//         //     me_pos - center, 
//         //     target_pos - center
//         // )   // 已经跨越禁区角点
//         or
//         (me_pos.x() > PENALTY_X and target_pos.x() > PENALTY_X)   // 机器人和目标点都在禁区右侧
//         or
//         (me_pos.x() < PENALTY_X and target_pos.x() < PENALTY_X and fabs(me_pos.y()) > PENALTY_Y and fabs(target_pos.y()) > PENALTY_Y)   // 机器人和目标点都在禁区左侧
//         or
//         (not Utils::InOurPenaltyAreaStrict(center, 0))   // 圆心不在我方禁区
//         or
//         (target_pos.dist(penaltyAreaCorner) < PARAM::Vehicle::V2::PLAYER_SIZE * halfsqrt2)   // 目标点距离禁区角点太近, 是另一种奇异情况 
//     ) {
//         // 改成直冲
//         GDebugEngine::Instance()->gui_debug_msg(me_pos, "Back: Goto");
        
//         TaskT newTask(task());
//         newTask.player.pos = target_pos;
//         newTask.player.angle = target_dir;
//         newTask.player.flag = task().player.flag;
//         newTask.player.vel = task().player.vel;
//         if(use_dir_pid) newTask.player.flag |= PlayerStatus::USE_DIR;
//         setSubTask(TaskFactoryV2::Instance()->GotoPosition(newTask)); 
        
//         return false;
//     }
//     // 1.3. 确定机器人是否处于接近角点的"奇异"位置
//     if (me_pos.dist(penaltyAreaCorner) < PARAM::Vehicle::V2::PLAYER_SIZE * 3) {
//         center = center_history + Utils::Polar2Vector(10, (center - center_history).dir()); // 如果是, 则使用上一次的圆心的加权混合, 防止轨迹突变
//     }
//     else {
//         center_history = center;
//     }
//     const double radius = me_pos.dist(center);
//     // 1.4. 特判
//     // if (
//     //     center.x() + radius > -PARAM::Field::PITCH_LENGTH / 2 + PARAM::Field::PENALTY_AREA_DEPTH + 1400 // 如果圆轨迹的最右点太右了, 就放弃
//     // ) {
//     //     GDebugEngine::Instance()->gui_debug_msg(me_pos, "Back: SmartGoto");
        
//     //     TaskT newTask(task());
//     //     newTask.player.pos = target_pos;
//     //     newTask.player.angle = target_dir;
//     //     newTask.player.flag = task().player.flag;
//     //     newTask.player.vel = task().player.vel;
//     //     if(use_dir_pid) newTask.player.flag |= PlayerStatus::USE_DIR;
//     //     setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(newTask)); 
        
//     //     return false;
//     // }
    
//     // 2. 规划切向速度
//     CVector me2center = center - me_pos;
//     CGeoPoint expected_me_pos = center + Utils::Polar2Vector(radius, me2center.dir() + PARAM::Math::PI);
//     bool isSlow = WorldModel::Instance()->CurrentRefereeMsg() == "GameStop";
//     const double tangential_vmax = isSlow ? 1400 : vmax;
//     CVector expected_me_pos_vec = expected_me_pos - center;
//     CVector target_vec = target_pos - center;
//     double angle_dist = Utils::Normalize(target_vec.dir()) - Utils::Normalize(expected_me_pos_vec.dir());
//     double tangential_dist = radius * angle_dist;

//     double acc, time_all, time_acc, time_dec, time_flat;
//     double acc_factor = isSim ? 1.0 : 0.6;  // 上面AroundTurnV2抄的, tunnable
//     double raw_vel_factor = 0.4;    // 上面AroundTurnV2抄的, tunnable
//     CVector meVelNow = raw_vel_factor * me.RawVel() + (1-raw_vel_factor) * me.Vel();
//     double curr_vel_tangential = meVelNow * Utils::Polar2Vector(1, me2center.dir() + PARAM::Math::PI / 2);
//     if (fabs(curr_vel_tangential) < 1.0) curr_vel_tangential = 0.0;
//     if(AkiyamaDebug) {
//         GDebugEngine::Instance()->gui_debug_msg(me_pos + CVector(80, 380), QString("angle_dist: %1").arg(angle_dist).toLatin1());
//     }
//     compute_motion_1d(
//         tangential_dist, 
//         curr_vel_tangential, 
//         0, 
//         12000, 
//         8000, 
//         tangential_vmax, 
//         acc_factor, 
//         acc_factor,
//         1.0, 
//         acc, 
//         time_all, 
//         time_acc, 
//         time_dec, 
//         time_flat, 
//         MOVE_X
//     ); // vel factor 1.0 4000 4000
//     double next_vel_tangential = curr_vel_tangential + acc * delt;
//     next_vel_tangential *= std::clamp(fabs(angle_dist) / (PARAM::Math::PI / 10), 0.2, 1.0); // TODO: explain why this
//     next_vel_tangential = std::clamp(next_vel_tangential, -tangential_vmax, tangential_vmax);

//     // 3. 规划角速度
//     // double angle_comp = fabs(angle_dist) > M_PI / 2 ? M_PI - fabs(angle_dist) : fabs(angle_dist);
//     // double predict_t_step = delt * 10 * std::clamp(fabs(angle_comp) / (PARAM::Math::PI / 10), 0.1, 1.0); // 10s
//     // double me_future_angle_comp = (curr_vel_tangential * predict_t_step + 0.5 * acc * predict_t_step * predict_t_step) / radius;
//     // CGeoPoint me_future_pos = center + Utils::Polar2Vector(radius, me2center.dir() + PARAM::Math::PI - me_future_angle_comp);   // TODO: why -me_future_angle_comp rather than +?
//     // double next_theta = (center - me_future_pos).dir();
//     double next_theta = target_dir;
//     CVector next_dir_vec = Utils::Polar2Vector(1, next_theta);  

//     if(globalImu && use_imu[robotid] && !isSim) {
//         imu_flag = true;
//         rotVel = Utils::Normalize(next_theta + pVision->ourPlayer(robotid).ImuDirBias());
//     }
//     else {
//         imu_flag = false;
//         double deltheta = next_dir_vec.theta(Utils::Polar2Vector(1, me_dir));
//         double D_theta = deltheta - deltheta_l_0;
//         // if (fabs(deltheta) < 1e-4) D_theta = 0;
//         if (isSim) rotVel = deltheta * Kp_angle_c_sim + D_theta * kd_angle_c_sim;
//         else rotVel = deltheta * Kp_angle_c_real + D_theta * kd_angle_c_real;
//         rotVel = std::clamp(rotVel, -wmax, wmax);
//         deltheta_l_0 = deltheta;
//     }

//     // 4. 规划径向速度
//     // CVector dist_target_vec = center - expected_me_pos;
//     // CVector dist_err_vec = me2center - dist_target_vec;
//     // CVector dist_err_vec_dot = dist_err_vec - dist_err_vec_0;
//     // dist_err_vec_0 = dist_err_vec;
//     // if(dist_err_vec_0.mod() < 1e-4) dist_err_vec_dot = CVector(0,0);
//     // CVector next_vel_radial = isSim ? dist_err_vec * Kp_dist_c_sim + dist_err_vec_dot * kd_dist_c_sim : dist_err_vec * Kp_dist_c_real + dist_err_vec_dot * kd_dist_c_real;
//     // if (next_vel_radial.mod() >= vnmax) next_vel_radial = next_vel_radial.unit() * vnmax;
//     // next_vel_radial = next_vel_radial.rotate(me_dir + rotVel * delt);
//     CVector next_vel_radial = Utils::Polar2Vector(0, me2center.dir());  // TODO: 径向真的不需要速度吗?

//     // 5. 转换坐标系到世界坐标系再到机器人坐标系, 生成下一步速度
//     GDebugEngine::Instance()->gui_debug_arc(
//         center, 
//         radius, 
//         Utils::Rad2Deg((me_pos - center).dir()), 
//         Utils::Rad2Deg(angle_dist), 
//         COLOR_WHITE
//     );  // 期待的轨迹圆弧
//     GDebugEngine::Instance()->gui_debug_x(center, COLOR_WHITE);  // 圆心
//     GDebugEngine::Instance()->gui_debug_line(center, me_pos, COLOR_WHITE);  // 机器人到圆心
//     GDebugEngine::Instance()->gui_debug_x(target_pos, COLOR_WHITE);  // 目标点
//     if(AkiyamaDebug) {
//         const double vec_exaggerate_factor = 1;
//         GDebugEngine::Instance()->gui_debug_line(
//             me_pos, 
//             me_pos + vec_exaggerate_factor * Utils::Polar2Vector(next_vel_tangential, (me2center.dir() + PARAM::Math::PI / 2)), 
//             COLOR_GREEN
//         );  // 切向速度
//         GDebugEngine::Instance()->gui_debug_msg(me_pos + CVector(80, 280), QString("Acc: %1").arg(acc).toLatin1());
//         GDebugEngine::Instance()->gui_debug_msg(me_pos + CVector(80, 180), QString("Tangential vel: %1").arg(next_vel_tangential).toLatin1());
//         GDebugEngine::Instance()->gui_debug_line(
//             me_pos, 
//             me_pos + vec_exaggerate_factor * next_vel_radial, 
//             COLOR_RED
//         );  // 径向速度
//         GDebugEngine::Instance()->gui_debug_msg(me_pos + CVector(80, 80), QString("Radial vel: %1").arg(next_vel_radial.mod()).toLatin1());
//     }

//     double tangent_direction = (me_pos - center).dir() - PARAM::Math::PI / 2;   // 切线方向(在世界坐标系下)
//     CVector temp_next_speed = Utils::Polar2Vector(next_vel_tangential, tangent_direction) + next_vel_radial;    // 世界坐标系下的速度
//     temp_next_speed = temp_next_speed.rotate(-me_dir);  // 世界坐标系转机器人坐标系

//     // 6. 下发速度指令
//     CVector error = temp_next_speed.rotate(me_dir) - me.Vel();  // 世界坐标系
//     double amax = 4000;
//     if (error.mod() > amax * delt) // 防止加速度过大翻车
//     {
//         nextSpeed = (me.Vel() + error.unit() * amax * delt).rotate(-me_dir);    // 转回机器人坐标系
//         if (AkiyamaDebug) {
//             GDebugEngine::Instance()->gui_debug_msg(
//                 me_pos + CVector(80, 480), 
//                 QString("error: %1, speed modify: %2").arg(error.mod()).arg((error.unit() * amax * delt).mod()).toLatin1(), 
//                 COLOR_YELLOW
//             );
//         }
//     }
//     else {
//         nextSpeed = temp_next_speed;
//     }
//     if (AkiyamaDebug) {
//         GDebugEngine::Instance()->gui_debug_line(
//             me_pos, 
//             me_pos + me.Vel(), 
//             COLOR_PURPLE
//         );   // 实际速度
//         GDebugEngine::Instance()->gui_debug_line(
//             me_pos, 
//             me_pos + nextSpeed.rotate(me_dir), 
//             COLOR_YELLOW
//         );   // 期望速度
//     }
//     return true;
// }

// // 判断点是否在边线门线上
// bool isCloseSide(CGeoPoint pos)//added by lhc 2024.03.29
// {
//     if (abs(abs(pos.x()) - PARAM::Field::PITCH_LENGTH / 2) < 100 || abs(abs(pos.y()) - PARAM::Field::PITCH_WIDTH / 2) < 100) {
//         return true;
//     }
//     return false;
// }