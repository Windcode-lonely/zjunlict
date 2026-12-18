/***************************************
ZCirclePass upgrade
add by Wang Yunkai in 2019/05/28
***************************************/
#ifndef _Z_BREAK_H_
#define _Z_BREAK_H_
#include <skill/PlayerTask.h>

class CZBreak : public CStatedTask {
public:
    CZBreak();
    virtual void plan(const CVisionModule* pVision);
    virtual bool isEmpty() const { return false; }
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
    bool marseilleTurnCheck(const CVisionModule *pVision, int& rotate_dir, double& radius);
    bool aroundBallTurnCheck(const CVisionModule *pVision, const CGeoPoint& passTarget);
    struct GeneratedPoint{
        CGeoPoint point;
        CGeoPoint shootTarget;
        bool canKick = false;
        double toTargetDist = 99999;
        double straightDist = 99999;
        double enemyInterDist = 0;
        bool isChip;
        // compare function
        bool operator < (const GeneratedPoint& p) const{
            if(!canKick && p.canKick) return true;
            if(canKick && !p.canKick) return false;
            if(isChip){
                if(straightDist > p.straightDist) return true;
                if(straightDist < p.straightDist) return false;
            }
            else{
                if(enemyInterDist < p.enemyInterDist) return true;
                if(enemyInterDist > p.enemyInterDist) return false;
            }

            return toTargetDist>p.toTargetDist;
        }
    };
protected:
    virtual void toStream(std::ostream& os) const { os << "Skill: ZBreak\n" << std::endl; }
private:
    int _lastCycle;
    bool isDribble = false;
    int grabMode;
    int last_mode;
    int fraredOn;
    int fraredOff;
    int movePointCycle;
    CGeoPoint dribblePoint;
    CGeoPoint move_point;
    double rotdir;

//    std::vector<GeneratedPoint> testPoints;
//    void generateNewTestPoints();
};


#endif // !_Z_BREAK_H_