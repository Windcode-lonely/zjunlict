#ifndef CFREEKICKOFF_H
#define CFREEKICKOFF_H
#include <skill/PlayerTask.h>


class CFreeKickoff : public CStatedTask
{
public:
    CFreeKickoff();
    virtual void plan(const CVisionModule* pVision);
    virtual bool isEmpty()const { return false; }
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
private:
    CGeoPoint ballPos_valid;
    CGeoPoint stopPos;
};

#endif // CFREEKICKOFF_H
