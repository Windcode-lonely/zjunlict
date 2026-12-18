#ifndef CHASEKICKV3_H
#define CHASEKICKV3_H
#include <skill/PlayerTask.h>
#include "pid_controller.h"


class CChaseKickV3 :public CStatedTask {
public:
	CChaseKickV3();
	virtual void plan(const CVisionModule* pVision); 
	virtual CPlayerCommand* execute(const CVisionModule* pVision);
	void world2robot(double &x, double &y, double angle);

private:
    int taskMode, lastTaskMode;
	int canKickCnt, touchCnt;

	// PID controller
	pid_controller rotVelController, transVelControllerX, transVelControllerY, compensateController;
};

#endif // CHASEKICKV3_H