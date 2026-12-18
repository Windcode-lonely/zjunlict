#ifndef __CZHELPER_H__
#define __CZHELPER_H__
#include <skill/PlayerTask.h>

class CZHelper : public CStatedTask{
public:
    CZHelper();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
    virtual bool isEmpty()const { return false; }
protected:
    virtual void toStream(std::ostream& os) const { os << "vsNG Defense"; }

private:
    int _lastCycle;
    bool DIR_REVERT;
};
#endif // __CZHELPER_H__
