#ifndef CCHASEBALL_H
#define CCHASEBALL_H
#include <skill/PlayerTask.h>

class CChaseBall: public CStatedTask
{
public:
    CChaseBall();
    void clearParams();
    double generateKickPower(const CVisionModule* pVision);
    bool canKick(const CVisionModule* pVision, const CGeoPoint targetPos, const double kickpower);
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand * execute(const CVisionModule *pVision);
    virtual bool isEmpty() const {
        return false;
    }
    bool marseilleTurnCheck(const CVisionModule *pVision, const CGeoPoint nextPos, int& rotate_dir, double& radius);

private:
    int last_cycle;
    int kick_flag;
    int kick_cycle;
    double locked_angle;
    CGeoPoint target_pos;
    //chaseball dist adjust params
    bool _frared;
    CGeoPoint startPos;
    CGeoPoint endPos;
    CVector _ball_vel;
    CGeoPoint newRushStartPos;
    CGeoPoint lastBallPos;
};


#endif // CCHASEBALL_H
