#include <algorithm>
#include "CommandFactory.h"
#include "SmoothGoto.h"
#include "parammanager.h"
#include "GDebugEngine.h"
#include "VisionModule.h"
#include "quadrotorTraj.h"
#include "KickStatus.h"
#include "utils.h"
#include "Factory.h"
#include "fmt/core.h"
#include "kickregulation.h"
CSmoothGoto::CSmoothGoto(){
    ZSS::ZParamManager::instance()->loadParam(MAX_VEL,"CSmoothGoto/MaxSpeed",3200);
    ZSS::ZParamManager::instance()->loadParam(MAX_ACC,"CSmoothGoto/MaxAcc",4600);
    ZSS::ZParamManager::instance()->loadParam(DEBUG,"CSmoothGoto/Debug",false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_VEL_RATIO,"CSmoothGoto/DebugVelRatio",0.1);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_ACC_RATIO,"CSmoothGoto/DebugAccRatio",0.1);
    ZSS::ZParamManager::instance()->loadParam(DELTA_T,"CSmoothGoto/DeltaT",1/73.0);
    ZSS::ZParamManager::instance()->loadParam(CONVERT_RATIO,"CSmoothGoto/ConvertRatio",1000.0);
    bool isSimulation;
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
    if(isSimulation)
        ZSS::ZParamManager::instance()->loadParam(BALL_FRICTION, "AlertParam/Friction4Sim", 1520.0);
    else
        ZSS::ZParamManager::instance()->loadParam(BALL_FRICTION, "AlertParam/Friction4Real", 800.0);
    BALL_DEC = BALL_FRICTION / 2.0;

    double angle_p,angle_i,angle_d,MAX_ROT_SPEED;
    ZSS::ZParamManager::instance()->loadParam(angle_p, "CSmoothGoto/ANGLE_PID_P", 2);//5
    ZSS::ZParamManager::instance()->loadParam(angle_i, "CSmoothGoto/ANGLE_PID_I", 0.05);//0.05
    ZSS::ZParamManager::instance()->loadParam(angle_d, "CSmoothGoto/ANGLE_PID_D", 11);//8
    ZSS::ZParamManager::instance()->loadParam(MAX_ROT_SPEED, "CSmoothGoto/ANGLE_MAX_SPEED", 2);

    rotate_pid_controller.set_param(angle_p,angle_i,angle_d,-MAX_ROT_SPEED,MAX_ROT_SPEED);

    ZSS::ZParamManager::instance()->loadParam(PRECISION, "CSmoothGoto/PRECISION", 7);
//    ZSS::ZParamManager::instance()->loadParam(USE_ZGET_DEGREE_MAX, "CSmoothGoto/USE_ZGET_DEGREE_BUFFER_MAX", 120);
//    ZSS::ZParamManager::instance()->loadParam(USE_ZGET_DEGREE_MIN, "CSmoothGoto/USE_ZGET_DEGREE_BUFFER_MIN", 100);
}
/*
 * ds > 0
 * tb 球减速到0的时间
 * @1. vb < v0
 *      s0 t0 直接减速到vt
 *      s1 t1 加速到vmax再减速到vt
 * @2. vb > v0
 *      s1 t1 加速到vmax再减速到vt
 */
double chase_1d(double v_robot,double v_ball,double dist,double max_acc,double max_vel,double BALL_DEC,double& acc_time,double& dec_time,double& const_time, double& over_dec){
    const double dec_ratio = 0.87;
    double tb = v_ball/BALL_DEC;
    double t0 = (v_robot-v_ball)/(dec_ratio*max_acc - BALL_DEC);
    // special case for robot can not chase to dist before ball stop;
//    if(t0 > tb){
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,130),fmt::format("SG000,{:.2f},{:.2f}",tb,t0).c_str());
//        v_ball = 0;
//        BALL_DEC = 0;
//        tb = 0;
//        t0 = v_robot/(dec_ratio*max_acc);
//    }

    over_dec = max_acc;
    if(t0 > 0){
        double s0 = (v_robot - v_ball)*t0/2.0;
        double v0 = v_robot-v_ball;
        if(dist <= s0 || dist == 0){
            over_dec = v0*v0/(2*dist+1e-4)+std::clamp((v_ball-100.0)/300.0,0.0,1.0)*BALL_DEC;
            acc_time = 0;
            dec_time = 2*dist/v0;
            const_time = 0;
            double final_vel = v_robot-dec_time*over_dec;
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,0),fmt::format("c11,{:.2f},{:.2f},{:.2f},{:.2f}",dec_time*(v_robot+final_vel)/2,final_vel,dist,over_dec).c_str());
            return dec_time*(v_robot+final_vel)/2;
        }
    }
    double t1_1 = (max_vel - v_robot)/max_acc;
    double t1_2 = (2*max_vel - v_ball - v_robot)/(dec_ratio*max_acc - BALL_DEC);
    double s1_1 = (v_robot - v_ball)*t1_1+(max_acc+BALL_DEC)*t1_1*t1_1/2.0;
    double s1_2 = (max_vel - v_ball + t1_1*BALL_DEC)*(t1_2 - t1_1)+(BALL_DEC - dec_ratio*max_acc)*(t1_2 - t1_1)*(t1_2 - t1_1)/2.0;
    double s1 = s1_1 + s1_2;
    if(dist < s1){
        double v_start = v_robot - v_ball;
        double a1 = max_acc+BALL_DEC;
        double a2 = BALL_DEC - dec_ratio*max_acc;
        double v_max = std::sqrt((2*a1*a2*dist + a2*v_start*v_start)/(a2-a1));
        acc_time = (v_max-v_start)/a1;
        dec_time = -v_max/a2;
        const_time = 0;
        double v_real_start = v_robot;
        double v_real_end = v_ball - BALL_DEC*dec_time;
        if(v_real_end < 0){
            dec_time = v_ball/BALL_DEC;
            v_real_end = 0;
        }
        double total_time = dec_time + acc_time;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,0),fmt::format("c22,{:.2f}",dist + v_ball*total_time - BALL_DEC*total_time*total_time/2.0).c_str());
        return dist + v_ball*total_time - BALL_DEC*total_time*total_time/2.0;
    }else{
        acc_time = t1_1;
        dec_time = t1_2;
        const_time = (dist - s1)/max_vel;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,0),fmt::format("c22,{:.2f}",max_vel*const_time+acc_time*(v_robot+max_vel)/2+dec_time*max_vel-max_acc*dec_time*dec_time/2).c_str());
        return max_vel*const_time+acc_time*(v_robot+max_vel)/2+dec_time*max_vel-max_acc*dec_time*dec_time/2;
    }
    return 0;
}

void CSmoothGoto::plan(const CVisionModule* pVision){
    if(lastCycle == pVision->getCycle()){
        return;
    }
//    if(pVision->getCycle() - lastCycle > 10){
//        _status = SmoothGotoStatus::DEFAULT;
//    }
    lastCycle = pVision->getCycle();
    const int executor = task().executor;
    const auto target_pos = task().player.pos;

    const auto ball = pVision->ball();
    const auto ball_pos = ball.Pos();
    const auto ball_vel = ball.Vel();
    const double origin_target_dir = (target_pos-ball.Pos()).dir();

    const auto start_pos = pVision->ourPlayer(executor).Pos();
    const auto s_raw_vel = pVision->ourPlayer(executor).RawVel();
//    const double coef4vel = 0.024;
    const double coef4vel = 0.025;
    const auto start_vel = (1-coef4vel)*pVision->ourPlayer(executor).Vel()+coef4vel*s_raw_vel;
    const auto start_dir = pVision->ourPlayer(executor).Dir();

    const double debuff = 0;
    const double _dp_ratio = 1;
    const double _p_ = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER+debuff;
    const double _dp_ = 2.0*PARAM::Vehicle::V2::PLAYER_SIZE;
    const auto robot_mouse_center = start_pos + Utils::Polar2Vector(_p_,start_dir);

    const auto me2ball = (ball_pos - robot_mouse_center);

    const auto ball_vel_dir = ball_vel.mod()>200?ball_vel.dir():(origin_target_dir+M_PI);
    const auto ball_vel_buffer_ratio = std::clamp(ball_vel.mod()/400.0,0.0,1.0);

    // bufferdist
    const auto projection = CGeoSegment(ball_pos,ball_pos+Utils::Polar2Vector(1000,ball_vel_dir)).projection(robot_mouse_center);
    const auto proj2ball = (ball_pos - projection);
    const auto dirdiff = (std::abs(Utils::Normalize(proj2ball.dir() - ball_vel_dir)) < M_PI/2)  ? 1.0 : -1.0;
    const double _ratio_ = 10.0;
    const double _negaive_ratio_ = 1;
    const double _ratio_buffer = (dirdiff>0 ? _ratio_:_negaive_ratio_)*(std::copysign(proj2ball.mod(),dirdiff));
    const double bufferdist = _p_+ ball_vel_buffer_ratio*std::clamp(_ratio_buffer,-10.0,30.0);
    GDebugEngine::Instance()->gui_debug_line(projection,ball_pos,COLOR_RED);
    GDebugEngine::Instance()->gui_debug_x(projection,COLOR_RED);

    const CVector rotateVel = start_vel.rotate(-ball_vel_dir);
    double acc_time = 0,dec_time = 0,const_time = 0,overdec = 0;
    double run_dist = chase_1d(rotateVel.x(),ball_vel.mod(),dirdiff > 0 ? proj2ball.mod() : 0,MAX_ACC,MAX_VEL,BALL_DEC,acc_time,dec_time,const_time,overdec);
//    if(dirdiff<0){
//        acc_time=0;// = const_time = 0;
//    }
    const double chase_dist = std::max(0.0,run_dist-proj2ball.mod());
    const CGeoPoint chase_ball_pos = ball_pos + Utils::Polar2Vector(chase_dist,ball_vel_dir);
    const CVector ball_need_vel = Utils::Polar2Vector(task().player.kickpower,origin_target_dir);
    auto temp_vel = ball_vel.rotate(-ball_need_vel.dir());
    auto temp_robot_vel = s_raw_vel.rotate(-ball_need_vel.dir());
    temp_vel.setVector(std::max(temp_robot_vel.x(),temp_vel.x()),temp_vel.y());
    const CVector ball_kick_vel = ball_need_vel - temp_vel.rotate(ball_need_vel.dir());
    const auto me_center_increment = Utils::Polar2Vector(bufferdist,M_PI+ball_kick_vel.dir());
    auto chase_target_pos = chase_ball_pos + me_center_increment;
//    +Utils::Polar2Vector(-std::copysign(bufferdist,(ball_pos-start_pos)*ball_vel.rotate(M_PI/2)),ball_vel.rotate(M_PI/2).dir());
    const auto me2target_pos = chase_target_pos - start_pos;

//    const auto avoid_dist = check_need_avoid_ball > 0 && dirdiff>0? _dp_ratio*std::max(0.0,_dp_ - std::abs(me2target_pos.rotate(M_PI/2)*me_center_increment/me2target_pos.mod())): 0.0;

    const CGeoSegment me2targetSeg(start_pos,chase_target_pos);
    const auto ball_proj = me2targetSeg.projection(ball_pos);
    const auto check_avoid_ball_angle = (std::abs(Utils::Normalize(ball_kick_vel.dir() - me2target_pos.dir()))-90*M_PI/180);
    const bool need_avoid_ball = check_avoid_ball_angle>0&& dirdiff>0&&me2targetSeg.IsPointOnLineOnSegment(ball_proj);
    const double straight_goto_proj_dist = (ball_proj-ball_pos).mod();
    const auto avoid_dist = _dp_ratio*_dp_;//*std::max(0.0,_dp_-straight_goto_proj_dist);
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(-0,300),fmt::format("m:{:.0f},{:.0f},{:.0f}",dirdiff,straight_goto_proj_dist,_dp_-straight_goto_proj_dist).c_str());
        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(-300,-300),start_pos+CVector(-300,-300)+Utils::Polar2Vector(300,ball_kick_vel.dir()));
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(-300,-300)+Utils::Polar2Vector(300,ball_kick_vel.dir()),"kick_dir");
        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(-300,-300),start_pos+CVector(-300,-300)+Utils::Polar2Vector(300,me2target_pos.dir()));
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(-300,-300)+Utils::Polar2Vector(300,me2target_pos.dir()),fmt::format("me2t_dir,{:.0f},{:.0f}",check_avoid_ball_angle*180/M_PI,avoid_dist).c_str());
        GDebugEngine::Instance()->gui_debug_x(chase_target_pos);
        GDebugEngine::Instance()->gui_debug_msg(chase_target_pos,"chaseTarget111");
    }
    if(need_avoid_ball) chase_target_pos = chase_target_pos + Utils::Polar2Vector(avoid_dist,(ball_proj-ball_pos).dir());
//    chase_target_pos = chase_target_pos + Utils::Polar2Vector(-std::copysign(avoid_dist,me2target_pos*ball_vel.rotate(M_PI/2)),me2target_pos.rotate(M_PI/2).dir());
    // store for parent planner task to check
    _predictedTargetPos = chase_target_pos;
    _predictedTargetVel = ball.Vel();
    double control_vel_mod = start_vel.mod();
    if(acc_time >= DELTA_T){
        control_vel_mod = start_vel.mod() + MAX_ACC*DELTA_T;
    }else if(const_time >= DELTA_T){
        control_vel_mod = start_vel.mod() + MAX_ACC*acc_time;
    }else if(dec_time >= DELTA_T){
        control_vel_mod = start_vel.mod() - MAX_ACC*(DELTA_T-const_time-acc_time)+MAX_ACC*acc_time;
    }else{
        control_vel_mod = start_vel.mod() + MAX_ACC*(acc_time-dec_time);
    }
    CVector contr_vel = (chase_target_pos - start_pos).unit() * std::max(0.0,control_vel_mod);
//    const CVector d_vel = contr_vel - start_vel;
//    const double d_vel_mod2 = d_vel.mod2();
//    const double d_vel_mod_max = 2*DELTA_T*MAX_ACC;
//    if(d_vel.mod() > d_vel_mod_max){
//        const double belta = std::abs(Utils::Normalize(me2target_pos.dir()-start_vel.dir()));
//        const double condition = d_vel_mod2 - start_vel.mod2()*std::sin(belta)*std::sin(belta); // b^2-4ac
//        if(condition <= 0){ // no solution, give min acc vel for same dir
//            control_vel_mod = start_vel.mod()*std::cos(belta);
//        }else{
//            control_vel_mod = start_vel.mod()*std::cos(belta) + std::copysign(std::sqrt(condition),contr_vel*d_vel);
//        }
//    }
    contr_vel = (chase_target_pos - start_pos).unit() * std::max(0.0,control_vel_mod);
    contr_vel = contr_vel.rotate(-start_dir);
    const int kick_flag = task().player.kick_flag;
    const double rotate_error = Utils::Normalize(ball_kick_vel.dir() - start_dir);
    double rotate_speed = rotate_pid_controller.control(rotate_error);

    if((kick_flag & kick_flag&PlayerStatus::KICK) || (kick_flag&PlayerStatus::CHIP)){
        double power = KickRegulation::instance()->regulateCheck(executor,ball_need_vel.mod(),ball_need_vel.dir(),kick_flag&PlayerStatus::CHIP,PRECISION*M_PI/180);
        if(power > 0.01){
            if(kick_flag&PlayerStatus::KICK){
                KickStatus::Instance()->setKick(executor, power);
            }else{
                KickStatus::Instance()->setChipKick(executor, power);
            }
        }
    }
    GDebugEngine::Instance()->gui_debug_line(start_pos,chase_target_pos,COLOR_CYAN);
    GDebugEngine::Instance()->gui_debug_x(chase_target_pos,COLOR_CYAN);
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_msg(chase_target_pos,"target",COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-100),fmt::format(" acc : {:.2f}",acc_time).c_str(),COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-200),fmt::format(" dec : {:.2f}",dec_time).c_str(),COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-300),fmt::format(" const : {:.2f}",const_time).c_str(),COLOR_CYAN);
//        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-400),fmt::format(" meVel : {:.0f}, ctVel : {:.0f}",start_vel.mod(),contr_vel.mod()).c_str(),COLOR_CYAN);
//        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(400,400),start_pos+CVector(400,400)+ball_kick_vel,COLOR_WHITE);
//        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(400,400),start_pos+CVector(400,400)+ball_vel,COLOR_WHITE);
//        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(400,400),start_pos+CVector(400,400)+ball_need_vel,COLOR_RED);
//        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(400,400),start_pos+CVector(400,400)+Utils::Polar2Vector(start_dir,1000),COLOR_BLUE);
//        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(400,400),fmt::format("rErr:{:.1f}°",(rotate_error/M_PI*180)).c_str(),COLOR_BLUE);
    }
    _vx = contr_vel.x();
    _vy = contr_vel.y();
    _vr = rotate_speed;
}
CPlayerCommand* CSmoothGoto::execute(const CVisionModule* pVision){
    return CmdFactory::Instance()->newCommand(CPlayerSpeedV2(task().executor,_vx,_vy,_vr,false,3));
}
void CSmoothGoto::toStream(std::ostream& os) const{}
