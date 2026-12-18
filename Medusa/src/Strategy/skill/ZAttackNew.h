#ifndef CZATTACKNEW_H
#define CZATTACKNEW_H
// header files
#include <skill/PlayerTask.h>
#include <iostream>
// #include <map>

/* 
 * ZAttackNew：进攻Skill
 * added by Wu Zifei in 2024/03/19
 */
class CZAttackNew : public CStatedTask {
public:
    CZAttackNew();
    virtual void plan(const CVisionModule* pVision);
    virtual bool isEmpty() const { return false; }
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
protected:
    virtual void toStream(std::ostream& os) const { os << "Skill: ZAttack\n" << std::endl; }
private:
    int _lastCycle;
    int fraredOn;
    int selfpassLastCycle;
    int markingCnt;
    int keep_theirBall;
    int lastRobotNum;
    double Q_thread;
    CGeoPoint CrossOverPos;
    CGeoPoint testPosLeftDown;
    CGeoPoint testPosRightUp;
    CGeoPoint lastBestStepPos;
    CGeoPoint miniSelfPassPos;
    bool IS_SIMULATION;
    bool haveStepped;
    bool StopSelfPass;
    bool teammateBlock(const CVisionModule* pVision, const CGeoPoint &start, const CGeoPoint &target, const float &threshold) const;
    int generateStepPos(const CVisionModule* pVision, CGeoPoint bestStepPos, const CGeoPoint passTarget, const CGeoPoint ourInterPoint);
};

#endif // CZATTACKNEW_H