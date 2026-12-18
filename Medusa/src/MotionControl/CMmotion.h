#ifndef CM_MOTION_H
#define CM_MOTION_H
#include <WorldDefine.h>
//inline bool finite(double num)
//{
//	return fabs(num)<9999;
//}
enum nonZeroMode {
    FAST,
    ACCURATE
};

enum planType {
    MOVE_X,
    MOVE_Y,
    ROTATE
};

float motion_time_1d(float dx,float vel0,float vel1,
					 float max_vel,float max_accel,
					 float &t_accel,float &t_cruise,float &t_decel);
void compute_motion_1d(double x0, double v0, double v1,
                       double a_max, double d_max, double v_max, double a_factor, double d_factor, double vel_factor,
                       double &traj_accel, double &traj_time, double &traj_time_acc, double &traj_time_dec, double &traj_time_flat, planType pT, nonZeroMode mode = FAST);
void compute_motion_2d(CVector x0, CVector v0, CVector v1,
					   double a_max, double d_max, double v_max, double a_factor, double d_factor,
                       CVector &traj_accel, double &time, double &time_acc, double &time_dec, double &time_flat, nonZeroMode mode = FAST);
double compute_stop(double v, double max_a);
void goto_point_omni( const PlayerPoseT& start,
					 const PlayerPoseT& final,
					 const PlayerCapabilityT& capability,
					 const double& accel_factor,
                     const double& decel_factor,
					 const double& angle_accel_factor,
                     PlayerPoseT& nextStep,
                     nonZeroMode mode = FAST,
                      bool use_dir = false,
                      bool forceDebug = false);
// Chassis S-curve mode:
// Medusa only decides the current velocity target for each robot-local x/y axis
// (full-speed target or final target velocity). The real velocity ramp is left
// to robot.cpp's jerk-limited chassis planner. All translation parameters here
// are in Medusa units: mm/s, mm/s^2 and mm/s^3.
// planner_dt is the software prediction step; command_latency and stop_buffer
// make the switch-to-final-velocity decision conservative enough for real delay.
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
                                    bool use_dir = false,
                                    bool forceDebug = false);
double expectedCMPathTime(const PlayerPoseT& start, const CGeoPoint& final, double maxAccel, double maxVelocity, double accel_factor);
double predictedTime(const PlayerVisionT& start, const CGeoPoint& Target, const CVector& targetVel = CVector(0, 0));
double predictedTime(const CGeoPoint& start, const CVector vel, const CGeoPoint & Target, const CVector& targetVel = CVector(0, 0));
double predictedTime(const CGeoPoint& start, const CVector vel, const CGeoPoint & Target, double acc_factor, const CVector& targetVel = CVector(0,0));
double predictedTimeWithRawVel(const PlayerVisionT& start, const CGeoPoint & Target, const CVector& targetVel = CVector(0, 0));
double predictedTheirTime(const PlayerVisionT& start, const CGeoPoint& Target, const CVector& targetVel = CVector(0, 0));
// Arrival-time predictor for the chassis S-curve mode. It uses the same
// full-speed/final-speed switching rule as goto_point_omni_chassis_scurve()
// instead of the original CMU trapezoidal model, so role/skill timing remains
// consistent with the command actually sent to the robot.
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
                                  double stop_buffer);
double predictedTime2d(const PlayerVisionT& start, const CGeoPoint& final, double maxAccel, double maxVelocity, double accel_factor);
double predictedTime1d(const double& start, const double& end, const double& startVel, const double& maxAccel, const double& maxVelocity, const double endVel = 0);
bool predictRushSpeed(const PlayerVisionT& start, const CGeoPoint& final, const double& time, const PlayerCapabilityT& capability, CVector& targetVel);

void openSpeedCircle(const PlayerPoseT& start, const double dist2Center, const int rotateMethod, const double finalAngle, PlayerPoseT& nextStep, const double dirDiff = 0.0);


#endif
