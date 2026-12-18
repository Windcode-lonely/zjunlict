#ifndef CDUBINSGOTO_H
#define CDUBINSGOTO_H
#include <skill/PlayerTask.h>

class CDubinsGoto:public CStatedTask
{
public:
    CDubinsGoto();
    void clearParams();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand * execute(const CVisionModule *pVision);
    virtual bool isEmpty() const {
        return false;
    }

private:

};

#endif // CDUBINSGOTO_H
