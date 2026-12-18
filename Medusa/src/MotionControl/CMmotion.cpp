#include <iostream>
#include <math.h>
#include <stdio.h>
#include <CMmotion.h>
#include <utils.h>
#include <fstream>
#include "GDebugEngine.h"
#include "parammanager.h"


using namespace std;

namespace {
const double FRAME_PERIOD = 1.0 / PARAM::Vision::FRAME_RATE;

bool DEBUG_NO_ZERO_VEL = false;
const double DEC_FACTOR = 1.2;
const double lowerBoundSpeedLimitRotate = 0;
const double upperBoundSpeedLimitRotate = 300*10;
const double min_max_angle_acc = 10.0;
const double min_max_angle_speed = 6.0;
const double rotateScaleFactor = 1.0;
const double minAngleLimitRotateSpeed = 15.0 / 180.0 * PARAM::Math::PI;

// TimeConstant
//double TimeConstantAcc = ZSS::ZParamManager::instance()->value("CGotoPositionV2/AccTimeConstant",QVariant(1.0)).toDouble();
//double TimeConstantflat = ZSS::ZParamManager::instance()->value("CGotoPositionV2/FlatTimeConstant",QVariant(1.0)).toDouble();
//double TimeConstantDec = ZSS::ZParamManager::instance()->value("CGotoPositionV2/DecTimeConstant",QVariant(1.0)).toDouble();

bool IS_SIMULATION = ZSS::ZParamManager::instance()->value("Alert/IsSimulation", QVariant(false)).toBool();
double OUR_MAX_SPEED = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalSpeed",QVariant(300*10)).toDouble();
double OUR_MAX_SPEED_NEW = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalSpeed_New",350*10).toDouble();
double OUR_MAX_ACC = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalAcc",QVariant(450*10)).toDouble();
double OUR_MAX_ACC_NEW = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalAcc_GET",QVariant(700*10)).toDouble();
double OUR_MAX_DEC = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalDec",QVariant(450*10)).toDouble();
double OUR_MAX_DEC_NEW = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalDec_GET",QVariant(500*10)).toDouble();
double OUR_MAX_ACC_SIM = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalAcc_Sim",QVariant(450*10)).toDouble();
double OUR_MAX_DEC_SIM = ZSS::ZParamManager::instance()->value("CGotoPositionV2/MNormalDec_Sim",QVariant(450*10)).toDouble();
bool DISPLAY_ROTATION_LIMIT = ZSS::ZParamManager::instance()->value("Debug/RotationLimit",QVariant(false)).toBool();//true;
bool DEBUG_TIME = ZSS::ZParamManager::instance()->value("Debug/TimePredict", QVariant(false)).toBool();
bool addComp = true;
double pre_acc_factor = ZSS::ZParamManager::instance()->value("CGotoPositionV2/pre_acc_factor",QVariant(1.5)).toDouble();
double pre_dec_factor = ZSS::ZParamManager::instance()->value("CGotoPositionV2/pre_dec_factor",QVariant(1.0)).toDouble();
double inter_predict_factor = ZSS::ZParamManager::instance()->value("GetBall/interPredictFactor",QVariant(1.0)).toDouble();
int timeDebugColor = COLOR_GREEN;
int timeItor = 0;
int isX = 1;
double real_acc_factor = ZSS::ZParamManager::instance()->value("CGotoPositionV2/real_acc_factor",QVariant(1.9)).toDouble();
double real_dec_factor = ZSS::ZParamManager::instance()->value("CGotoPositionV2/real_dec_factor",QVariant(2.0)).toDouble();
double real_rot_acc_factor = ZSS::ZParamManager::instance()->value("CGotoPositionV2/real_rot_acc_factor",QVariant(6.5)).toDouble();
double sim_acc_factor = ZSS::ZParamManager::instance()->value("CGotoPositionV2/sim_acc_factor",QVariant(1.16)).toDouble();
double sim_dec_factor = ZSS::ZParamManager::instance()->value("CGotoPositionV2/sim_dec_factor",QVariant(2.0)).toDouble();
double sim_rot_acc_factor = ZSS::ZParamManager::instance()->value("CGotoPositionV2/sim_rot_acc_factor",QVariant(2.0)).toDouble();
double acc_ff_gain = ZSS::ZParamManager::instance()->value("CGotoPositionV2/AccFeedforward", QVariant(1)).toDouble();
double ang_acc_ff_gain = ZSS::ZParamManager::instance()->value("CGotoPositionV2/AngAccFeedforward", QVariant(0.2)).toDouble();
double jerk_limit = ZSS::ZParamManager::instance()->value("CGotoPositionV2/JerkLimit", QVariant(100000)).toDouble();
double ang_jerk_limit = ZSS::ZParamManager::instance()->value("CGotoPositionV2/AngJerkLimit", QVariant(2000)).toDouble();
double end_speed_scale_dist = ZSS::ZParamManager::instance()->value("CGotoPositionV2/EndSpeedScaleDist", QVariant(800)).toDouble();
double end_speed_scale_min = ZSS::ZParamManager::instance()->value("CGotoPositionV2/EndSpeedScaleMin", QVariant(0.2)).toDouble();
double end_speed_scale_target_vel = ZSS::ZParamManager::instance()->value("CGotoPositionV2/EndSpeedScaleTargetVel", QVariant(50)).toDouble();
double jerk_reset_dist = ZSS::ZParamManager::instance()->value("CGotoPositionV2/JerkResetDist", QVariant(80)).toDouble();
double jerk_reset_speed = ZSS::ZParamManager::instance()->value("CGotoPositionV2/JerkResetSpeed", QVariant(30)).toDouble();
double jerk_reset_angle = ZSS::ZParamManager::instance()->value("CGotoPositionV2/JerkResetAngle", QVariant(5.0 / 180.0 * PARAM::Math::PI)).toDouble();
double jerk_reset_ang_speed = ZSS::ZParamManager::instance()->value("CGotoPositionV2/JerkResetAngSpeed", QVariant(0.5)).toDouble();
// double pre_max_acc, pre_max_dec, pre_max_speed;
// pre_max_acc = OUR_MAX_ACC_NEW;
// pre_max_dec = OUR_MAX_DEC_NEW;
// pre_max_speed = OUR_MAX_SPEED_NEW;
double pre_max_acc = IS_SIMULATION ? OUR_MAX_ACC_SIM : OUR_MAX_ACC_NEW;
double pre_max_dec = IS_SIMULATION ? OUR_MAX_DEC_SIM : OUR_MAX_DEC_NEW;
double pre_max_speed = OUR_MAX_SPEED_NEW;
double PRE_MAX_VEL =  ZSS::ZParamManager::instance()->value("CGotoPositionV2/pre_max_vel",QVariant(350*10)).toDouble();
double clamp_value(double v,double lo,double hi){
    return std::max(lo,std::min(hi,v));
}

struct ChassisSCurveAxisState {
    double velocity = 0.0;
    double acceleration = 0.0;
    double target = 0.0;
    double plan_start_velocity = 0.0;
    double plan_target_velocity = 0.0;
    double plan_sign = 1.0;
    double t_jerk = 0.0;
    double t_const_acc = 0.0;
    double t_total = 0.0;
    double elapsed = 0.0;
    bool has_const_acc = false;
    bool active = false;
};

constexpr double kSCurveVelEps = 1e-5;
constexpr double kSCurveReplanEps = 1e-4;

double sign_nonzero(double value) {
    return value >= 0.0 ? 1.0 : -1.0;
}

void init_scurve_axis_plan(ChassisSCurveAxisState& state, double target, double acc, double dec, double jerk) {
    state.target = target;
    state.plan_start_velocity = state.velocity;
    state.plan_target_velocity = target;
    state.plan_sign = 1.0;
    state.t_jerk = 0.0;
    state.t_const_acc = 0.0;
    state.t_total = 0.0;
    state.elapsed = 0.0;
    state.has_const_acc = false;
    state.active = false;

    // robot.cpp builds the S-curve timing with the larger accel/decel limit,
    // then clamps the sampled acceleration with direction-aware acc/dec bounds.
    const double a_limit = std::max(acc, dec);
    if (a_limit <= 1e-8 || jerk <= 1e-8) {
        return;
    }

    const double delta_v = target - state.velocity;
    const double delta = fabs(delta_v);
    if (delta < kSCurveVelEps) {
        return;
    }

    state.plan_sign = sign_nonzero(delta_v);
    // delta >= a^2 / j: trapezoid in acceleration space
    // delta <  a^2 / j: triangular acceleration profile, no constant-a phase.
    const double threshold = a_limit * a_limit / jerk;
    if (delta >= threshold) {
        state.has_const_acc = true;
        state.t_jerk = a_limit / jerk;
        state.t_const_acc = delta / a_limit - state.t_jerk;
        state.t_total = 2.0 * state.t_jerk + state.t_const_acc;
    } else {
        state.t_jerk = sqrt(delta / jerk);
        state.t_total = 2.0 * state.t_jerk;
    }

    state.active = state.t_total > 1e-8;
}

void sample_scurve_axis_plan(const ChassisSCurveAxisState& state,
                             double jerk,
                             double acc_limit,
                             double t,
                             double& acceleration_ref,
                             double& velocity_ref) {
    if (!state.active) {
        acceleration_ref = 0.0;
        velocity_ref = state.plan_target_velocity;
        return;
    }

    const double tc = clamp_value(t, 0.0, state.t_total);
    const double s = state.plan_sign;

    if (state.has_const_acc) {
        if (tc < state.t_jerk) {
            acceleration_ref = s * jerk * tc;
            velocity_ref = state.plan_start_velocity + 0.5 * s * jerk * tc * tc;
            return;
        }

        if (tc < state.t_jerk + state.t_const_acc) {
            acceleration_ref = s * acc_limit;
            velocity_ref = state.plan_start_velocity + s * acc_limit * (tc - 0.5 * state.t_jerk);
            return;
        }

        const double rem = state.t_total - tc;
        const double td = tc - state.t_jerk - state.t_const_acc;
        acceleration_ref = s * (acc_limit - jerk * td);
        velocity_ref = state.plan_target_velocity - 0.5 * s * jerk * rem * rem;
        return;
    }

    if (tc < state.t_jerk) {
        acceleration_ref = s * jerk * tc;
        velocity_ref = state.plan_start_velocity + 0.5 * s * jerk * tc * tc;
        return;
    }

    const double rem = state.t_total - tc;
    acceleration_ref = s * jerk * rem;
    velocity_ref = state.plan_target_velocity - 0.5 * s * jerk * rem * rem;
}

void step_scurve_axis(ChassisSCurveAxisState& state, double target, double acc, double dec, double jerk, double dt) {
    if (dt <= 1e-9) {
        return;
    }

    // Mirror robot.cpp::motion_planner(): a target change or finished plan
    // restarts the S-curve from the current planned velocity.
    const bool target_changed = fabs(target - state.target) > kSCurveReplanEps;
    const bool plan_finished = state.active && state.elapsed >= state.t_total - 1e-8;
    if (!state.active || target_changed || plan_finished) {
        init_scurve_axis_plan(state, target, acc, dec, jerk);
    }

    const double v_now = state.velocity;
    const double a_limit = std::max(acc, dec);
    double a_profile = 0.0;
    double v_profile = target;
    if (state.active) {
        state.elapsed = std::min(state.elapsed + dt, state.t_total);
        sample_scurve_axis_plan(state, jerk, a_limit, state.elapsed, a_profile, v_profile);
    }

    // The bottom layer does not jump directly to a_profile. It tracks it with
    // a per-step jerk limit, then clamps by acceleration/deceleration direction.
    const double max_da = jerk * dt;
    const double da = clamp_value(a_profile - state.acceleration, -max_da, max_da);
    const double a_hi = (v_now > kSCurveVelEps) ? acc
                      : (v_now < -kSCurveVelEps) ? dec
                      : a_limit;
    const double a_lo = (v_now > kSCurveVelEps) ? -dec
                      : (v_now < -kSCurveVelEps) ? -acc
                      : -a_limit;
    state.acceleration = clamp_value(state.acceleration + da, a_lo, a_hi);
    state.velocity = v_now + state.acceleration * dt;

    const double profile_error = v_profile - state.velocity;
    if (fabs(profile_error) < kSCurveReplanEps) {
        state.velocity = v_profile;
    }

    const double before = target - v_now;
    const double after = target - state.velocity;
    if (before * after < 0.0 || fabs(after) < kSCurveVelEps) {
        state.velocity = target;
        state.acceleration = 0.0;
        state.active = false;
    }
}

double scurve_transition_time(double velocity, double target, double acc, double dec, double jerk) {
    if (acc <= 1e-8 || dec <= 1e-8 || jerk <= 1e-8) {
        return 0.0;
    }

    const double delta = fabs(target - velocity);
    if (delta < kSCurveVelEps) {
        return 0.0;
    }

    const bool speed_up = fabs(target) > fabs(velocity) && velocity * target >= 0.0;
    const double a_limit = speed_up ? acc : dec;
    const double threshold = a_limit * a_limit / jerk;
    if (delta >= threshold) {
        return 2.0 * a_limit / jerk + (delta / a_limit - a_limit / jerk);
    }

    return 2.0 * sqrt(delta / jerk);
}

double estimate_scurve_transition_distance(double velocity, double target, double acc, double dec, double jerk) {
    // For switching from cruise command to final velocity, this closed-form
    // average-velocity estimate is fast enough for per-frame prediction and
    // avoids an expensive nested simulation inside simulate_axis_arrival_time().
    const double time = scurve_transition_time(velocity, target, acc, dec, jerk);
    return 0.5 * (velocity + target) * time;
}

double simulate_axis_arrival_time(double distance,
                                  double velocity,
                                  double final_velocity,
                                  double max_speed,
                                  double acc,
                                  double dec,
                                  double jerk,
                                  double dt,
                                  double command_latency,
                                  double stop_buffer) {
    if (!finite(distance) || !finite(velocity) || !finite(final_velocity) ||
        max_speed <= 1e-6 || acc <= 1e-6 || dec <= 1e-6 || jerk <= 1e-6 || dt <= 1e-6) {
        return 0.0;
    }

    const double dir = fabs(distance) > 1e-6 ? sign_nonzero(distance)
                     : (fabs(final_velocity) > 1e-6 ? sign_nonzero(final_velocity)
                                                    : sign_nonzero(velocity));
    double x = fabs(distance);
    const double vf = final_velocity * dir;
    ChassisSCurveAxisState state;
    state.velocity = velocity * dir;

    constexpr double kMaxSimTime = 10.0;
    for (double t = 0.0; t < kMaxSimTime; t += dt) {
        // At every prediction step, ask: if we command final velocity now,
        // how much distance will the chassis S-curve consume before matching it?
        const double braking_distance = std::max(0.0, estimate_scurve_transition_distance(state.velocity, vf, acc, dec, jerk));
        const double latency_distance = std::max(0.0, state.velocity) * std::max(0.0, command_latency);
        const double command = (x <= braking_distance + latency_distance + std::max(0.0, stop_buffer))
            ? vf
            : max_speed;

        const double v_before = state.velocity;
        step_scurve_axis(state, command, acc, dec, jerk, dt);
        x -= 0.5 * (v_before + state.velocity) * dt;

        if (x <= 0.0 && fabs(state.velocity - vf) < std::max(10.0, acc * dt)) {
            return t + dt;
        }
    }
    return kMaxSimTime;
}

double scurve_axis_command(double distance,
                           double velocity,
                           double final_velocity,
                           double max_speed,
                           double acc,
                           double dec,
                           double jerk,
                           double dt,
                           double command_latency,
                           double stop_buffer) {
    if (!finite(distance) || !finite(velocity) || !finite(final_velocity) ||
        max_speed <= 1e-6 || acc <= 1e-6 || dec <= 1e-6 || jerk <= 1e-6 || dt <= 1e-6) {
        return 0.0;
    }

    const double dir = fabs(distance) > 1e-6 ? sign_nonzero(distance)
                     : (fabs(final_velocity - velocity) > 1e-6 ? sign_nonzero(final_velocity - velocity) : 0.0);
    if (fabs(dir) < 1e-6) {
        return final_velocity;
    }

    const double v_axis = velocity * dir;
    const double vf_axis = final_velocity * dir;
    // This is the actual online switch condition used by the new mode:
    // keep commanding full speed until the S-curve braking distance, latency
    // allowance, and optional stop buffer cover the remaining distance.
    const double braking_distance = std::max(0.0, estimate_scurve_transition_distance(v_axis, vf_axis, acc, dec, jerk));
    const double latency_distance = std::max(0.0, v_axis) * std::max(0.0, command_latency);

    if (fabs(distance) <= braking_distance + latency_distance + std::max(0.0, stop_buffer)) {
        return final_velocity;
    }

    return dir * max_speed;
}

bool scurve_axis_need_final(double distance,
                            double velocity,
                            double final_velocity,
                            double acc,
                            double dec,
                            double jerk,
                            double command_latency,
                            double stop_buffer) {
    if (!finite(distance) || !finite(velocity) || !finite(final_velocity) ||
        acc <= 1e-6 || dec <= 1e-6 || jerk <= 1e-6) {
        return true;
    }

    const double dir = fabs(distance) > 1e-6 ? sign_nonzero(distance)
                     : (fabs(final_velocity - velocity) > 1e-6 ? sign_nonzero(final_velocity - velocity) : 0.0);
    if (fabs(dir) < 1e-6) {
        return true;
    }

    const double v_axis = velocity * dir;
    const double vf_axis = final_velocity * dir;
    const double braking_distance = std::max(0.0, estimate_scurve_transition_distance(v_axis, vf_axis, acc, dec, jerk));
    const double latency_distance = std::max(0.0, v_axis) * std::max(0.0, command_latency);
    return fabs(distance) <= braking_distance + latency_distance + std::max(0.0, stop_buffer);
}

CVector scurve_vector_command(const CVector& local_dist,
                              const CVector& local_vel,
                              const CVector& local_final_vel,
                              double max_speed,
                              double acc_x,
                              double dec_x,
                              double jerk_x,
                              double acc_y,
                              double dec_y,
                              double jerk_y,
                              double command_latency,
                              double stop_buffer) {
    if (local_dist.mod() < 1e-6 || max_speed <= 1e-6) {
        return local_final_vel;
    }

    // Use one cruise vector for both axes. The previous implementation let x
    // and y independently choose +/-max_speed, then normalized the vector.
    // That keeps |v| step-like but makes vx/vy jump between quadrants whenever
    // an axis distance or braking condition jitters. A single cruise direction
    // keeps the command components continuous until the final-speed switch.
    CVector cruise_cmd = local_dist.unit() * max_speed;
    if (cruise_cmd.mod() > max_speed) {
        cruise_cmd = cruise_cmd.unit() * max_speed;
    }

    constexpr double kAxisDistanceActiveEps = 5.0;  // mm, avoids zero-axis false braking on straight paths
    constexpr double kAxisVelocityActiveEps = 10.0; // mm/s
    const bool active_x = fabs(local_dist.x()) > kAxisDistanceActiveEps ||
                          fabs(local_vel.x() - local_final_vel.x()) > kAxisVelocityActiveEps ||
                          fabs(cruise_cmd.x() - local_final_vel.x()) > kAxisVelocityActiveEps;
    const bool active_y = fabs(local_dist.y()) > kAxisDistanceActiveEps ||
                          fabs(local_vel.y() - local_final_vel.y()) > kAxisVelocityActiveEps ||
                          fabs(cruise_cmd.y() - local_final_vel.y()) > kAxisVelocityActiveEps;

    const bool brake_x = active_x && scurve_axis_need_final(local_dist.x(), local_vel.x(), local_final_vel.x(),
                                                           acc_x, dec_x, jerk_x, command_latency, stop_buffer);
    const bool brake_y = active_y && scurve_axis_need_final(local_dist.y(), local_vel.y(), local_final_vel.y(),
                                                           acc_y, dec_y, jerk_y, command_latency, stop_buffer);
    if (brake_x || brake_y) {
        return local_final_vel;
    }

    return cruise_cmd;
}

double simulate_vector_arrival_time(const CVector& local_dist,
                                    const CVector& local_vel,
                                    const CVector& local_final_vel,
                                    double max_speed,
                                    double acc_x,
                                    double dec_x,
                                    double jerk_x,
                                    double acc_y,
                                    double dec_y,
                                    double jerk_y,
                                    double dt,
                                    double command_latency,
                                    double stop_buffer) {
    if (!finite(local_dist.x()) || !finite(local_dist.y()) ||
        !finite(local_vel.x()) || !finite(local_vel.y()) ||
        !finite(local_final_vel.x()) || !finite(local_final_vel.y()) ||
        max_speed <= 1e-6 || acc_x <= 1e-6 || dec_x <= 1e-6 || jerk_x <= 1e-6 ||
        acc_y <= 1e-6 || dec_y <= 1e-6 || jerk_y <= 1e-6 || dt <= 1e-6) {
        return 0.0;
    }

    CVector remaining = local_dist;
    ChassisSCurveAxisState state_x;
    ChassisSCurveAxisState state_y;
    state_x.velocity = local_vel.x();
    state_y.velocity = local_vel.y();

    constexpr double kMaxSimTime = 10.0;
    for (double t = 0.0; t < kMaxSimTime; t += dt) {
        const CVector vel_now(state_x.velocity, state_y.velocity);
        const CVector command = scurve_vector_command(remaining, vel_now, local_final_vel, max_speed,
                                                      acc_x, dec_x, jerk_x,
                                                      acc_y, dec_y, jerk_y,
                                                      command_latency, stop_buffer);
        const double vx_before = state_x.velocity;
        const double vy_before = state_y.velocity;
        step_scurve_axis(state_x, command.x(), acc_x, dec_x, jerk_x, dt);
        step_scurve_axis(state_y, command.y(), acc_y, dec_y, jerk_y, dt);

        remaining = remaining - CVector(0.5 * (vx_before + state_x.velocity) * dt,
                                        0.5 * (vy_before + state_y.velocity) * dt);

        const CVector vel_after(state_x.velocity, state_y.velocity);
        if (remaining.mod() <= std::max(10.0, max_speed * dt) &&
            (vel_after - local_final_vel).mod() < std::max(10.0, std::max(acc_x, acc_y) * dt)) {
            return t + dt;
        }
    }

    return kMaxSimTime;
}
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @fn	void compute_motion_1d(double x0, double v0, double v1, double a_max, double v_max,
/// 		double a_factor, double &traj_accel, double &traj_time)
///
/// @brief	一维状态下计算运动过程，给定初始速度和末速度，最大加速度和最大速度，返回加速时间和过程时间
///
/// @author	Song Zhibai( Song Zhibai Zju.edu.cn)
/// @date		2010-4-2
///
/// @param	x0				初始位置
/// @param	v0				初速度
/// @param	v1				末速度
/// @param	a_max			最大加速度
/// @param	v_max			最大速度
/// @param	a_factor		常数，影响加速度的因子
/// @param	traj_accel		计算得加速度
/// @param	traj_time		计算得加速时间
////////////////////////////////////////////////////////////////////////////////////////////////////



void compute_motion_1d(double x0, double v0, double v1,
                       double a_max, double d_max, double v_max, double a_factor, double d_factor, double vel_factor,
                       double &traj_accel, double &traj_time, double &traj_time_acc, double &traj_time_dec, double &traj_time_flat, planType pT, nonZeroMode mode) {
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,200), QString("init aFactor:%1 x0:%2 v0:%3 v1:%4").arg(a_factor).arg(x0).arg(v0).arg(v1).toLatin1(), COLOR_GREEN);
    if (x0 == 0.0 && v0 == v1) {
        traj_accel = 0;
        if(DEBUG_TIME) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-380*10 * isX, -270*10 + (timeItor++) * 20*10), QString("R1").toLatin1(), timeDebugColor);
        return;
    }

    if(!finite(x0) || !finite(v0) || !finite(v1)) {
        traj_accel = 0;
        if(DEBUG_TIME) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-380*10 * isX, -270*10 + (timeItor++) * 20*10), QString("R2").toLatin1(), timeDebugColor);
        return;
    }

    // //v 同向且v1>v0 x方向 ， 加速度拉最大
    // if(pT == MOVE_X && fabs(v1) > 1e-8
    //         && fabs(v0) < fabs(v1) && v0 * v1 > 0) {
    //     traj_accel = copysign(a_max, v1);
    //     return;
    // }


    double decFactor = (pT == ROTATE ? 1.0 : DEC_FACTOR);
    a_max /= (1.0 * a_factor);
    d_max /= (1.0 * d_factor);

    double accel_time_to_v1 = fabs(v1 - v0) / a_max;                                                  // 最大加速度加速到末速度的时间
    double accel_dist_to_v1 = fabs((v1 + v0) / 2.0) * accel_time_to_v1;                               // 单一加速到末速度时的位移
    double decel_time_to_v1 = fabs(v0 - v1) / d_max;                                                  // 最大减速度减速到末速度的时间
    double decel_dist_to_v1 = fabs((v0 + v1) / 2.0) * decel_time_to_v1;                               // 单一减速到末速度时的位移

    // 这个时间很关键，设得较大则定位精度将大大降低 by qxz
    double period; // 一段很小的时间，处理运动到目标点附近时加速度，稳定到点，防止超调
    if(pT == MOVE_X)
        period = 1 / 50.0;
    else if(pT == MOVE_Y)
        period = 1.0 / 80.0;
    else
        period = 1 / 40.0;

    // period = 1.0 / 40.0;

    // 计算时间部分
    // 需要先后退再加速非零速到点
    if (fabs(v1) > 1e-8 && v1 * x0 > 0 && mode == ACCURATE) {
        double time_to_accel = fabs(v1) / a_max;
        double x_to_accel = (v1 * v1) / (2.0 * a_max);
        compute_motion_1d(x0 + copysign(x_to_accel, v1), v0, 0, a_max * a_factor, d_max *  d_factor,
                          v_max, a_factor, d_factor, vel_factor, traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat, pT, mode);
        traj_time += time_to_accel;
        if(DEBUG_TIME) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-380*10 * isX, -270*10 + (timeItor++) * 20*10), QString("R3").toLatin1(), timeDebugColor);

        return;
    }
    // 从x0运动到零点
    // 初速和目标点反向 或 初速大于目标速来不及减速到目标速
    // 全程减速
    else if (v0 * x0 > 0 || (fabs(v0) > fabs(v1) && decel_dist_to_v1 > fabs(x0))) {
        // 停下后到达的时间 + 停下所用时间
        double time_to_stop = fabs(v0) / (d_max);                                                       // 停下时间
        double x_to_stop = v0 * v0 / (2.0 * d_max);                                                   // 停止时运动距离
        double time_to_accel = fabs(v1) / a_max;
        double x_to_accel = (v1 * v1) / (2.0 * a_max);

        // if (fabs(v1) > 1e-8 && mode == ACCURATE) {
        //     compute_motion_1d(x0 + copysign(x_to_accel, v1), v0, 0, a_max * a_factor, d_max * a_factor,
        //                       v_max, a_factor, vel_factor, traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat, pT, mode);
        //     traj_time += time_to_accel;
        //     if(DEBUG_TIME) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-380*10 * isX, -270*10 + (timeItor++) * 20*10), QString("R4").toLatin1(), timeDebugColor);
        //     return;
        // }
        // else {
            compute_motion_1d(x0 + copysign(x_to_stop, v0), 0, v1, a_max * a_factor, d_max * d_factor,
                              v_max, a_factor, d_factor, vel_factor, traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat, pT, mode);    // 递归运算直到跳出这一条件
            traj_time += time_to_stop;                                                                    // 加上路径规划时间
            traj_time_dec += time_to_stop;
            // 减速
            if (time_to_stop < period) {
                if(pT == MOVE_Y)
                    traj_accel = compute_stop(v0, a_max);
                else{
                    //qDebug()<<"time to stop"<<time_to_stop;
                    traj_accel = time_to_stop / period * (- copysign(d_max * d_factor, v0)) + (1.0 - time_to_stop / period) * traj_accel;
                }
            }
            else {
                traj_accel = - copysign(decFactor * d_max * d_factor, v0);
                // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,0), QString("R5 a:%1").arg(traj_accel).toLatin1(), COLOR_GREEN);
            }
            if(DEBUG_TIME) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-380*10 * isX, -270*10 + (timeItor++) * 20*10), QString("R5").toLatin1(), timeDebugColor);
            return;
        // }
    }

    if (accel_dist_to_v1 > fabs(x0) && fabs(v0) < fabs(v1)) {
        traj_time_acc = (sqrt(2 * a_max * fabs(x0) + v0 * v0) - fabs(v0)) / a_max;
        traj_time_flat = 0;
        traj_time_dec = 0;
    } else if (decel_dist_to_v1 > fabs(x0) && fabs(v0) > fabs(v1)) {
        traj_time_acc = 0;
        traj_time_flat = 0;
        traj_time_dec = (fabs(v0) - sqrt(v0 * v0 - 2 * d_max * fabs(x0))) / d_max;
    } else {
        double v_max_dist = (v_max * v_max - v0 * v0) / (2 * a_max) + (v_max * v_max - v1 * v1) / (2 * d_max);
        if (v_max_dist > fabs(x0)) {
            double v_m = sqrt((2 * a_max * d_max * fabs(x0) + d_max * v0 * v0 + a_max * v1 * v1) / (a_max + d_max));
            traj_time_acc = (v_m - fabs(v0)) / a_max;
            traj_time_flat = 0;
            traj_time_dec = (v_m - fabs(v1)) / d_max;
        } else {
            traj_time_acc = (v_max - fabs(v0)) / a_max;
            traj_time_flat = (fabs(x0) - v_max_dist) / v_max;
            traj_time_dec = (v_max - fabs(v1)) / d_max;
        }
    }
    // 分配加速度部分

    double a_to_v1_at_x0 = fabs(v0 * v0 - v1 * v1) / (2 * fabs(x0));
    double t_to_v1_at_x0 = (-fabs(v0) + sqrt(v0 * v0 + 2 * fabs(a_to_v1_at_x0) * fabs(x0))) / fabs(a_to_v1_at_x0);
    if (t_to_v1_at_x0 < period && a_to_v1_at_x0 < a_max) {
        traj_accel = - copysign(a_to_v1_at_x0, v0);
        traj_time += t_to_v1_at_x0;
        if(DEBUG_TIME) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-380*10 * isX, -270*10 + (timeItor++) * 20*10), QString("R6").toLatin1(), timeDebugColor);
        return;
    }

    if (FRAME_PERIOD * a_max + fabs(v0) > v_max && traj_time_flat > period ) {                           // 匀速运动阶段
        traj_time += traj_time_acc + traj_time_flat + traj_time_dec;
        traj_accel = 0;
    }
    else if (traj_time_acc < vel_factor * period && traj_time_flat <  period && traj_time_dec > 0.0) {                                         // 加速接近结束且需减速
        traj_time += traj_time_acc + traj_time_flat +  traj_time_dec;
        traj_accel =  copysign(d_max * d_factor, -v0);
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-200), QString("R7 2 a:%1").arg(traj_accel).toLatin1(), COLOR_GREEN);
    }
    else {
        traj_time += traj_time_acc + traj_time_flat + traj_time_dec;
        traj_accel =  copysign(a_max * a_factor, -x0);
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5800,-400), QString("R7 3 a:%1").arg(traj_accel).toLatin1(), COLOR_GREEN);
    }

    if(DEBUG_TIME) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-380*10 * isX, -270*10 + (timeItor++) * 20*10), QString("R7").toLatin1(), timeDebugColor);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @fn	void compute_motion_2d(CVector x0, CVector v0, CVector v1, double a_max, double v_max,
/// 		double a_factor, CVector &traj_accel, double &time)
///
/// @brief 在二维下计算运动过程，给定初始速度向量和最终速度向量，以及最大加速度，最大速度
///
/// @author	Song Zhibai( Song Zhibai Zju.edu.cn)
/// @date		2010-4-2
///
/// @param	x0						initial coordinate
/// @param	v0						initial velocities
/// @param	v1						final velocities
/// @param	a_max					maxium of accelerate
/// @param	v_max					maxium of velocities
/// @param	a_factor				factor of accelerate
/// @param [in,out]	traj_accel	the traj accel.
/// @param [in,out]	time		the time.
////////////////////////////////////////////////////////////////////////////////////////////////////

void compute_motion_2d(CVector x0, CVector v0, CVector v1,
                       double a_max, double d_max, double v_max,
                       double a_factor, double d_factor, CVector &traj_accel, double &time, double &time_acc, double &time_dec, double &time_flat, nonZeroMode mode)
{
    double time_x = 0, time_x_acc = 0, time_x_dec = 0, time_x_flat = 0;
    double time_y = 0, time_y_acc = 0, time_y_dec = 0, time_y_flat = 0;
    double rotangle = 0;
    double traj_accel_x = 0;
    double traj_accel_y = 0;
    if(v0 * x0 > 0) {           //如果发现正在反方向走，则不再零速到点，防止车冲出去
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1.0, 0.0), QString("Limit v1").toLatin1());
        v1 = CVector(0.0, 0.0);
    }
    if (v1.mod() == 0 || mode == FAST) {
        rotangle = x0.dir();
    }
    else {
        rotangle = v1.dir();
    }
    x0 = x0.rotate(-rotangle);
    v0 = v0.rotate(-rotangle);
    v1 = v1.rotate(-rotangle); //坐标系转换，转换到末速度方向为x轴的坐标系中

    double velFactorX = 1.0, velFactorY = 1.0;
    velFactorX = (fabs(v1.x()) > 1e-8 ? 2.8 : 1.0);
    velFactorY = (fabs(v1.y()) > 1e-8 ? 2.8 : 1.0);

    if(v1.mod() > 0 && mode == FAST) {
        v1.setVector(copysign(v1.mod(), v1.x()), 0);
//        v_max = v1.mod();
    }

    //calcu ky and ky to make kx^2+ky^2=1+1=2 to satisfy the total max acc
    double kx = 1.0, ky = 1.0;
    if(mode == FAST)
    {
        //if y is big , we should move faster in y
        if(fabs(x0.y()) > 200)
        {
            ky = 1 + 0.3 / (1 + fabs(x0.x())/fabs(x0.y()+1e-8));
            kx = sqrt(2 -ky*ky);
        }else{
            kx = 1.0;
            ky = 1.0;
        }

    }

    timeItor = 0;
    isX = 1;
    compute_motion_1d(x0.x(), v0.x(), v1.x(), kx * a_max, kx * d_max, v_max, a_factor, d_factor, velFactorX,
                      traj_accel_x, time_x, time_x_acc, time_x_dec, time_x_flat, MOVE_X, mode);
    timeItor = 0;
    isX = -1;
    compute_motion_1d(x0.y(), v0.y(), v1.y(), ky * a_max, ky * d_max, v_max, a_factor, d_factor, velFactorY,
                      traj_accel_y, time_y, time_y_acc, time_y_dec, time_y_flat, MOVE_Y, mode);//两轴同样的最大速度、加速度独立考虑求两轴运动时间

    if(v1.mod() > 1e-8 && mode == ACCURATE) {
        if (time_x - time_y > FRAME_PERIOD) {
            compute_motion_1d(x0.y(), v0.y(), 0, a_max, d_max, v_max, a_factor, d_factor, velFactorX,
                              traj_accel_y, time_y, time_y_acc, time_y_dec, time_y_flat, MOVE_X, mode);
        } else if (time_y - time_x > FRAME_PERIOD) {
            compute_motion_1d(x0.x(), v0.x(), 0, a_max, d_max, v_max, a_factor, d_factor, velFactorY,
                              traj_accel_x, time_x, time_x_acc, time_x_dec, time_x_flat, MOVE_X, mode);
        }
    }
    if(v1.mod() > 0 && DEBUG_NO_ZERO_VEL) {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 0.0), QString("xVel: %1").arg(v0.x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 20.0*10), QString("xVelFinal: %1").arg(v0.x() + traj_accel_x * FRAME_PERIOD).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 40.0*10), QString("targetVel:  %1").arg(v1.mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 60.0*10), QString("yVel: %1").arg(v0.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 80.0*10), QString("yVelFinal: %1").arg(v0.y() + traj_accel_y * FRAME_PERIOD).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 100.0*10), QString("v_max: %1").arg(v_max).toLatin1());
    }

    traj_accel = CVector(traj_accel_x, traj_accel_y);
    if (traj_accel.mod())
        traj_accel = traj_accel.rotate(rotangle);
    if(time_x < 1e-5 || time_x > 500) time_x = 0;
    if(time_y < 1e-5 || time_y > 500) time_y = 0;
    if(time_x < time_y) {
        if(DEBUG_TIME) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(320*10 , -270*10), QString("this").toLatin1());
        time = time_y;
        time_acc = time_y_acc;
        time_dec = time_y_dec;
        time_flat = time_y_flat;
    } else {
        time = time_x;
        time_acc = time_x_acc;
        time_dec = time_x_dec;
        time_flat = time_x_flat;
        // if(DEBUG_TIME) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-320*10 , -270*10), QString("time(x>y):%1,%2,%3").arg(time_acc).arg(time_dec).arg(time_flat).toLatin1());
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @fn	double compute_stop(double v, double max_a)
///
/// @brief	Calculates the stop.
///
/// @author	Song Zhibai( Song Zhibai Zju.edu.cn)
/// @date		2010-4-2
///
/// @param	v		The v.
/// @param	max_a	The maximum a.
///
/// @return	The calculated stop.
////////////////////////////////////////////////////////////////////////////////////////////////////

double compute_stop(double v, double max_a) {
    if (fabs(v) > max_a * FRAME_PERIOD) return  copysign(max_a, -v); // 如果一帧内不能减速到0，就用最大加速度
    else return -v / FRAME_PERIOD; // 如果能减到0，加速度就用速度除以一帧的时间即可
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @fn	void goto_point_omni( const PlayerPoseT& start, const PlayerPoseT& final,
/// 		const PlayerCapabilityT& capability, const double& accel_factor,
/// 		const double& angle_accel_factor, PlayerPoseT& nextStep)
///
/// @brief	给定初始坐标，结束坐标及小车性能，计算小车可能的轨迹，更新下一个位置的机器人状态
///
/// @author	Song Zhibai( Song Zhibai Zju.edu.cn)
/// @date		2010-4-2
///
/// @param	start				The start.
/// @param	final				The final.
/// @param	capability			The capability.
/// @param	accel_factor		The accel factor.
/// @param	angle_accel_factor	The angle accel factor.
/// @param [in,out]	nextStep	the next step.
////////////////////////////////////////////////////////////////////////////////////////////////////

void goto_point_omni( const PlayerPoseT& start,
                      const PlayerPoseT& final,
                      const PlayerCapabilityT& capability,
                      const double& accel_factor,
                      const double& dec_factor,
                      const double& angle_accel_factor,
                      PlayerPoseT& nextStep,
                      nonZeroMode mode,
                      bool use_dir,
                      bool forceDebug) {
    CGeoPoint target_pos = final.Pos();
    CVector x = start.Pos() - target_pos;
    CVector v = start.Vel();
    double ang = Utils::Normalize(start.Dir() - final.Dir());
    double ang_v = start.RotVel();
    CVector target_vel = final.Vel();
    double max_accel = capability.maxAccel;
    double max_decel = capability.maxDec;
    double max_speed = capability.maxSpeed;

    double max_angle_speed = capability.maxAngularSpeed;
    double max_angle_accel = capability.maxAngularAccel;
    double max_angle_decel = capability.maxAngularDec;
    //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0),QString("rotvel:%1, rotacc:%2, rotdec:%3").arg(max_angle_speed).arg(max_angle_accel).arg(max_angle_decel).toLatin1());
    CVector a;
    double ang_a, factor_a;
    double time_a, time_a_acc, time_a_dec, time_a_flat, time;
    double time_acc, time_dec, time_flat;
    time = 0.0;
    time_a = 0.0;
    time_a_acc = 0.0;
    time_a_dec = 0.0;
    time_a_flat = 0.0;
    time_acc = 0.0;
    time_dec = 0.0;
    time_flat = 0.0;
    CVector finalDir = Utils::Polar2Vector(1.0, final.Dir());
    if(x*finalDir < 0) finalDir = -finalDir;
    bool yMove = (fabs(x.theta(finalDir)) > PARAM::Math::PI / 180.0 * 30);  // 是否沿着机器人y轴移动
    compute_motion_2d(x, v, target_vel, max_accel, max_decel, max_speed, accel_factor, yMove ? dec_factor*(IS_SIMULATION ? 1.5 : 1.4) : dec_factor, a, time, time_acc, time_dec, time_flat, mode);
    factor_a = 1;
    double dist_to_target =x.mod();
    // double speed_scale=1.0;
    // if (target_vel.mod() < end_speed_scale_target_vel && dist_to_target < end_speed_scale_dist && end_speed_scale_dist >1e-6) {
    //     speed_scale = end_speed_scale_min + (1- end_speed_scale_min) * dist_to_target / end_speed_scale_dist;
    // }
    // double max_speed_scaled = max_speed * speed_scale;
    bool near_zero_target = target_vel.mod()<end_speed_scale_target_vel;
    if(acc_ff_gain>1e-6){
        // Only apply feedforward gain when the acceleration vector has a
        // positive projection onto the velocity vector (i.e. we want to
        // speed up, not slow down). Applying acc_ff_gain during deceleration
        // makes braking too aggressive, causing premature emergency stops
        // and staircase velocity drops (jerky motion).
        bool is_accelerating = (a * v) > 0;
        if(is_accelerating && (!near_zero_target || (near_zero_target && dist_to_target > end_speed_scale_dist))){
            a=a*(1+acc_ff_gain);
        }
    }
    if(jerk_limit >1e-6){
        static CVector last_accel(0,0);
        if (dist_to_target<jerk_reset_dist && v.mod()<jerk_reset_speed){
            last_accel=CVector(0,0);
        }
        double max_delta =jerk_limit*FRAME_PERIOD;
        double ax=clamp_value(a.x(),last_accel.x()-max_delta,last_accel.x()+max_delta);
        double ay=clamp_value(a.y(),last_accel.y()-max_delta,last_accel.y()+max_delta);
        a.setVector(ax,ay);
        last_accel =a;
    }
    if(near_zero_target && max_decel>1e-6 && v.mod()>1e-6){
        double stop_dist = v.mod()*v.mod()/(2*max_decel);
        if(dist_to_target<stop_dist){
            a = v.unit()*(-max_decel);
        }
    }
    double rotateFactor;
    double selfSpeed = start.Vel().mod();

//    if(upperBoundSpeedLimitRotate == lowerBoundSpeedLimitRotate)
//        cout << "Oh shit!!! Error speed limit params!!! ---CMmotion.cpp" << endl;
//    else if(selfSpeed < lowerBoundSpeedLimitRotate)
//        rotateFactor = 1.0;
//    else if(selfSpeed < upperBoundSpeedLimitRotate)
//        rotateFactor = 1 - (selfSpeed - lowerBoundSpeedLimitRotate) / (upperBoundSpeedLimitRotate - lowerBoundSpeedLimitRotate);
//    else
//        rotateFactor = 0.0;
    rotateFactor = 1.0;
    if(capability.maxAngularAccel < min_max_angle_acc)
        max_angle_accel= max_angle_decel = capability.maxAngularAccel;
    else
        max_angle_accel = max_angle_decel = min_max_angle_acc + (capability.maxAngularAccel * rotateScaleFactor - min_max_angle_acc) * rotateFactor;

    if(fabs(ang) > minAngleLimitRotateSpeed) {
        if(capability.maxAngularSpeed < min_max_angle_speed)
            max_angle_speed = capability.maxAngularSpeed;
        else
            max_angle_speed = min_max_angle_speed + (capability.maxAngularSpeed * rotateScaleFactor - min_max_angle_speed) * rotateFactor;
    }
    v = v + a * FRAME_PERIOD;
    if(!use_dir){
        compute_motion_1d(ang, ang_v, 0.0, max_angle_accel, max_angle_decel, max_angle_speed, angle_accel_factor, angle_accel_factor, 1.0, ang_a, time_a, time_a_acc, time_a_dec, time_a_flat, ROTATE, mode);
        ang_v += ang_a * FRAME_PERIOD;
        double delta_ang = ang_v * FRAME_PERIOD;
        v.rotate(-delta_ang);
        if (ang_v > max_angle_speed) {
            ang_v = max_angle_speed;
        } else if (ang_v < -max_angle_speed) {
            ang_v = -max_angle_speed;
        }
        double next_angle = start.Dir() + ang_v * FRAME_PERIOD;
        nextStep.SetDir(next_angle);
        nextStep.SetRotVel(ang_v);
    }


    if(DISPLAY_ROTATION_LIMIT){
        GDebugEngine::Instance()->gui_debug_msg(target_pos+CVector(0,-40*10), QString("maxRotateAcc:   %1").arg(max_angle_accel).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(target_pos+CVector(0,-180*10), QString("maxRotateDcc:   %1").arg(max_angle_decel).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(target_pos+CVector(0,-20*10), QString("maxRotateSpeed: %1").arg(max_angle_speed).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(target_pos+CVector(0,-60*10), QString("rotateVel:      %1").arg(ang_v).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(target_pos+CVector(0,-80*10), QString("nextRotateVel:  %1").arg(ang_v + ang_a * FRAME_PERIOD).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(target_pos+CVector(0,-100*10), QString("start angle:  %1").arg(start.Dir()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(target_pos+CVector(0,-120*10), QString("target angle:  %1").arg(final.Dir()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(target_pos+CVector(0,-140*10), QString("delta angle:  %1").arg(ang).toLatin1());
    }


    if (v.mod() > max_speed) {
        v = v * max_speed / v.mod();
    }

    CGeoPoint next_pos = start.Pos() + Utils::Polar2Vector(v.mod() * FRAME_PERIOD, v.dir());
    nextStep.SetValid(true);
    nextStep.SetPos(next_pos);
    nextStep.SetVel(v);
    nextStep.SetAcc(a);
    // GDebugEngine::Instance()->gui_debug_msg(start.Pos()+CVector(0,-700),QString("nextVX: %1, startVX: %2").arg(v.x()).arg(start.Vel().rotate(-start.Dir()).x()).toLatin1());
    if(forceDebug) {
        CVector acc;
        // compute_motion_2d(x, v, target_vel, OUR_MAX_ACC, OUR_MAX_DEC, OUR_MAX_SPEED, accel_factor, acc, time, time_acc, time_dec, time_flat);

        static double lastTime = time;
        static double lastTimeAcc = time_acc;
        static double lastTimeDec = time_dec;
        static double lastTimeFlat = time_flat;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0*10, 140*10), QString("acc: %1,%2 accelfactor: %3").arg(a.x()).arg(a.y()).arg(accel_factor).toLatin1(), timeDebugColor);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-100*10, -400*10), QString("initialVel: %1").arg(start.Vel().mod()).toLatin1(), timeDebugColor);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100*10, -400*10), QString("finalVel: %1").arg((start.Vel() + a / PARAM::Vision::FRAME_RATE).mod()).toLatin1(), timeDebugColor);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 800.0), QString("time: %1,%2").arg(time*1000).arg((lastTime - time) * 1000.0).toLatin1(), timeDebugColor);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 20*10), QString("timeAcc: %1,%2").arg(time_acc * 1000.0).arg((lastTimeAcc - time_acc)*1000).toLatin1(), timeDebugColor);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 40*10), QString("timeDec: %1,%2").arg(time_dec * 1000.0).arg((lastTimeDec - time_dec)*1000).toLatin1(), timeDebugColor);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0.0, 60*10), QString("timeFla: %1,%2").arg(time_flat * 1000.0).arg((lastTimeFlat - time_flat) * 1000.0).toLatin1(), timeDebugColor);

        lastTime = time;
        lastTimeAcc = time_acc;
        lastTimeDec = time_dec;
        lastTimeFlat = time_flat;
    }
}

void goto_point_omni_chassis_scurve(const PlayerPoseT& start,
                                    const PlayerPoseT& final,
                                    const PlayerCapabilityT& capability,
                                    double acc_x,
                                    double dec_x,
                                    double jerk_x,
                                    double acc_y,
                                    double dec_y,
                                    double jerk_y,
                                    double planner_dt,
                                    double command_latency,
                                    double stop_buffer,
                                    PlayerPoseT& nextStep,
                                    bool use_dir,
                                    bool forceDebug) {
    // Work in the robot-local frame because STM32 plans vx/vy independently in
    // robot coordinates. The command returned here is still converted back to
    // global velocity so the existing DSS and downstream command path stay intact.
    const CVector local_dist = (final.Pos() - start.Pos()).rotate(-start.Dir());
    const CVector local_vel = start.Vel().rotate(-start.Dir());
    const CVector local_final_vel = final.Vel().rotate(-start.Dir());
    const double max_speed = capability.maxSpeed;

    // Command is bang-bang-like at the Medusa layer: one stable cruise vector
    // before the braking point, one final-velocity vector after it. The chassis
    // still executes x/y S-curve transitions independently, but Medusa no longer
    // makes the command direction jump by switching x/y axes separately.
    const CVector local_cmd = scurve_vector_command(local_dist, local_vel, local_final_vel, max_speed,
                                                   acc_x, dec_x, jerk_x,
                                                   acc_y, dec_y, jerk_y,
                                                   command_latency, stop_buffer);

    ChassisSCurveAxisState state_x;
    ChassisSCurveAxisState state_y;
    state_x.velocity = local_vel.x();
    state_y.velocity = local_vel.y();
    // Predict next measured/planned velocity for nextStep position only. The
    // actual command sent to the robot remains the step target local_cmd.
    step_scurve_axis(state_x, local_cmd.x(), acc_x, dec_x, jerk_x, FRAME_PERIOD);
    step_scurve_axis(state_y, local_cmd.y(), acc_y, dec_y, jerk_y, FRAME_PERIOD);
    const CVector next_global_vel = CVector(state_x.velocity, state_y.velocity).rotate(start.Dir());
    const CVector global_cmd = local_cmd.rotate(start.Dir());

    double ang = Utils::Normalize(start.Dir() - final.Dir());
    double ang_v = start.RotVel();
    if (!use_dir) {
        double ang_a = 0.0;
        double time_a = 0.0, time_a_acc = 0.0, time_a_dec = 0.0, time_a_flat = 0.0;
        compute_motion_1d(ang, ang_v, 0.0,
                          capability.maxAngularAccel,
                          capability.maxAngularDec,
                          capability.maxAngularSpeed,
                          1.0, 1.0, 1.0,
                          ang_a, time_a, time_a_acc, time_a_dec, time_a_flat, ROTATE);
        ang_v += ang_a * FRAME_PERIOD;
        ang_v = clamp_value(ang_v, -capability.maxAngularSpeed, capability.maxAngularSpeed);
        nextStep.SetDir(start.Dir() + ang_v * FRAME_PERIOD);
        nextStep.SetRotVel(ang_v);
    }

    nextStep.SetValid(true);
    nextStep.SetPos(start.Pos() + next_global_vel * FRAME_PERIOD);
    nextStep.SetVel(global_cmd);
    const CVector predicted_global_acc = CVector(state_x.acceleration, state_y.acceleration).rotate(start.Dir());
    nextStep.SetAcc(predicted_global_acc);

    if (forceDebug) {
        GDebugEngine::Instance()->gui_debug_msg(start.Pos() + CVector(0, -500),
                                                QString("scurve cmdL: %1,%2").arg(local_cmd.x()).arg(local_cmd.y()).toLatin1(),
                                                COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(start.Pos() + CVector(0, -700),
                                                QString("scurve distL: %1,%2").arg(local_dist.x()).arg(local_dist.y()).toLatin1(),
                                                COLOR_GREEN);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @fn	double expectedCMPathTime(const PlayerPoseT& start, const CGeoPoint& final,
/// 	double maxAccel, double maxVelocity, double accel_factor)
///
/// @brief	调用 compute_motion_2d
///
/// @author	Song Zhibai( Song Zhibai Zju.edu.cn)
/// @date	2010-4-2
///
/// @param	start			The start.
/// @param	final			The final.
/// @param	maxAccel		The maximum accel.
/// @param	maxVelocity		The maximum velocity.
/// @param	accel_factor	The accel factor.
///
/// @return	.
////////////////////////////////////////////////////////////////////////////////////////////////////

double expectedCMPathTime(const PlayerPoseT& start, const CGeoPoint& final, double maxAccel, double maxVelocity, double accel_factor) {
    CGeoPoint target_pos = final;
    CVector x = start.Pos() - target_pos;
    CVector v = start.Vel();
    CVector target_vel = CVector(0, 0);
    CVector a;
    double time;
    double time_acc, time_dec, time_flat;
    compute_motion_2d(x, v, target_vel,
                      maxAccel,
                      maxAccel,
                      maxVelocity,
                      accel_factor,
                      accel_factor,
                      a, time, time_acc, time_dec, time_flat);
    return time;
}

double predictedTime(const PlayerVisionT& start, const CGeoPoint & Target, const CVector& targetVel) {
    CVector x = start.Pos() - Target;
    CVector v = (start.Vel().mod() < 2.5*10) ? CVector(0, 0) : start.Vel();
    double time;
    CVector a;
    double time_acc, time_dec, time_flat;
    double accel_factor = pre_acc_factor;
    double dec_factor = pre_dec_factor;
    time_acc = 0.0;
    time_dec = 0.0;
    time_flat = 0.0;
    if(IS_SIMULATION) {
        accel_factor = sim_acc_factor;
        dec_factor = sim_dec_factor;
    }
    // CVector finalDir = Utils::Polar2Vector(1.0, Target.Dir());
    // if(x*finalDir < 0) finalDir = -finalDir;
    // bool yMove = (fabs(x.theta(finalDir)) > PARAM::Math::PI / 180.0 * 30);  // 是否沿着机器人y轴移动
    if(!IS_SIMULATION) pre_max_speed = PRE_MAX_VEL; // 我认为这里应该使用实车最大速度，而非激进的*下发最大速度* mly
    compute_motion_2d(x, v, targetVel,
                      pre_max_acc,
                      pre_max_dec,
                      pre_max_speed,
                      accel_factor,
                    //   yMove ? dec_factor*1.5 : 
                      dec_factor,
                      a, time, time_acc, time_dec, time_flat);

    // if (time < 0.3) time *= fmin(1.0, x.mod()/PARAM::Vehicle::V2::PLAYER_SIZE);
    // return time*inter_predict_factor;    // 1.25
    return time;
}

double predictedTime(const CGeoPoint& start, const CVector vel, const CGeoPoint & Target, const CVector& targetVel) {
    CVector x = start - Target;
    CVector v = vel.mod() < 2.5*10 ? CVector(0, 0) : vel;
    double time;
    CVector a;
    double time_acc, time_dec, time_flat;
    double accel_factor = pre_acc_factor;
    if(IS_SIMULATION) {
        accel_factor = 1.0;
        inter_predict_factor = 1.0;
    }
    if(!IS_SIMULATION) OUR_MAX_SPEED = PRE_MAX_VEL; // 同理， mly

    // bool isNew = ZSS::ZParamManager::instance()->value(QString::fromStdString(fmt::format("CommType/{:02d}_New?",robotNum)), false).toBool();
    // double max_acc, max_dec, max_spd;
    // if(!isNew) {
    //     max_acc = OUR_MAX_ACC;
    //     max_dec = OUR_MAX_DEC;
    //     max_spd = OUR_MAX_SPEED;
    // }
    // else {
    //     max_acc = OUR_MAX_ACC_NEW;
    //     max_dec = OUR_MAX_DEC_NEW;
    //     max_spd = OUR_MAX_SPEED_NEW;
    // }
    // compute_motion_2d(x, v, targetVel,
    //                   max_acc,
    //                   max_dec,
    //                   max_spd,
    //                   accel_factor,
    //                   a, time, time_acc, time_dec, time_flat);
    compute_motion_2d(x, v, targetVel,
                      OUR_MAX_ACC,
                      OUR_MAX_DEC,
                      OUR_MAX_SPEED,
                      accel_factor,
                      accel_factor,
                      a, time, time_acc, time_dec, time_flat);

    if (time < 0.3) time *= fmin(1.0, x.mod()/PARAM::Vehicle::V2::PLAYER_SIZE);

    return time*inter_predict_factor;    // 1.25
}

double predictedTime(const CGeoPoint& start, const CVector vel, const CGeoPoint & Target , double acc_factor, const CVector& targetVel) {
    CVector x = start - Target;
    CVector v = vel.mod() < 2.5*10 ? CVector(0, 0) : vel;
    double time;
    CVector a;
    double time_acc, time_dec, time_flat;
    time_acc = 0.0;
    time_dec = 0.0;
    time_flat = 0.0;
    double dec_factor = pre_acc_factor;
    if(IS_SIMULATION) {
        acc_factor = sim_acc_factor;
        dec_factor = sim_dec_factor;
    }
    if(!IS_SIMULATION) OUR_MAX_SPEED = PRE_MAX_VEL; // 同理， mly
    compute_motion_2d(x, v, targetVel,
                      OUR_MAX_ACC,
                      OUR_MAX_DEC,
                      OUR_MAX_SPEED,
                      acc_factor,
                      dec_factor,
                      a, time, time_acc, time_dec, time_flat);

    if (time < 0.3) time *= fmin(1.0, x.mod()/PARAM::Vehicle::V2::PLAYER_SIZE);

    return time*inter_predict_factor;    // 1.25
}

double predictedTimeWithRawVel(const PlayerVisionT& start, const CGeoPoint & Target, const CVector& targetVel) {
    CVector x = start.Pos() - Target;
    CVector v = (start.RawVel().mod() < 2.5*10) ? CVector(0, 0) : start.RawVel();
//    GDebugEngine::Instance()->gui_debug_msg(start.Pos(), QString("vel: (%1, %2)").arg(v.x()).arg(v.y()).toLatin1());
    double time;
    CVector a;
    double time_acc, time_dec, time_flat;
    double accel_factor = 1.0;
    if(IS_SIMULATION) {
        accel_factor = 1.5;
    }
    compute_motion_2d(x, v, targetVel,
                      OUR_MAX_ACC,
                      OUR_MAX_DEC,
                      OUR_MAX_SPEED,
                      accel_factor,
                      accel_factor,
                      a, time, time_acc, time_dec, time_flat);

    return time;
}

double predictedTheirTime(const PlayerVisionT& start, const CGeoPoint & Target, const CVector& targetVel) {
    double max_acc = 500*10;
    double max_speed = 350*10;

    CVector x = start.Pos() - Target;
    CVector v = start.Vel();
    double time;
    CVector a;
    double time_acc, time_dec, time_flat;
    compute_motion_2d(x, v, targetVel,
                      max_acc,
                      max_acc,
                      max_speed,
                      1.5,
                      1.5,
                      a, time, time_acc, time_dec, time_flat);

    return time;
}

double predictedTimeChassisSCurve(const PlayerVisionT& start,
                                  const CGeoPoint& Target,
                                  const CVector& targetVel,
                                  const PlayerCapabilityT& capability,
                                  double acc_x,
                                  double dec_x,
                                  double jerk_x,
                                  double acc_y,
                                  double dec_y,
                                  double jerk_y,
                                  double planner_dt,
                                  double command_latency,
                                  double stop_buffer) {
    const CVector local_dist = (Target - start.Pos()).rotate(-start.Dir());
    const CVector local_vel = start.Vel().rotate(-start.Dir());
    const CVector local_target_vel = targetVel.rotate(-start.Dir());

    return simulate_vector_arrival_time(local_dist, local_vel, local_target_vel,
                                        capability.maxSpeed,
                                        acc_x, dec_x, jerk_x,
                                        acc_y, dec_y, jerk_y,
                                        planner_dt, command_latency, stop_buffer);
}

double predictedTime2d(const PlayerVisionT& start, const CGeoPoint& final, double maxAccel, double maxVelocity, double accel_factor) {
    CVector x0 = start.Pos() - final;
    CVector trajAcc;
    double trajTime;
    double time_acc, time_dec, time_flat;
    compute_motion_2d(x0, start.Vel(), CVector(0, 0),
                      maxAccel,
                      maxAccel,
                      maxVelocity,
                      accel_factor,
                      accel_factor,
                      trajAcc, trajTime, time_acc, time_dec, time_flat);
    return trajTime;
}

double predictedTime1d(const double &start, const double &end, const double &startVel, const double &maxAccel, const double &maxVelocity, const double endVel) {
    double trajTime, trajAcc, accTime, flatTime, decTime;
    compute_motion_1d(start - end, startVel, endVel,
                      maxAccel,
                      maxAccel,
                      maxVelocity,
                      1.5, 1.5,
                      1.0, trajAcc, trajTime, accTime, flatTime, decTime, MOVE_X);
    return trajTime;
}

bool predictRushSpeed(const PlayerVisionT& start, const CGeoPoint& final, const double& time, const PlayerCapabilityT& capability, CVector& targetVel) {
    CVector x = start.Pos() - final;
    CVector v = start.Vel();
    double zeroTime;
    CVector a;
    double time_acc, time_dec, time_flat;
    compute_motion_2d(x, v, CVector(0, 0), capability.maxAccel, capability.maxDec, capability.maxSpeed, 1.5, 1.5, a, zeroTime, time_acc, time_dec, time_flat);
    if (zeroTime < time) {
        targetVel = CVector(0, 0);
        return true;
    } else {
        CVector me2target = final - start.Pos();
        double startVel = start.Vel() * me2target.unit();
        double triangleDist = (pow(capability.maxSpeed, 2) - pow(startVel, 2))/ (2 * capability.maxAccel);
        double triangleTime = (capability.maxSpeed - startVel) / capability.maxAccel;
        double restDist = x.mod() - triangleDist;
        double restTime = time - triangleTime;
        if (restTime - restDist / capability.maxSpeed > 0) {
            double decTime = sqrt(2 * (capability.maxSpeed * restTime - restDist) / capability.maxAccel);
            targetVel = Utils::Polar2Vector(capability.maxSpeed - decTime * capability.maxAccel, (final - start.Pos()).dir());
            if(isnan(targetVel.x()) || isnan(targetVel.y())) {
                cout << "Oh shit!!! Error targetVel!!! ---CMmotion.cpp" << endl;
            }
            return true;
        } else {
            targetVel = Utils::Polar2Vector(capability.maxSpeed, (final - start.Pos()).dir());
            return false;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @fn	double openSpeedCircle(const PlayerPoseT& start, const double dist2Center, const double dirDiff,
///  const double finalAngle, PlayerPoseT& nextStep)
///
/// @param	start			The start.
/// @param  dist2Center     The rotate radius.
/// @param  dirDiff         The direcition diff between robot angle and circle tangent.
/// @param  finalAngle      The final angle u want the robot finish at.
/// @param  nextStep        The return trajectory.
///
/// @return	.
////////////////////////////////////////////////////////////////////////////////////////////////////

void openSpeedCircle(const PlayerPoseT& start, const double dist2Center, const int rotateMethod, const double finalAngle, PlayerPoseT& nextStep, const double dirDiff) {
    CGeoPoint startPos = start.Pos();
    double startRotVel = start.RotVel();

    double startDir, finalDir;
    if (rotateMethod == 1 || rotateMethod == 4) {
        startDir = Utils::Normalize(start.Dir() + dirDiff);
        finalDir = Utils::Normalize(finalAngle + dirDiff);
    } else {
        startDir = Utils::Normalize(start.Dir() - dirDiff);
        finalDir = Utils::Normalize(finalAngle - dirDiff);
    }

    double posDirDiff = abs(Utils::Normalize(startDir - finalDir));

    double rotAcc, rotTime, rotAccTime, rotDecTime, rotFlatTime;

    if (rotateMethod == 1 || rotateMethod == 4) {
        compute_motion_1d(posDirDiff, start.RotVel(), 0, 15, 5, 5, 1.5, 1.5, 1.0, rotAcc, rotTime, rotAccTime, rotDecTime, rotFlatTime, ROTATE);
    } else {
        compute_motion_1d(-posDirDiff, start.RotVel(), 0, 15, 5, 5, 1.5, 1.5, 1.0, rotAcc, rotTime, rotAccTime, rotDecTime, rotFlatTime, ROTATE);
    }

    double rotVel = startRotVel + rotAcc / PARAM::Vision::FRAME_RATE;
    double velMod = abs(rotVel * dist2Center);
    CVector vel;
    if (rotateMethod == 1 || rotateMethod == 3) {
        vel = Utils::Polar2Vector(velMod, startDir);
    } else {
        vel = Utils::Polar2Vector(velMod, Utils::Normalize(startDir + PARAM::Math::PI));
    }

    CVector localVel = vel.rotate(- start.Dir());
    CGeoPoint nextPos = startPos + vel / PARAM::Vision::FRAME_RATE;
    double nextDir = startDir + rotVel / PARAM::Vision::FRAME_RATE;

    nextStep.SetValid(true);
    nextStep.SetPos(nextPos);
    nextStep.SetDir(nextDir);
    nextStep.SetVel(localVel);
    nextStep.SetRotVel(rotVel);
}

