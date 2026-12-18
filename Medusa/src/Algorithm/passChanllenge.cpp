
// #include "passChanllenge.h"
// #include "SkillUtils.h"
// #include "RobotSensor.h"
// #include "ballmodel.h"
// #include "RefereeBoxIf.h"
// #include "TaskMediator.h"
// #include "ShootModule.h"
// #include "receivePos.h"
// #include <QDebug>
// #include "GDebugEngine.h"
// #include "BallStatus.h"
// #include "parammanager.h"
// #include "staticparams.h"
// #include "ShootRangeList.h"
// #include <iostream>
// #include "WorldModel.h"
// #include "Semaphore.h"
// #include "Global.h"
// #include "RefereeBoxIf.h"
// #include "passposevaluate.h"
// #include "defencesquence.h"
// #include "BallPredictor.h"
// #include "GuardPosV2.h"
// #include "CMmotion.h"
// #include "kickregulation.h"
// #include "CUDAModule/CUDAModule.h"
// #include "OpenACCModule/OpenACCModule.h"
// #include "areadividing.h"
// #include <QDateTime>

//  namespace RECEIVE
// {
//     const double wClosestEnemyDist = 0.3f;
//     const double wPassDist = 0.1f;
//     const double wTransition = 0.1f;
//     const double wTurnAngle = 0.1f;
// }

// CPassRectangle::CPassRectangle(){
//     target = CGeoPoint(-3500, 0);
//     leaderPos = CGeoPoint(-1500, 0);
//     otherPos[0] = CGeoPoint(-3700, 0);
//     otherPos[1] = CGeoPoint(-2600, 1200);
//     otherPos[2] = CGeoPoint(-2600, -1200);
//     passVel = 0;
//     std::string leaderState;
//     leaderNum = 0;
//     receiverNum = 0;    
// }
// void CPassRectangle::generatePassDecision(){

//     registerVision(vision);

//     updateCycle();

//     judgeState();

//     chooseLeader();

//     if(cycle - changeReceiverCycle > 60 || needNewReceiver){
//         chooseReceiver();
//         changeReceiverCycle = cycle;
//     }

//     judgeLeaderState();

// }

// void CPassRectangle::judgeState()
// {   
//     //wang lijie add
//     string ballStatus = ZSkillUtils::instance()->getBallStatus();
//     bool ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");
//     bool theirBall = (ballStatus == "Their" || ballStatus == "TheirHolding");
//     bool both = (ballStatus == "Both" || ballStatus == "BothHolding");
//     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 200), QString("ourBall %1").arg(ourBall).toLatin1(), COLOR_ORANGE);
//     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 400), QString("theirBall %1").arg(theirBall).toLatin1(), COLOR_ORANGE);
//     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 600), QString("both %1").arg(both).toLatin1(), COLOR_ORANGE);

//     if(ourBall){
//         state = "Pass";
//     }
//     else if(theirBall || both){
//         state = "getBall";
//     }
// }

// void CPassRectangle::chooseLeader(){
//     // 传球，切换leader为receiver
//     if (BallStatus::Instance()->IsBallKickedOut(leaderNum)) { 
//         int temp = leaderNum;
//         leaderNum = receiverNum;
//         receiverNum = temp;
//         if(leaderNum != -1) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-1400), QString("Is Ball Kicked OUT: %1 ").arg(BallStatus::Instance()->IsBallKickedOut(leaderNum)).toLatin1(), COLOR_ORANGE);
//     }
//     // 否则根据截球判断选择leader
//     else{
//         int bestInterPlayer = leaderNum;
//         double bestInterTime = ZSkillUtils::instance()->getOurInterTime(leaderNum);
//         double bestInterPointDist = pVision->ourPlayer(leaderNum).Pos().dist(ZSkillUtils::instance()->getOurInterPoint(leaderNum));
//         for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
//             // player valid, not goalie, not back or back need get ball
//             if(pVision->ourPlayer(i).Valid() && (!TaskMediator::Instance()->isBack(i))){
//                 CGeoSegment me2ball(pVision->ourPlayer(i).Pos(), vision->ball().Pos());
//                 const auto theirBest = ZSkillUtils::instance()->getTheirBestPlayer();
//                 CGeoPoint enemyproj = me2ball.projection(vision->theirPlayer(theirBest).Pos());
//                 CVector enemy2ballLine = enemyproj - vision->theirPlayer(theirBest).Pos();
//                 double interTime = ZSkillUtils::instance()->getOurInterTime(i);
//                 double newInterPointDist = pVision->ourPlayer(i).Pos().dist(ZSkillUtils::instance()->getOurInterPoint(i));
//                 // not select player blocked by enemy
//                 if(me2ball.IsPointOnLineOnSegment(enemyproj) && enemy2ballLine.mod() < 1200){
//                     interTime += 0.5;
//                     newInterPointDist += 200;
//                 }
//                 if(interTime < bestInterTime && newInterPointDist < bestInterPointDist) {
//                     bestInterPlayer = i;
//                     bestInterTime = interTime;
//                     bestInterPointDist = newInterPointDist;
//                 }
//             }
//         }
//         if(leaderNum != bestInterPlayer){
//             leaderNum = bestInterPlayer;
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,0),"New Best Leader!!!", COLOR_CYAN);
//         }
//     }
// }

// void CPassRectangle::chooseReceiver(){
//     double TurnAngle;
//     double receiveScore = -9999;
//     double iScore;
//     CGeoPoint leaderPos = pVision->ourPlayer(leaderNum).Pos();
//     for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
//         if(pVision->ourPlayer(i).Valid()){
//             CGeoPoint iPos = pVision->ourPlayer(i).Pos();
//             double passDist = iPos.dist(leaderPos);
//             double ClosestEnemyDist = 9999;
//             for(int j = 0; j < PARAM::Field::MAX_PLAYER; j++){
//                 if(pVision->theirPlayer(j).Valid()){
//                     if(pVision->theirPlayer(j).Pos().dist(iPos) < ClosestEnemyDist){
//                         ClosestEnemyDist = pVision->theirPlayer(j).Pos().dist(iPos);
//                     }
//                 }
//             }
//             TurnAngle = fabs(pVision->ourPlayer(leaderNum).Dir() - atan2(leaderPos.y() - iPos.y(), leaderPos.x() - iPos.x()));
//             TurnAngle = TurnAngle > 3.1415 ? 1 - TurnAngle : TurnAngle;
//             if(passDist <= 1100){
//                 passDist = -9999;
//             }
//             else{
//                 passDist = 3000 / passDist;

//             }
//             ClosestEnemyDist = ClosestEnemyDist / 500;
//             iScore = RECEIVE::wClosestEnemyDist * ClosestEnemyDist + RECEIVE::wPassDist * passDist + RECEIVE::wTurnAngle * TurnAngle;
//             if(iScore > receiveScore){
//                 target = pVision->ourPlayer(i).Pos();
//                 receiveScore = iScore;
//                 receiverNum = i;
//                 GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 200), QString("new Receiver %1 ").arg(receiverNum).toLatin1(), COLOR_GREEN);
//             }
//         }
//     }
//     if(target == otherPos[0]){
//         otherPos[0] = otherPos[2];
//         otherPos[3] = target;
//     }
//     else if(target == otherPos[1]){
//         otherPos[1] = otherPos[2];
//         otherPos[3] = target;
//     }
// }


// void CPassRectangle::judgeLeaderState(){
//     bool canPass = true;
//     bool canChip;
//     double minX = min(leaderPos.x(), target.x());
//     double maxX = max(leaderPos.x(), target.x());
//     double interDist = 9999;
//     CGeoLine passLine = CGeoLine(leaderPos, target);
//     if(target.dist(leaderPos) < 1000){
//         canPass = false;
//         canChip = false;
//         needNewReceiver = true;
//     }
//     for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
//         if(pVision->theirPlayer(i).X() < minX && pVision->theirPlayer(i).X() > maxX && pVision->theirPlayer(i).Valid()){
//             double minDist = passLine.projection(pVision->theirPlayer(i).Pos()).dist(pVision->theirPlayer(i).Pos());
//             if(minDist <= 200){
//                 canPass = false;
//                 break;
//             }
//         }
//     }
//     if(target.dist(leaderPos) >= 1000 && !canPass){
//         canPass = false;
//         canChip = true;
//     }
//     for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
//         if(pVision->theirPlayer(i).Valid()){
//             CGeoPoint iPos = pVision->theirPlayer(i).Pos();
//             double Dist = pVision->theirPlayer(i).Pos().dist(leaderPos);
//             double DirDiff = fabs(atan2(leaderPos.y() - target.y(), leaderPos.x() - target.x()) - atan2(leaderPos.y() - iPos.y(), leaderPos.x() - iPos.x()));
//             if(Dist <= 300 && DirDiff < 0.2){
//                 canChip = false;
//                 break;
//             }
//         }
//     }
//     if(state == "getBall"){
//         leaderState = "GetBall";
//     }
//     else if(canPass){
//         leaderState = "Pass";
//         passVel = BallModel::instance()->flatPassVel(pVision, target, receiverNum, 0.4, 2);

//     }
//     else if(canChip){
//         leaderState = "Chip";
//         passVel = BallModel::instance()->chipPassVel(pVision, target);
//     }
//     else{
//         leaderState = "Break";
//     }
// }

// void CPassRectangle::showDebug(){

// }
