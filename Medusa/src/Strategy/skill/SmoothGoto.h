#ifndef __SMOOTH_GOTO_H__
#define __SMOOTH_GOTO_H__
#include <skill/PlayerTask.h>
#include "pid_controller.h"

class CSmoothGoto : public CMotionTask{
public:
	CSmoothGoto();
	virtual void plan(const CVisionModule* pVision);
	virtual CPlayerCommand* execute(const CVisionModule* pVision);
	virtual bool isEmpty() const { return false; }
protected:
	virtual void toStream(std::ostream& os) const;
    int lastCycle;
    double MAX_VEL;
    double MAX_ACC;
    bool DEBUG;
    double DELTA_T;
    double DEBUG_VEL_RATIO;
    double DEBUG_ACC_RATIO;
    double CONVERT_RATIO;

    // use in chase ball
    double BALL_FRICTION;
    double BALL_DEC;
    double PRECISION;
    double USE_ZGET_DEGREE_MIN;
    double USE_ZGET_DEGREE_MAX;

    // plan result
    double _vx;
    double _vy;
    double _vr;

    pid_controller rotate_pid_controller;
};
#endif // __SMOOTH_GOTO_H__
