// #include "XBox.h"

// #include "VisionModule.h"
// #include "Factory.h"
// #include "GDebugEngine.h"
// #include <math.h>
// #include "RobotSensor.h"
// #include "staticparams.h"
// #include <ctime>

// #include <VisionModule.h>
// #include "skill/Factory.h"
// #include <DribbleStatus.h>
// #include <ControlModel.h>
// #include "SkillUtils.h"
// #include "messidecision.h"
// #include "passposevaluate.h"
// #include <stdio.h>
// #include <iostream>
// #include <string.h>
// using namespace std;

// #include <sys/types.h>
// #include <sys/socket.h>
// #include <netinet/in.h>
// #include <arpa/inet.h>

// #include <sstream>

// #include <utility>
// #include <thread>
// #include <chrono>
// #include <functional>
// #include <atomic>

// #include "XBoxControl.h"
// //(in XBoxControl.h) #define XBOX_MAX_NUM 16


// namespace {
//     enum class TaskMode{
//         FINDBALL,
//         ZBREAK,
//         CHASEBALL,
//         SHOOT,
//         PASS1,
//         PASS2,
//         SIMPLECONTROL,
//         NO_TASK
//     };
//     auto taskMode = TaskMode::NO_TASK;
//     auto lastTaskMode = TaskMode::NO_TASK;
//     auto nextTaskMode = TaskMode::NO_TASK;
//     bool XBOX_DEBUG = true;
//     bool SINGLE_FORSE_DEFEND = true;
// }

// CXBox::CXBox()
// {
//     if (XBOX_DEBUG) {
//         qDebug() << "Initializing CXBox...";
//         XboxControl::Instance()->XBox_SetFlag(3, 1);
//     }
// }

// void CXBox::initXBox(){
//     // nothing to init yet
// }

// // select by angle
// CGeoPoint CXBox::pass1Pos(int leader, const CVisionModule* pVision){
//     int best_car = -1;
//     float best_value = -999999;
//     const PlayerVisionT& Leader = pVision->ourPlayer(leader);
//     // try to get best just by the most similar angle
//     // I want to use CVector but now just simply use float...
//     CGeoPoint direction = (XboxControl::Instance()->get_xbox_info(0)).wheell;

//     float toX = direction.x() / sqrt(direction.x()*direction.x() + direction.y()*direction.y());
//     float toY = direction.y() / sqrt(direction.x()*direction.x() + direction.y()*direction.y());
//     for ( int i = XBOX_MAX_NUM-1 ; i >= 0 ; i-- ){
//         if ( i == leader) continue;
//         const PlayerVisionT& player = pVision->ourPlayer(i);
//         if ( player.Pos().x() == -999999 ) continue;
//         float dx = player.Pos().x() - Leader.Pos().x();
//         float dy = player.Pos().y() - Leader.Pos().y();
//         float length = sqrt(dx*dx+dy*dy);
//         dx = dx / length;
//         dy = dy / length;
//         float value = dx*toX +dy*toY;
//         if (value > best_value) {
//             best_value = value;
//             best_car = i;
//         }
//         if (XBOX_DEBUG){
//             GDebugEngine::Instance()->gui_debug_line(Leader.Pos(), CGeoPoint(1000*dx*(value+1) + Leader.Pos().x() + 6, 1000*dy*(value+1) + Leader.Pos().y() + 6), 5);
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000*dx*(value+1) + Leader.Pos().x() + 6, 1000*dy*(value+1) + Leader.Pos().y() + 6), QString("value = %1").arg(value).toLatin1(), 5);
//         }
//     }
//     if (XBOX_DEBUG) {
//         GDebugEngine::Instance()->gui_debug_line(Leader.Pos(), (pVision->ourPlayer(best_car)).Pos(), 4);
//         GDebugEngine::Instance()->gui_debug_msg((pVision->ourPlayer(best_car)).Pos(), QString("value = %1").arg(best_value).toLatin1(), 5);
//     }
//     if (best_car >= 0) {
//         CGeoPoint pos = (pVision->ourPlayer(best_car)).Pos();
//         XboxControl::Instance()->XBox_SetFlag(1, best_car);
//         XboxControl::Instance()->XBox_SetFlag(4, pos.x());
//         XboxControl::Instance()->XBox_SetFlag(5, pos.y());
//         return pos;
//     }
//     // if something wrong or no other cars, just return shoot point
//     return CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
// }

// int CXBox::calcPower(CGeoPoint P1, CGeoPoint P2, int max){
//     int power = CVector(P1 - P2).mod()*1.5;
//     return power > max ? max : power;
// }

// CGeoPoint CXBox::pass2Pos(int leader, const CVisionModule* pVision){
//     int best_car = -1;
//     float best_value = -999999;
//     const PlayerVisionT& Leader = pVision->ourPlayer(leader);
//     // try to get best just by the most similar angle
//     // I want to use CVector but now just simply use float...
//     CGeoPoint direction = (XboxControl::Instance()->get_xbox_info(0)).wheell;

//     float toX = direction.x() / sqrt(direction.x()*direction.x() + direction.y()*direction.y());
//     float toY = direction.y() / sqrt(direction.x()*direction.x() + direction.y()*direction.y());
//     for ( int i = XBOX_MAX_NUM-1 ; i >= 0 ; i-- ){
//         if ( i == leader) continue;
//         const PlayerVisionT& player = pVision->ourPlayer(i);
//         if ( player.Pos().x() == -999999 ) continue;
//         float dx = player.Pos().x() - Leader.Pos().x();
//         float dy = player.Pos().y() - Leader.Pos().y();
//         float length = sqrt(dx*dx+dy*dy);
//         dx = dx / length;
//         dy = dy / length;
//         float value = dx*toX +dy*toY;
//         if (value > best_value) {
//             best_value = value;
//             best_car = i;
//         }
//     }
//     if (best_car >= 0) {
//         XboxControl::Instance()->XBox_SetFlag(1, best_car);
//         const PlayerVisionT& Receiver = pVision->ourPlayer(best_car);
//         CGeoPoint ReceiverPos = Receiver.Pos();
//         CGeoPoint PassPos = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
//         std::vector<float> scores;
//         float max_score = 0;
//         int R; float rad;
//         // 3 circle around receiver, r=400,800,1200, points=8,8,12
//         R = 400;
//         rad = 3.1415926 / 4;
//         for ( int j = 0 ; j < 8 ; j++ ) {
//             CGeoPoint pos = CGeoPoint( ReceiverPos.x() + R*cos(j*rad) , ReceiverPos.y() + R*sin(j*rad) );
//             scores = PassPosEvaluate::instance()->evaluateFunc(pos, Leader.Pos(), PASS);
//             if ( max_score < scores.front() ) {
//                 max_score = scores.front();
//                 PassPos = pos;
//             }
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(pos, to_string(scores.front()).c_str(), 4);
//         }
//         R = 800;
//         rad = 3.1415926 / 4;
//         for ( int j = 0 ; j < 8 ; j++ ) {
//             CGeoPoint pos = CGeoPoint( ReceiverPos.x() + R*cos(j*rad) , ReceiverPos.y() + R*sin(j*rad) );
//             scores = PassPosEvaluate::instance()->evaluateFunc(pos, Leader.Pos(), PASS);
//             if ( max_score < scores.front() ) {
//                 max_score = scores.front();
//                 PassPos = pos;
//             }
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(pos, to_string(scores.front()).c_str(), 4);
//         }
//         R = 1200;
//         rad = 3.1415926 / 6;
//         for ( int j = 0 ; j < 12 ; j++ ) {
//             CGeoPoint pos = CGeoPoint( ReceiverPos.x() + R*cos(j*rad) , ReceiverPos.y() + R*sin(j*rad) );
//             scores = PassPosEvaluate::instance()->evaluateFunc(pos, Leader.Pos(), PASS);
//             if ( max_score < scores.front() ) {
//                 max_score = scores.front();
//                 PassPos = pos;
//             }
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(pos, to_string(scores.front()).c_str(), 4);
//         }
//         XboxControl::Instance()->XBox_SetFlag(1, best_car);
//         XboxControl::Instance()->XBox_SetFlag(4, PassPos.x());
//         XboxControl::Instance()->XBox_SetFlag(5, PassPos.y());
//         return PassPos;
//     }
//     return CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);


// //    CGeoPoint x;
// //    if (XBOX_DEBUG) {
// //        for ( int i = 2 ; i < 6 ; i++ ){
// //            for ( int j = -4 ; j < 5 ; j++ ){
// //                x.fill( 1000*i , 1000*j );
// //                std::vector<float> scores = PassPosEvaluate::instance()->evaluateFunc(x, Leader.Pos(), PASS);
// //                float score = scores.front();
// //                GDebugEngine::Instance()->gui_debug_msg(x, to_string(score).c_str(), PASS);
// //            }
// //        }
// //    }
// }

// // copied from ZAttack
// double closeOffsetTime(const CVisionModule* pVision, int robotNum, int bestEnemyNum)
// {
//     const auto& ball = pVision->ball();
//     const auto& me = pVision->ourPlayer(robotNum);
//     const auto& enemy = pVision->theirPlayer(bestEnemyNum);
//     const double closeThread = 300;
//     const double veryCloseThread = 130;
//     double OffsetTime = 0;
//     double deltaTime = -1.0;
//     if (me.RawPos().dist(ball.Pos()) < closeThread && enemy.RawPos().dist(ball.Pos()) > me.RawPos().dist(ball.Pos())) OffsetTime = deltaTime;
//     else OffsetTime = 0;
//     if (me.RawPos().dist(ball.Pos()) < veryCloseThread && enemy.RawPos().dist(ball.Pos()) > veryCloseThread) OffsetTime = deltaTime;
//     return OffsetTime;
// }

// // set subTask for multi
// void CXBox::multiXBox(const CVisionModule* pVision){

// }

// // set subTask for single
// void CXBox::singleXBox(const CVisionModule* pVision){
//     robotNum = task().executor;
//     auto& ball = pVision->ball();
//     auto& me = pVision->ourPlayer(robotNum);
//     int leadNum = MessiDecision::Instance()->leaderNum();
//     int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
//     auto theirTime = ZSkillUtils::instance()->getTheirInterTime(bestEnemyNum);
//     auto ourTime = ZSkillUtils::instance()->getOurInterTime(robotNum);

//     XboxControl::Instance()->XBox_SetFlag(7, (RobotSensor::Instance()->robotMsg[robotNum].flat_kick ? 1 : 0));
//     XboxControl::Instance()->XBox_SetFlag(8, (RobotSensor::Instance()->robotMsg[robotNum].chip_kick ? 1 : 0));

//     frareOn = RobotSensor::Instance()->IsInfraredOn(robotNum);
//     if(frareOn) frareTime = (frareTime > frareTimeMax ? frareTimeMax : frareTime + 1);
//     else frareTime = 0;
//     if(!frareOn) frareOffTime = (frareOffTime > frareTimeMax ? frareTimeMax : frareOffTime + 1);
//     else frareOffTime = 0;

//     double precision = task().player.kickprecision > 0 ? task().player.kickprecision : -1;
//     double power = task().player.rotdir;

//     XBoxControl::xbox_info_ info = XboxControl::Instance()->get_xbox_info(0);
//     CGeoPoint gotoPoint(0, 0);
//     CGeoPoint passPoint(
//                 XboxControl::Instance()->XBox_GetFlag(4),
//                 XboxControl::Instance()->XBox_GetFlag(5)
//                 );
//     CGeoPoint shootPoint(PARAM::Field::PITCH_LENGTH / 2, 0);

//     if (!SINGLE_FORSE_DEFEND && ( ourTime + closeOffsetTime(pVision, robotNum, bestEnemyNum) < theirTime || frareTime > 10 )){

//         if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3600), "XBOX-attacking");

//         gotoPoint = (XboxControl::Instance()->get_xbox_info(0)).wheell;

//         if(frareOn){
//             XboxControl::Instance()->XBox_SetFlag(2, 0);
//             // go with ball
//             if ( gotoPoint.dist(CGeoPoint(0,0)) > 1000 && gotoPoint.dist(CGeoPoint(0,0)) < 20000 ){
//                 taskMode = TaskMode::ZBREAK;
//             } else if ( gotoPoint.dist(CGeoPoint(0,0)) >= 20000 ) {
//                 taskMode = TaskMode::CHASEBALL;
//             }
//             // pass1
//             if( info.keyX || lastTaskMode == TaskMode::PASS1 || nextTaskMode == TaskMode::PASS1){
//                 if ( XboxControl::Instance()->XBox_GetFlag(6) == 0 ) passPoint = pass1Pos(leadNum, pVision);
//                 taskMode = TaskMode::PASS1;
//             }
//             // pass2
//             else if( info.keyY || lastTaskMode == TaskMode::PASS2 || nextTaskMode == TaskMode::PASS2){
//                 if ( XboxControl::Instance()->XBox_GetFlag(6) == 0 ) passPoint = pass2Pos(leadNum, pVision);
//                 taskMode = TaskMode::PASS2;
//             }
//             // shoot
//             if( info.keyA || lastTaskMode == TaskMode::SHOOT){
//                 taskMode = TaskMode::SHOOT;
//             }
//         } else if ( me.Pos().dist(ball.Pos()) > 400 && ( XboxControl::Instance()->XBox_GetFlag(2) == 1 || frareTime > 150 ) ) { //ball must be lost
//             taskMode = TaskMode::FINDBALL;
//         } else {
//             // go to ball
//             taskMode = TaskMode::CHASEBALL;
//             if (XboxControl::Instance()->XBox_GetFlag(0) == 1){
//                 if( info.keyX ) {
//                     nextTaskMode = TaskMode::PASS1;
//                 } else if ( info.keyY ) {
//                     nextTaskMode = TaskMode::PASS2;
//                 }
//             }
//         }



//         lastTaskMode = taskMode;

//         // set XBox_SetFlag is to check if car is running CHASEBALL, this will decide if Leader can be changed
//         if ( taskMode == TaskMode::FINDBALL ) { // now just use zbreak to find ball
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3720), "XBOX-SA-FINDBALL");
//             setSubTask(PlayerRole::makeItGetBallV4(robotNum, 0, me.Pos(), CGeoPoint(task().player.kickpower, task().player.chipkickpower), 0));
//         } else if ( taskMode == TaskMode::ZBREAK ) {
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3720), "XBOX-SA-ZBREAK");
//             setSubTask(PlayerRole::makeItZBreak(robotNum, gotoPoint, power, -1, precision));
//         } else if ( taskMode == TaskMode::CHASEBALL ) {
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3720), "XBOX-SA-CHASEBALL");
//             setSubTask(PlayerRole::makeItChaseBall(robotNum, gotoPoint, 3.1415, 0));
//         } else if ( taskMode == TaskMode::SHOOT) {
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3720), "XBOX-SA-SHOOT");
//             setSubTask(PlayerRole::makeItGetBallV4(robotNum, 1, shootPoint, CGeoPoint(task().player.kickpower, task().player.chipkickpower), 630*10));
//         } else if ( taskMode == TaskMode::PASS1) {
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3720), "XBOX-SA-PASS1");
//             setSubTask(PlayerRole::makeItGetBallV4(robotNum, 1, passPoint, CGeoPoint(task().player.kickpower, task().player.chipkickpower), calcPower(me.Pos(), passPoint, 6300)));
//         } else if ( taskMode == TaskMode::PASS2) {
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3720), "XBOX-SA-PASS2");
//             setSubTask(PlayerRole::makeItGetBallV4(robotNum, 1, passPoint, CGeoPoint(task().player.kickpower, task().player.chipkickpower), calcPower(me.Pos(), passPoint, 6300)));
//         } else if ( taskMode == TaskMode::NO_TASK) {
//             if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3720), "XBOX-SA-NO_TASK");
//             setSubTask(PlayerRole::makeItChaseBall(robotNum, CGeoPoint(0, 0), 3.1415, 0));
//         }

//         if (taskMode == TaskMode::FINDBALL || taskMode == TaskMode::CHASEBALL){
//             XboxControl::Instance()->XBox_SetFlag(0, 1);
//         } else {
//             XboxControl::Instance()->XBox_SetFlag(0, 0);
//         }

//         if ( taskMode == TaskMode::PASS1 || taskMode == TaskMode::PASS2 ) {
//             XboxControl::Instance()->XBox_SetFlag(6, 1);
//             nextTaskMode = TaskMode::NO_TASK;
//         } else {
//             XboxControl::Instance()->XBox_SetFlag(6, 0);
//         }

//     }else{
//         if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3600), "XBOX-defending");
//         XboxControl::Instance()->XBox_SetFlag(0, 1);

//         gotoPoint = CGeoPoint(XboxControl::Instance()->wlX(0)/16 + me.Pos().x(), XboxControl::Instance()->wlY(0)/16 + me.Pos().y());
//         taskMode = TaskMode::SIMPLECONTROL;


//         if (XBOX_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 3720), "XBOX-SD-SIMPLECONTROL");
//         setSubTask(PlayerRole::makeItGoto(robotNum, gotoPoint, (gotoPoint - me.RawPos()).dir(), PlayerStatus::RUSH));
// //        setSubTask(PlayerRole::makeItGetBallV4(robotNum, 1, me.Pos(), CGeoPoint(task().player.kickpower, task().player.chipkickpower), 630*10));
//     }

//     if (XBOX_DEBUG) {
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 2160), QString("XBOX-S-LeaderNum[%1]").arg(leadNum).toLatin1(), 4);
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 2280), QString("XBOX-S-robotNum[%1]").arg(robotNum).toLatin1(), 4);
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 2400), QString("XBox_GetFlag(2)[%1]").arg(XboxControl::Instance()->XBox_GetFlag(2)).toLatin1(), 4);
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 2520), QString("XBOX-PassPoint(%1, %2)").arg(passPoint.x()).arg(passPoint.y()).toLatin1(), 4);
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 2640), QString("XBox-lastTaskMode %1").arg(int(lastTaskMode)).toLatin1(), 4);
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 2760), QString("XBox-taskMode %1").arg(int(taskMode)).toLatin1(), 4);
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 2880), QString("XBox-nextTaskMode %1").arg(int(nextTaskMode)).toLatin1(), 4);
//     }
// }



// void::CXBox::plan(const CVisionModule* pVision){

//     initXBox();

//     if (mulplayer){
//         multiXBox(pVision);
//     } else {
//         singleXBox(pVision);
//     }

//     if (XBOX_DEBUG) {
//         string debug_msg;
//         for (int i = 0 ; i < XboxControl::Instance()->XBox_num() ; i++ ){
//             debug_msg = to_string(i) +
//                     " wx: " + to_string( XboxControl::Instance()->wlX(i) ) +
//                     " wy: " + to_string( XboxControl::Instance()->wlY(i) ) +
//                     " A: " + to_string( XboxControl::Instance()->bnA(i) ) +
//                     " B: " + to_string( XboxControl::Instance()->bnB(i) ) +
//                     " X: " + to_string( XboxControl::Instance()->bnX(i) ) +
//                     " Y: " + to_string( XboxControl::Instance()->bnY(i) );
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-350 * (i+6)), debug_msg.c_str(), 4);
//         }

//         //single
//         CGeoPoint startPoint = pVision->ourPlayer(task().executor).RawPos();
//         CGeoPoint endPoint(startPoint.x()+XboxControl::Instance()->wlX(0)/16, startPoint.y()+XboxControl::Instance()->wlY(0)/16);
//         GDebugEngine::Instance()->gui_debug_line(startPoint, endPoint, 4);
//     }

//     return CStatedTask::plan(pVision);
// }

// CPlayerCommand* CXBox::execute(const CVisionModule *pVision){
//     if (subTask()) return subTask()->execute(pVision);
//     return nullptr;
// }



// /*
// chh: 2022.10.11 can manage multiple xbox massage and display in debugEngine
// chh: 2022.10.12 improve the struct of xboxes state, improve debug message, remove codes of no use, start to do some control
// chh: 2022.10.13 finished go_with_ball, next will try shoot
// chh: 2022.10.26 move udp and xbox_massage to xbox_control module, finished in one day
// chh: 2022.11.7  this file has been moved here from kun2_game pro, and now the code can be watched by git
// chh: 2022.11.8  remove some old code that has been //ed
// chh: 2022.11.8  add XBOX_DEBUG variable to switch debug in both cpp and lua (set flag[3] to 0 or 1)
// */

