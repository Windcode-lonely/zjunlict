/***************************************
写出来是啥就是啥
add by Wang Yunkai in 2019/04/26
***************************************/
#ifndef _Z_ATTACK_H_
#define _Z_ATTACK_H_
#include <skill/PlayerTask.h>

class CZAttack : public CStatedTask {
public:
    CZAttack();
    virtual void plan(const CVisionModule* pVision);
    virtual bool isEmpty() const { return false; }
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
    bool canInterTouchCheck(const CVisionModule* pVision,CGeoPoint selfPassPos);
    bool canSelfPassCheck(const CVisionModule* pVision, CGeoPoint selfPass_nextPos, double selfPass_nextQ);
    bool canSelfPassCheckV2(const CVisionModule* pVision);
    bool judgeMiniSelfPass(const CVisionModule* pVision);
    double me2interTimeCal(const CVisionModule* pVision, CGeoPoint interPos);
    double enemy2interTimeCal(CGeoPoint enemyPos, CVector enemyVel, CGeoPoint interPos);
    double closeOffsetTime(const CVisionModule* pVision, int robotNum, int bestEnemyNum);
    double PosSafeDist(const CVisionModule* pVision, CGeoPoint& candidate);
    CGeoPoint FinalSelfPassPos(const CVisionModule* pVision);
protected:
    virtual void toStream(std::ostream& os) const { os << "Skill: ZAttack\n" << std::endl; }
private:
    int _lastCycle;
    int fraredOn;
    int SelfPass_firstCycle;
    int keep_theirBall;
    double Q_thread;
    CGeoPoint CrossOverPos;
    CGeoPoint testPosLeftDown;
    CGeoPoint testPosRightUp;
    CGeoPoint miniSelfPassPos;
    bool StopSelfPass;
    bool teammateBlock(const CVisionModule* pVision, const CGeoPoint &start, const CGeoPoint &target, const float &threshold) const;
    int needBlockEnemy(const CVisionModule* pVision, const int &num) const;
};


#endif // !_Z_ATTACK_H_
