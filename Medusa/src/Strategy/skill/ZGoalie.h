#ifndef __Z_GOALIE_H__
#define __Z_GOALIE_H__
#include <skill/PlayerTask.h>
#include <VisionModule.h>
#include "pid_controller.h"

class CZGoalie : public CStatedTask{
public:
    CZGoalie();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
    virtual bool isEmpty()const { return false; }
protected:
    virtual void toStream(std::ostream& os) const { os << "Goalie 2018"; }
private:
    CGeoSegment getBallLine(const CVisionModule* pVision, const CGeoPoint& ball); 
    CGeoPoint calculateStandPosition(const CGeoPoint& ball, const CVisionModule* pVision);
    CGeoPoint calculateTargetPosition(const CVisionModule* pVision, const CGeoPoint& ball, const CGeoSegment& ball_line, const CGeoPoint& self_pos, double ball_vel_dir);
    double calculateTime_Ball(const CGeoPoint& ball, const CGeoPoint& target_pos, const CVisionModule* pVision);
    bool shouldDefend(const PlayerVisionT& enemy, const CGeoSegment& ball_line, double ball_vel, bool danger_to_our_goal) ;
    bool shouldAttack(const PlayerVisionT& enemy, const CGeoPoint& ball, double ball_vel); 
    bool checkDanger(const CVisionModule* pVision);
    int _lastCycle;
    enum STATE{
        NOTHING = 0,
        INTER,
        DANGER,
        CLEAR,
        CLOSER,
        NORMAL
    };
    STATE _state;
    STATE _laststate;
    int fraredOn;
    int fraredOff;
    bool lastNeedDribbleBack;
    CVector rushSpeed;
    double rushDir;
    pid_controller ang_pid;
//    bool judgeInterPoint(const CVisionModule*);
};

#endif // __Z_GOALIE_H_