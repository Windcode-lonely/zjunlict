// #ifndef PASSCHANLLENGE_H
// #define PASSCHANLLENGE_H
// #include "VisionModule.h"
// #include "geometry.h"
// #include "staticparams.h"
// #include "singleton.h"
// #include "VisionModule.h"
// #include "singleton.h"
// #include "WorldModel.h"
// #include "runpos.h"
// #include "newrunpos.h"
// #include "mullerrun.h"
// #include "RefereeBoxIf.h"
// #include <vector>

// class CPassRectangle
// {
// public:

//     CPassRectangle();
//     double getPassVel() {return passVel;}
//     std::string getLeaderState() {return leaderState;}
//     void registerVision(const CVisionModule* pVision) {this->pVision = pVision;}
//     void generatePassDecision();
//     void showDebug();
//     int getLeaderNum() {return leaderNum;}
//     int getReceiverNum() {return receiverNum;}
//     CGeoPoint getTarget() {return target;}
//     CGeoPoint getOtherPos(int i) {return otherPos[i - 1];}
//     CGeoPoint getLeaderPos() {return leaderPos;}
// private:
//     void chooseLeader();
//     void chooseReceiver();
//     void judgeLeaderState();
//     void updateCycle() {cycle = pVision->getCycle();}
//     void judgeState();
//     const CVisionModule* pVision;
//     CGeoPoint target;
//     CGeoPoint leaderPos;
//     CGeoPoint otherPos[3];
//     double passVel;
//     double receiveScores[3];
//     std::string leaderState;
//     std::string state;
//     int leaderNum;
//     int receiverNum;
//     int cycle;
//     int changeReceiverCycle;
//     bool needNewReceiver;
 
// };

// typedef NormalSingleton<CPassRectangle> passRectangle;
// #endif 