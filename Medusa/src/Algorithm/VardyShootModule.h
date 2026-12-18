//wang lijie write
#ifndef _VARDYSHOOTMODULE_
#define _VARDYSHOOTMODULE_
#include <VisionModule.h>
#include "geometry.h"
#include "CUDAModule.h"
typedef enum {
    None = 0,
    longShoot,
    targetShoot,
    enemyShoot,
}ShootStates;

class VShootModule{
public:
    VShootModule();
    ~VShootModule();
    CGeoPoint getShootTarget(){return shootTarget;}
    bool theyCanShoot(const CVisionModule *pVision, const CGeoPoint &shootPos, const double &buffer=0.0);
    bool getCanShoot(){return canShoot;}
    bool getCanShootNow(){return canShootNow;};
    void generateShootDecision(const CVisionModule *pVision, CGeoPoint leaderPos);
    void showDebug();
   

private:  
    CGeoSector generateShootSector(const CVisionModule *pVision, const CGeoPoint &leaderPos);
    void JudgeShooting(const CVisionModule * pVision, CGeoPoint leaderPos);
    void JudgeLongShoot(const CVisionModule * pVision, CGeoPoint leaderPos);
    void JudgeTargetShoot(const CVisionModule * pVision, CGeoPoint leaderPos);
    void JudgeEnemyShoot(const CVisionModule * pVision, CGeoPoint leaderPos);
    void generateShootInfo(const CVisionModule *pVision, CGeoPoint leaderPos);
    void reset();
    CGeoPoint shootTarget;//射门的目标点         
    double MaxLongShootDistance;  
    double MinLongShootDistance;
    double LongShootBuffer;
    double enemyShootBuffer;
    bool canShoot;
    bool canShootNow;
    bool canLongShoot;
    bool canTargetShoot;
    bool canEnemyShoot;
    ShootStates leaderShootState;
    
};

typedef NormalSingleton< VShootModule > VShootModule;
#endif 