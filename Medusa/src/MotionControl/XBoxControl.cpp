// #include "XBoxControl.h"
// #include "GDebugEngine.h"

// #include <sys/socket.h>
// #include <netinet/in.h>
// #include <arpa/inet.h>

// #include <thread>

// namespace {
//     std::thread* xboxThread = nullptr;
// }

// XBoxControl::XBoxControl()
// {
//     initXBoxMsg();
// }

// XBoxControl::~XBoxControl(void)
// {
//     delete xboxThread;
//     xboxThread = nullptr;
// }

// void XBoxControl::startReceiveThread()
// {
//     xboxThread = new std::thread([=] {receiveXBoxMsg();});
//     xboxThread->detach();
// }

// bool XBoxControl::bindAddr(int sockfd, char* ip_str, uint16_t port)
// {
//     uint32_t ip = inet_addr(ip_str);
//     struct sockaddr_in addr;
//     addr.sin_family = AF_INET;
//     addr.sin_port = port;
//     addr.sin_addr.s_addr = ip;
//     int ret = bind(sockfd,(sockaddr*)&addr,sizeof(addr));
//     if(ret < 0) return false;
//     return true;
// }

// void XBoxControl::initXBoxMsg()
// {
//     sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
//     if(sockfd < 0) {
//         qDebug() << "xbox socket error : sockfd";
//         return ;
//     }
//     port = XBOX_PORT;
//     ip_str = (char*)XBOX_IP;
//     if(!bindAddr(sockfd, ip_str, port)){
//         qDebug() << "xbox socket error : bindAddr";
//         return ;
//     }
// //    qDebug() << "xbox socket init successfully";
// }

// void XBoxControl::receiveXBoxMsg()
// {
//     while(1){
//         char buf[1024] = { 0 };
//         struct sockaddr_in src_addr;  //出参,地址信息结构体
//         socklen_t addr_len = sizeof(src_addr);//地址信息长度
//         // 2. receive udp massage and save to buf[]
//         ssize_t recv_size = recvfrom(sockfd, buf, 200, 0, (struct sockaddr*)&src_addr, &addr_len);

//         if(recv_size < 0) qDebug() << "xbox receive error : recv_size";
// //        else qDebug() << buf;

//         if(buf[1]){
//              istringstream ss(buf);
//              ss >> key_info.name >> key_info.type >> key_info.id >> key_info.value;
//              cout << "e: " << key_info.name << " EV: " << key_info.type << " num: " << key_info.id << " value: " << key_info.value << endl;
//              int xbox_num = get_xbox_num(key_info.name);
//              if(key_info.type == "EV_ABS" && key_info.id <= 1){
//                  if (key_info.id == 0) xbox_info[xbox_num].wheell.setX(key_info.value);
//                  if (key_info.id == 1) xbox_info[xbox_num].wheell.setY(-key_info.value);
//                  // xbox Y is similar to Athena -Y
//              }else if(key_info.type == "EV_KEY"){
//                  switch (key_info.id) {
//                      case 304: xbox_info[xbox_num].keyA = key_info.value; break;
//                      case 305: xbox_info[xbox_num].keyB = key_info.value; break;
//                      case 307: xbox_info[xbox_num].keyX = key_info.value; break;
//                      case 308: xbox_info[xbox_num].keyY = key_info.value; break;
//                  }
//              }
// //             string debug_msg;
// //             for (int i = 0 ; i < XBOX_MAX_NUM ; i++ ){
// //                 if (xboxs[i][0]){
// //                     debug_msg = xboxs[i] +
// //                             " wx: " + to_string(xbox_info[i].wheell.x()) +
// //                             " wy: " + to_string(xbox_info[i].wheell.y()) +
// //                             " A: " + to_string(xbox_info[i].keyA) +
// //                             " B: " + to_string(xbox_info[i].keyB) +
// //                             " X: " + to_string(xbox_info[i].keyX) +
// //                             " Y: " + to_string(xbox_info[i].keyY);
// //                     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-150 * (i+6)), debug_msg.c_str(), 4);
// //                 }
// //             }
//         }
//     }
// }

// //给每个xbox分配一个单独的编号
// int XBoxControl::get_xbox_num(string xbox_name)
// {
//     int i;
//     for ( i = 0 ; i < XBOX_MAX_NUM ; i++ ) {
//         if (xboxs[i] == xbox_name) break;
//         else if (xboxs[i] == ""){
//             xboxs[i] = xbox_name;
//             xbox_num = i+1;
//             qDebug() << xbox_num;
//             break;
//         }
//         if (i == XBOX_MAX_NUM) {
//             i = -1;
//             break;
//         }
//     }
//     return i;
// }


// XBoxControl::xbox_info_ XBoxControl::get_xbox_info(int num){
//     return xbox_info[num];
// }
// int XBoxControl::wlX(int num){
//     return xbox_info[num].wheell.x();
// }
// int XBoxControl::wlY(int num){
//     return xbox_info[num].wheell.y();
// }
// int XBoxControl::wrX(int num){
//     return xbox_info[num].wheelr.x();
// }
// int XBoxControl::wrY(int num){
//     return xbox_info[num].wheelr.y();
// }
// int XBoxControl::btL(int num){
//     return xbox_info[num].buttonl;
// }
// int XBoxControl::btR(int num){
//     return xbox_info[num].buttonr;
// }
// int XBoxControl::bnA(int num){
//     return xbox_info[num].keyA;
// }
// int XBoxControl::bnB(int num){
//     return xbox_info[num].keyB;
// }
// int XBoxControl::bnX(int num){
//     return xbox_info[num].keyX;
// }
// int XBoxControl::bnY(int num){
//     return xbox_info[num].keyY;
// }
// int XBoxControl::XBox_num(){
//     return xbox_num;
// }
// int XBoxControl::XBox_GetFlag(int num){
//     return XboxFlag[num];
// }
// void XBoxControl::XBox_SetFlag(int num, int value){
//     XboxFlag[num] = value;
// }
// //struct xbox_info XBoxControl::get_xbox_info(int num){

// //}

// /*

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


// #define PORT 19999
// #define IP "127.0.0.1" //define IP as a string!!!

// enum class TaskMode{
//     ZBREAK,
//     CHASEBALL,
//     SHOOT,
//     PASS,
//     NO_TASK
// };
// auto taskMode = TaskMode::NO_TASK;
// auto lastTaskMode = TaskMode::NO_TASK;
// const CVisionModule* _pVision;

// CXBox::CXBox()
// {
//     sockfd = getSocket();
//     port = PORT;
//     ip_str = (char*)IP;
//     binded = 0;
//     mulplayer = 0;
//     qDebug() << "Initializing CXBox...";
// }

// // utils for socket
// int CXBox::getSocket()
// {
//     int sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
//     if(sockfd < 0)
//     {
//         perror("socket");
//         return -1;
//     }
//     return sockfd;
// }

// bool CXBox::bindAddr(int sockfd, char* ip_str, uint16_t port)
// {
//     uint32_t ip = inet_addr(ip_str);
//     struct sockaddr_in addr;
//     addr.sin_family = AF_INET;
//     addr.sin_port = port;
//     addr.sin_addr.s_addr = ip;
//     int ret = bind(sockfd,(sockaddr*)&addr,sizeof(addr));
//     if(ret < 0)
//     {
//         perror("bind");
//         return false;
//     }
//     return true;
// }

// int CXBox::get_event_num(string event_name)
// {
//     int i;
//     for ( i = 0 ; i < 16 ; i++ ) {
//         if (events[i] == event_name) break;
//         else if (events[i] == ""){
//             events[i] = event_name;
//             break;
//         }
//         if (i == 16) {
//             i = -1;
//             break;
//         }
//     }
//     return i;
// }

// // the inner function to get udp message
// void CXBox::interactClient()
// {
//     // 1. initialize the params
//     char buf[1024] = { 0 };
//     struct sockaddr_in src_addr;  //出参,地址信息结构体
//     socklen_t addr_len = sizeof(src_addr);//地址信息长度
//     // 2. receive udp massage and save to buf[]
//     recvfrom(sockfd, buf, 200, 0, (struct sockaddr*)&src_addr, &addr_len);
//     // 3. if get the massage ...
//     if(buf[1]){
//          istringstream ss(buf);
//          ss >> key_info.name >> key_info.type >> key_info.id >> key_info.value;
//          // Q_debug
//          cout << "e: " << key_info.name << " EV: " << key_info.type << " num: " << key_info.id << " value: " << key_info.value << endl;
//          int event_num = get_event_num(key_info.name);
//          if(key_info.type == "EV_ABS" && key_info.id <= 1){
//              if (key_info.id == 0) xbox_info[event_num].wheell.setX(key_info.value);
//              if (key_info.id == 1) xbox_info[event_num].wheell.setY(-key_info.value);
//          }else if(key_info.type == "EV_KEY"){
//              switch (key_info.id) {
//                  case 304: xbox_info[event_num].keyA = key_info.value; break;
//                  case 305: xbox_info[event_num].keyB = key_info.value; break;
//                  case 307: xbox_info[event_num].keyX = key_info.value; break;
//                  case 308: xbox_info[event_num].keyY = key_info.value; break;
//              }
//          }

//     }

// }

// // thread to get udp message
// void* threadCycle(void *box) {
//     CXBox* bbox = static_cast<CXBox*> (box);
//     while(1){
//         bbox->interactClient();
//     }
// }

// // thread for async debug message
// void* print_info(void *box) {
//     CXBox* bbox = static_cast<CXBox*> (box);
//     while(1) {
//         bbox->xbox_debug_info(_pVision);
//     }
// }

// // for async debug message
// void CXBox::xbox_debug_info(const CVisionModule* pVision){
//     for (int i = 0 ; i < 1 ; i++ ){
//         if (events[i][0]){
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), QString("robotNum[%1]").arg(((long)(this))).toLatin1(), 4);
//             CGeoPoint startPoint = pVision->ourPlayer(robotNum).RawPos();
//             CGeoPoint endPoint(startPoint.x()+xbox_info[i].wheell.x()/16, startPoint.y()+xbox_info[i].wheell.y()/16);
//             GDebugEngine::Instance()->gui_debug_line(startPoint, endPoint, i);
//             GDebugEngine::Instance()->gui_debug_msg(endPoint, QString("[%1]wheell").arg(i).toLatin1(), i);
//         }
//     }
//     usleep(1000);
// }

// // for sync debug messages
// void CXBox::xbox_debug_msg() {
//     string debug_msg;
//     for (int i = 0 ; i < 16 ; i++ ){
//         if (events[i][0]){
//             debug_msg = events[i] +
//                     " wx: " + to_string(xbox_info[i].wheell.x()) +
//                     " wy: " + to_string(xbox_info[i].wheell.y()) +
//                     " A: " + to_string(xbox_info[i].keyA) +
//                     " B: " + to_string(xbox_info[i].keyB) +
//                     " X: " + to_string(xbox_info[i].keyX) +
//                     " Y: " + to_string(xbox_info[i].keyY);
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-150 * (i+6)), debug_msg.c_str());
//         }
//     }
// }

// //this function only execute once to ensure udp bind
// void CXBox::initXBox(){
//     if(!bindAddr(sockfd, ip_str, port)){
//         qDebug() << "bindAddr error";
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), "bindAddr error");
//     }

//     pthread_t ptid;
//     pthread_attr_t attr;
//     pthread_attr_init(&attr);
//     pthread_attr_setdetachstate(&attr,PTHREAD_CREATE_DETACHED);
//     pthread_create(&ptid, &attr, threadCycle, this);

//     // debug message thread
//     pthread_t ptid1;
//     pthread_attr_t attr1;
//     pthread_attr_init(&attr1);
//     pthread_attr_setdetachstate(&attr1,PTHREAD_CREATE_DETACHED);
//     pthread_create(&ptid1, &attr1, print_info, this);

//     qDebug() << "binded";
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

// CGeoPoint getSecondNearToBallPlayerPos(int leader, const CVisionModule* pVision){
//     for ( int i = 15 ; i > 0 ; i-- ){
//         if ( i == leader) continue;
//         const PlayerVisionT& player = pVision->ourPlayer(i);
//         if ( player.Pos().x() == -999999 ) continue;
//         cout << player.Pos().x() << endl;
//         return player.Pos();
//     }
// }

// // set subTask for multi
// void CXBox::multiXBox(const CVisionModule* pVision){

// }

// // set subTask for single
// void CXBox::singleXBox(const CVisionModule* pVision){
//     robotNum = task().executor;
//     int leadNum = MessiDecision::Instance()->leaderNum();
// //    int leadNum = task().executor;
// //    int robotNum = MessiDecision::Instance()->leaderNum();
//     int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
//     auto theirTime = ZSkillUtils::instance()->getTheirInterTime(bestEnemyNum);
//     auto ourTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
//     bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
//     int fraredOn = 0;
//     const int maxFrared = 100;
//     if(frared) fraredOn = (fraredOn > maxFrared ? maxFrared : fraredOn + 1);
//     else fraredOn = 0;

//     double precision = task().player.kickprecision > 0 ? task().player.kickprecision : -1;
//     double power = task().player.rotdir;

//     CGeoPoint gotoPoint(0, 0);
//     CGeoPoint passPoint(0, 0);
//     CGeoPoint shootPoint(PARAM::Field::PITCH_LENGTH / 2, 0);

//     if (ourTime + closeOffsetTime(pVision, robotNum, bestEnemyNum) < theirTime || fraredOn > 10){
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,0), "XBOX-attacking");
//         if (events[0] != ""){
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-100), "XBOX-havexbox");
//             // move with balllast
//             gotoPoint = xbox_info[0].wheell;
// //            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,800), "XBOX-SA-CONTROLING", 4);
//             if ( xbox_info[0].wheell.dist(CGeoPoint(0,0)) > 1000 && xbox_info[0].wheell.dist(CGeoPoint(0,0)) < 20000 ){
//                 taskMode = TaskMode::ZBREAK;
//             } else if ( xbox_info[0].wheell.dist(CGeoPoint(0,0)) >= 20000 ) {
//                 taskMode = TaskMode::CHASEBALL;
//             }


//             if(frared){
//                 // shoot
//                 if( xbox_info[0].keyA || lastTaskMode == TaskMode::SHOOT){
//                     taskMode = TaskMode::SHOOT;
//                 }
//                 // pass
//                 if( xbox_info[0].keyX || lastTaskMode == TaskMode::PASS){
//                     passPoint = getSecondNearToBallPlayerPos(leadNum, pVision);
// //                    robotNum = MessiDecision::Instance()->leaderNum();
//                     taskMode = TaskMode::PASS;
//                 }
//             }
//         }

//         lastTaskMode = taskMode;

//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1500), QString("XBOX-S-LeaderNum[%1]").arg(leadNum).toLatin1(), 4);
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1600), QString("XBOX-S-robotNum[%1]").arg((long)(this)).toLatin1(), 4);
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1700), QString("X [%1] Y [%2]").arg(xbox_info[0].wheell.x()).arg(xbox_info[0].wheell.y()).toLatin1(), 4);

//         if ( taskMode == TaskMode::ZBREAK ) {
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,100), "XBOX-SA-ZBREAK");
//             setSubTask(PlayerRole::makeItZBreak(robotNum, gotoPoint, power, -1, precision));
//         } else if ( taskMode == TaskMode::CHASEBALL ) {
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,100), "XBOX-SA-CHASEBALL");
//             setSubTask(PlayerRole::makeItChaseBall(robotNum, gotoPoint, 3.1415, 0));
//         } else if ( taskMode == TaskMode::SHOOT) {
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,100), "XBOX-SA-SHOOT");
//             setSubTask(PlayerRole::makeItGetBallV4(robotNum, 1, shootPoint, CGeoPoint(task().player.kickpower, task().player.chipkickpower), 630*10));
//         } else if ( taskMode == TaskMode::PASS) {
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,100), "XBOX-SA-PASS");
//             setSubTask(PlayerRole::makeItGetBallV4(robotNum, 1, passPoint, CGeoPoint(task().player.kickpower, task().player.chipkickpower), 630*10));
//         } else if ( taskMode == TaskMode::NO_TASK) {
//             GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,100), "XBOX-SA-NO_TASK");
//             setSubTask(PlayerRole::makeItChaseBall(robotNum, CGeoPoint(0, 0), 3.1415, 0));
//         }
//     }else{
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,0), "XBOX-defending");
//     }

//     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1000), QString("XBOX-S-LeaderNum[%1]").arg(leadNum).toLatin1(), 4);
//     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1100), QString("XBOX-S-robotNum[%1]").arg(robotNum).toLatin1(), 4);
// }


// void::CXBox::plan(const CVisionModule* pVision){
//     if(!binded){
//         initXBox();
//         _pVision = pVision;
//         binded = 1;
//     }
// //    xbox_debug_msg();

//     if (mulplayer){
//         multiXBox(pVision);
//     } else {
//         singleXBox(pVision);
//     }

//     return CStatedTask::plan(pVision);
// }

// CPlayerCommand* CXBox::execute(const CVisionModule *pVision){
//     if (subTask()) return subTask()->execute(pVision);
//     return nullptr;
// }



// */
