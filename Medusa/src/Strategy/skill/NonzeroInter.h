#ifndef _NONZERO_INTER_H_
#define _NONZERO_INTER_H_
#include <skill/PlayerTask.h>
#include <list>
#include "pid_controller.h"

using namespace std;

class CNonzeroInter :public CStatedTask {
public:
	CNonzeroInter();
	virtual void plan(const CVisionModule* pVision);
	virtual CPlayerCommand* execute(const CVisionModule* pVision);

    CGeoSegment getBallLine(const CVisionModule* pVision, const CGeoPoint& ball);
    bool checkCollision(const CVisionModule* pVision, const int robotNum, CGeoPoint me_pos);
    CGeoPoint aviodCollision(const CVisionModule* pVision, const int robotNum, CGeoPoint& target_pos);
protected:
	virtual void toStream(std::ostream& os) const { os << "Skill: NonzeroInter\n"; }

private:
	int _lastCycle;
	bool needdribble = false;
	bool needkick = false;
    bool needforcekick = false;
	bool chip = false;
    bool ballplacement = false;
    bool danger = false;
	CGeoPoint targetPoint;
    CGeoPoint ballLineProjection;
    double RUSH_DIR = 0;
    CVector rushSpeed;
    double rushDir;
    pid_controller ang_pid;
    enum STATE{
        NOTHING = 0,
        DANGER,
        // GOTO
    };
    STATE _state;
    STATE _laststate;
};

#endif //_NONZERO_INTER_H_
