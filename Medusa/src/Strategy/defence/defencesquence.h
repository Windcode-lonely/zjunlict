#ifndef DEFENCESQUENCE_H
#define DEFENCESQUENCE_H
#include "geometry.h"
#include <vector>
#include "staticparams.h"
#include "singleton.h"
struct robotThreat {
    int num;
    float value  = 0;
    float preValue = 0;
};
struct debugMessage {
    int MarkCar = -1;
    float futuretotal;
    float dist2ball;
    float dist2goal;
    float angle2goal;
    float turnAngle;
    float guardMinTime;
    float sectorScore;
    CGeoPoint stopPoint;
    CGeoPoint accPoint;
    CGeoPoint leftPoint;
    CGeoPoint rightPoint;
    CGeoPoint centerPoint;

};
class CDefenceSquence
{
public:
    CDefenceSquence();
    void update();
    int getAttackNum(int order){
        if(enemyOrder.size()==0) return 0;
        if (order < 0) return enemyOrder.front().num;
        else if (order >= enemyOrder.size()) return enemyOrder.back().num;
        else return enemyOrder.at(order).num;
    }

    int getDangerNum(int order){
        if(dangerOrder.size()==0) return 0;
        if (order < 0) return dangerOrder.front().num;
        else if (order >= dangerOrder.size()) return dangerOrder.back().num;
        else return dangerOrder.at(order).num;
    }

    int attackerAmount() {
        return _attackerAmount;
    }
    int dangerAmount() {
        return dangerOrder.size();
    }
    int supportAmount() {
        return supportPos.size();
    }
    bool enemyOrderChanged(){
        if (lastEnemyOrder.size() != enemyOrder.size()) return true; // 6.5, mly
        int totalsize = std::min(lastEnemyOrder.size(), enemyOrder.size());
        for(int i=0; i<totalsize; i++){
            if(lastEnemyOrder.at(i).num != enemyOrder.at(i).num) return true;
        }
        return false;
    }
    CGeoPoint getSupportPos(int index) {
        index = index >= supportAmount()? supportAmount()-1:index;
        return supportPos[index];
    }
    const CGeoPoint getFarPoint() const {
        return _farPoint;
    }
    std::vector<robotThreat> enemyOrder;
    std::vector<robotThreat> dangerOrder;
    std::vector<robotThreat> lastEnemyOrder;
private:
    int _cycle;
    int _lastUpDateCycle;
    int _lastChangeLeaderCycle;
    int _attackerAmount;
    float evaluateThreatBasic(CGeoPoint p0, int num);
    float totalEvaluate(int num, bool useFuture);
    void confirmBestEnemy();
    robotThreat enemyThreat[PARAM::Field::MAX_PLAYER];
    int theirLeaderNum;
    std::vector<CGeoPoint> supportPos = {};
    std::vector<int> ourPenaltyDefender = {};
    debugMessage debugTemp[PARAM::Field::MAX_PLAYER];
    CGeoPoint _farPoint;
};
    typedef NormalSingleton< CDefenceSquence > DefenceSquence;
#endif // DEFENCESQUENCE_H
