#ifndef SELFPASS_H
#define SELFPASS_H
#include <skill/PlayerTask.h>
#include <vector>
class CSelfPass: public CStatedTask
{
public:
    CSelfPass();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand * execute(const CVisionModule *pVision);
    virtual bool isEmpty() const {
        return false;
    }
    CGeoPoint generateRandomPos(const CVisionModule* pVision);
    CGeoPoint getSelfPassPos() { return next_pos; }
    double getSelfPassQ() { return next_q; }

private:
    CGeoPoint final_pos, next_pos;
    double final_angle, next_angle;
    double next_q;
    bool replan_flag;
    bool testMode; // 3.26, mly
    int last_cycle;
    int lastFraredCycle;
    int fraredOn;
    int fraredOff;
    bool isRainbowKick;
    int taskMode;
    int lastTaskMode;
    int avoidEnemyNum;
    double rainbowDist;
    bool hasGotBall;
    CGeoPoint sideMovePos, startCenter;
    CGeoPoint sideMovePosRealTime;
    CGeoPoint rainbowEnd;
    std::vector<CGeoPoint> candi_pos;
};
#endif // SELFPASS_H
