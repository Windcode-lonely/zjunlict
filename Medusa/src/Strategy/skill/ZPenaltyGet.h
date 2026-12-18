#ifndef _ZPENALTYGET_H__
#define _ZPENALTYGET_H__
#include <skill/PlayerTask.h>
#include <list>
#include "pid_controller.h"
/**********************************************************
* Skill: ZPenaltyGet
* Description:守门员拿球
***********************************************************/
//#define FILTER_NUM (3)
using namespace std;

class CZPenaltyGet :public CStatedTask {
public:
	CZPenaltyGet();
    virtual void reset(const TaskT& task);
	virtual void plan(const CVisionModule* pVision);
	virtual bool isEmpty()const { return false; }
	virtual CPlayerCommand* execute(const CVisionModule* pVision);
	int getStaticDir(const CVisionModule* pVision, int staticDir);
    void judgeMode(const CVisionModule* pVision);
	bool canShootBall(const CVisionModule* pVision);
    bool judgeShootMode(const CVisionModule* pVision);
    bool predictedChipInterTime(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime, CGeoPoint secondPoint, CVector3 ChipKickvel,double firstChipTime, double RestChiptime,double responseTime);
protected:
	virtual void toStream(std::ostream& os) const { os << "Skill: ZPenaltyGet\n"; }

private:
//    void meanFilter(int robotNum, double &interTime, CGeoPoint &interPoint);
//    bool hysteresisPredict(const CVisionModule* pVision, int robotNum, CGeoPoint& interceptPoint, double& interTime, double buffer=0.2);
	int _lastCycle;
    int _lastUpdate;
	int getBallMode;
    int lastGetBallMode;
	int cnt = 0;
	bool needdribble = false;
	bool needkick = false;
    bool needforcekick = false;
	bool chip = false;
	bool safeMode = false;
    bool rushMode = false;
	bool isTouch = false;
    bool ballplacement = false;
	CGeoPoint targetPoint;
	CGeoPoint waitPoint;
    CGeoPoint ballLineProjection;
    CGeoPoint lastBallLineProjection;
    //double meArriveTime = 9999;
    CGeoPoint interPoint;
    CGeoPoint chipInterPoint;
    CGeoPoint newRushStartPos;
    CGeoPoint lastBallPos;
    double interTime = 9999;
	double last_speed = 0;
    bool needAvoidBall;
    bool canGetBall;
    bool canForwardShoot;
    bool staticFlag;
    int fraredOn;
    int fraredOff;
    int staticDir;
    int staticTurnDir;
    int interTouchCnt;
    int tigersRotCnt;
//    double interTimes[FILTER_NUM] = {0};
//    double interPointXs[FILTER_NUM] = {0};
//    double interPointYs[FILTER_NUM] = {0};
//    list <interInfo> inters;
    bool lastInterState = false;

    double RUSH_DIR = 0;
};

#endif //_ZPENALTYGET_H__
