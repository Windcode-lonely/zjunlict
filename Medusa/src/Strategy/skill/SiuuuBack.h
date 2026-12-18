#ifndef SIUUUBACK_H
#define SIUUUBACK_H
#include "skill/PlayerTask.h"

class SiuuuBack : public CStatedTask
{
public:
    SiuuuBack();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
    virtual bool isEmpty() const { return false; }
protected:
    virtual void toStream(std::ostream& os) const { os << "SiuuuBack 2023"; }
};

#endif // SIUUUBACK_H
