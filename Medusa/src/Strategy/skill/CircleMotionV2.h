#ifndef CCIRCLEMOTIONV2_H
#define CCIRCLEMOTIONV2_H
#include <skill/PlayerTask.h>
#include "pid_controller.h"
#include "MpcController.h"

// Motion Mode
enum circleMotionModeType {
    XaviTurn,                                   /* rotate along the tangent of circle while heading along the target with a fixed speed */
    TrackLine,                                  /* track line */
    Cristiano_Ronaldo_dos_Santos_Aveiro_Turn,   /* planning on rot dof, quick rotate to target */
    OnlyTrackLine,                              /* only track line */
    AroundTurn,                                 /* rotate around the target while heading towards the target with a fixed speed */
    AroundTurnV2,                               /* rotate around the target while heading towards the target, using planning of robot y dof */
    XaviTurnV2,                                 /* rotate along the tangent of circle while heading along the target, using planning of robot x dof */
    BackShift,                                   /* 专为siuuuback快速过禁区角点而设计 */

    BackCenterRound, // 6.12 mly, 背对圆心沿切向sidemove
};

class CCircleMotionV2 : public CMotionTask{
public:
    CCircleMotionV2();
    virtual void plan(const CVisionModule* pVision);
    void trackCircle(const CGeoPoint& target, const double radius, const int circleMode, const CVisionModule *pVision, bool inverse = false, int isAntiCircle = 0);
    void trackLine(const CGeoPoint& contact_l, const double angle_l,  double v_closetarget, const CVisionModule *pVision);
    void clearParam();
    virtual CPlayerCommand * execute(const CVisionModule *pVision);
    bool predictDanger(const CVisionModule* pVision);
    void driftTurn(const CGeoPoint targetPoint, const CVisionModule* pVision);
    virtual bool isEmpty() const {
        return false;
    }
protected:
    virtual void toStream(std::ostream &os) const{
        os << "round circle";
    }

    // bool backshift(
    //     const CGeoPoint& target_pos, 
    //     const double target_dir,
    //     const bool use_dir_pid, 
    //     const CVisionModule* pVision
    // );

private:
    CVector nextSpeed;
    double vt0;
    double rotVel;
    int state_c2l_s1;
    int state_c2l_s2;
    int state_c2c;
    int state_l2c;
    int decelerateMode;
    double radius_fixed_s1;
    double radius_fixed_s2;
    double radius_fixed_s3;
    double radius_fixed_s4;
    CGeoPoint center_fixed_s1;
    CGeoPoint center_fixed_s2;
    CGeoPoint center_fixed_s4;
    CGeoPoint me_fixed_point;
    CGeoPoint waitingPos;
    double me_fixed_angle;
    double angle_fixed_l;
    int isAnti;
    double lastcycle;
    bool shiftstate;
    bool onlytrackline;
    int stateline1;
    int stateline2;
    int stateline3;
    int stateline4;
    bool state1_lock;
    double vmax;
    double wmax;
    int style;
    int circleMode;
    double vx_offset;
    double circle_out_angle;
    bool keep_danger;
    CVector vn0_vec;
    CVector last_vn;
    CVector last_Dv;
    double deltheta_l_0;
    CVector dist_err_vec_0;
    bool imu_flag;

    // pid controller
    pid_controller trackLine_AngController, trackLine_DistController;
    pid_controller trackCircle_AngController, trackCircle_DistController;

    // for bachshift
    CGeoPoint center_history;

    double cristianoImuAngle = 0;
    bool cristianoImuAngleInitialized = false;

    // acceleration feedforward (like GotoPosition)
    CVector nextAccLocal;

    // integral term for trackLine Y-direction PD (eliminates steady-state error)
    CVector trackLineYIntegral;
};

#endif // CCIRCLEMOTION_H
