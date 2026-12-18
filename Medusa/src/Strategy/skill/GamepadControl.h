#ifndef CGAMEPADCONTROL_H
#define CGAMEPADCONTROL_H
#include <skill/PlayerTask.h>
#include "GamepadMonitor.h"

enum playState{
    Pause,
    Setting,
    ControlTeam,
    ControlPlayer
};

enum controlState{
    Move,
    Dribble,
    Break,
    Kick,
    // Touch,
    Getball,
    Marking
};

class CGamepadControl : public CStatedTask
{
public:
    CGamepadControl();
    ~CGamepadControl();
    virtual void plan(const CVisionModule* pVision);
    virtual bool isEmpty() const { return false; }
    virtual CPlayerCommand* execute(const CVisionModule* pVision);

private:
    void PlayStateMachine();
    void ControlStateMachine(const CVisionModule* pVision);
    void DealShoot(const CVisionModule* pVision);
    int FindReceiver(const CVisionModule* pVision, const CGeoPoint& target);

    int robotNum;
    int kick_flag;
    CGeoPoint passTarget;
    CGeoPoint waitPos;
    double power;
    double precision;

    int gamepadNum;
    KickInput kickCmd;
    MoveInput moveCmd;
    int playState;
    int controlState;

    double maxInputTime;
    double maxMovingDist;

    bool debug;
    std::string debugMsg;
};

#endif // CGAMEPADCONTROL_H
