#ifndef CCIRCLEMOTION_H
#define CCIRCLEMOTION_H
#include <skill/PlayerTask.h>

class CCircleMotion : public CPlayerTask{
public:
    CCircleMotion();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand * execute(const CVisionModule *pVision);
    virtual bool isEmpty() const {
        return false;
    }
protected:
    virtual void toStream(std::ostream &os) const{
        os << "round circle";
    }
};

#endif // CCIRCLEMOTION_H
