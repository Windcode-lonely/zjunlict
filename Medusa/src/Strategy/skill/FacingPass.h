#ifndef _FACING_PASS_H_
#define _FACING_PASS_H_
#include <skill/PlayerTask.h>
#include <list>

using namespace std;

class CFacingPass :public CStatedTask {
public:
	CFacingPass();
	virtual void plan(const CVisionModule* pVision);
	virtual CPlayerCommand* execute(const CVisionModule* pVision);

protected:
	virtual void toStream(std::ostream& os) const { os << "Skill: FacingPass\n"; }

private:
    int _lastCycle;
    int fraredOn;
    CGeoPoint dribblePoint;
    enum STATE{
        BREAK,
        PASS,
    };
    STATE _state;
    
};

#endif //_FACING_PASS_H_
