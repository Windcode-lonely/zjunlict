/**
 * USELESS CODE FOR NOW!!!
 *
 */
#ifndef ZBACKV2_H
#define ZBACKV2_H
#include "skill/PlayerTask.h"

class CZBackV2 : public CStatedTask // CStatedTask 继承 CPlayerTask
{
public:
    CZBackV2();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
    virtual bool isEmpty() const { return false; }

    // L
    virtual bool avoidOwnGoalAngle(const CVisionModule* pVision, int playerNum);
    virtual bool meCouldGetBall(const CVisionModule* pVision, CGeoPoint guardPos);
    virtual bool OthersInNormal(int playerNum);
    virtual CGeoPoint generateTarget(const CVisionModule* pVision);
    virtual bool isEnemyFarAway(const CVisionModule* pVision, int playerNum);

    // L
    virtual int calculatePower(CGeoPoint MyPos, CGeoPoint Target);
    virtual bool shortPassOrLong(const CVisionModule *pVision);
//    virtual bool checkFlagGoOut(int player);
//    virtual void setFlagGoOut(int num);
//    virtual void clearFlagGoOut(int num);

    // L
    virtual bool isMeGetBall(int playerNum, const CVisionModule *pVision);
    virtual bool isSafeEnvironment();
    virtual void refreshProportion();
    virtual void refreshProportionDist();
    virtual bool inGuardPosCircle(CGeoPoint guardPos, int player, const CVisionModule *pVision);

    // L
    virtual void initializationEnvironment(const CVisionModule *pVision);
    virtual double TimeEnemyFetchBall(int enemyNum); // SkillUtils
    virtual double TimeMeFetchBall(int playerNum);
    virtual double distEnemyToBall(int enemyNum, const CVisionModule *pVision);
    virtual double distMeToBall(int playerNum, const CVisionModule *pVision);
    virtual void setShortestTimeEnemy();
    virtual void setShortestTimeMe();
    virtual void setNearestBallEnemy(const CVisionModule *pVision);
    virtual void setNearestBallMe(const CVisionModule *pVision);


protected:
    virtual void toStream(std::ostream& os) const { os << "ZBack 2019"; }
private:
    int _lastCycle;

    // L
    int indexFetchBall; // IF the num of player to fetch ball
    int countIndexFetchBall; // count the possible car num to fetch ball
    int countEnemyNum;
    int countPlayerNum;
    double NearestEnemyNum; // the nearest enemy
    double NearestMeNum; // the nearest player
    double shortestTimeEnemy; //the enemy fetching the ball fastest
    double shortestTimeMe;// player fetching the ball fastest

    double DeltaNearestEnemy; // DELTA of the nearest enemy
    double DeltaNearestMe; // DELTA of the nearest player
    double DeltashortestEnemy; // DELTA of the enemy fetching the ball fastest
    double DeltashortestMe;// DELTA of player fetching the ball fastest

    int infraredOn;// is frared on in executor

    bool CHANGED;

    // L
    enum ABACK_STATE_TABLE {
        NOR_DEF = 0,
        ABNOR_DEF,
        FETCH_DRIBBLE_TURN_PASS
    };

    // const int dengerousTimeEnemy;
    // const int dengerousDistEnemy;
    // const int dengerousTimeMe;
    // const int dengerousDistMe;
};


#endif // CZBackV2_H
