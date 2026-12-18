// #ifndef XBOXCONTROL_H
// #define XBOXCONTROL_H

// #include <string>
// #include <skill/PlayerTask.h>
// #include "singleton.h"
// using namespace std;

// #define XBOX_IP "127.0.0.1"
// #define XBOX_PORT 19999
// #define XBOX_MAX_NUM 16

// class XBoxControl
// {
// public:
//     XBoxControl();
//     ~XBoxControl(void);
//     void startReceiveThread();

//     typedef struct xbox_info__ { // last key infomation of the state of each xbox
//         CGeoPoint wheell;
//         CGeoPoint wheelr;
//         int buttonl = 0;
//         int buttonr = 0;
//         int vbuttonl = 0;
//         int vbuttonr = 0;
//         int keyA = 0;
//         int keyB = 0;
//         int keyX = 0;
//         int keyY = 0;
//     } xbox_info_;

//     xbox_info_ get_xbox_info(int num);
//     int wlX(int num);
//     int wlY(int num);
//     int wrX(int num);
//     int wrY(int num);
//     int btL(int num);
//     int btR(int num);
//     int bnA(int num);
//     int bnB(int num);
//     int bnX(int num);
//     int bnY(int num);

//     int XBox_num();
//     int XBox_GetFlag(int num);
//     void XBox_SetFlag(int num, int value);

// private:
//     void initXBoxMsg();
//     void receiveXBoxMsg();
//     bool bindAddr(int sockfd, char* ip_str, uint16_t port);
//     int get_xbox_num(string xbox_name);

//     int sockfd = 0;
//     uint16_t port;
//     char *ip_str;


//     struct key_info { //every received message
//         string name = "";
//         string type = "";
//         int id = 0;
//         int value = 0;
//     } key_info;
//     string xboxs[XBOX_MAX_NUM]; // map of the id of each xbox to a certain number i
//     int xbox_num = 0;

//     xbox_info_ xbox_info[XBOX_MAX_NUM];

//     int XboxFlag[64] = { 0 };

// };

// /*****************************************************************************************/
// // usage of XboxFlag[]
// // XboxFlag[0] is used for CHASSBALL task in XBox.cpp, if CHASSBALL then [0] = 1
// // XboxFlag[1] is used for passNum in XBox.cpp, which is the pass ball target car number
// // XboxFlag[2] is used for control ball state, if [2]=0, ball is being passing, [2]=1, ball is under control
// // XboxFlag[3] is used for lua debug, [3] == 1, then debug on, == 0 then debug off
// // XboxFlag[4] and
// // XboxFlag[5] is used for PassPoint(x, y), in lua receiver will try to go to this point
// // XboxFlag[6] is used for lock receiver and passpos in pass1 or pass2 state when [6] == 1
// // XboxFlag[7] is used for get flat_kick flag of robotsensor
// // XboxFlag[8] is used for get chip_kick flag of robotsensor
// /*****************************************************************************************/

// typedef NormalSingleton<XBoxControl> XboxControl;
// #endif // XBOXCONTROL_H

// /*

//   chh 2022-10-26: moved from XBox module, now this module is similar to vision module

// */


// /*

// #ifndef CXBOX_H
// #define CXBOX_H
// #include <skill/PlayerTask.h>

// //#include <sys/types.h>
// //#include <sys/socket.h>
// //#include <netinet/in.h>
// //#include <arpa/inet.h>

// using namespace std;

// class CXBox: public CStatedTask
// {
// public:
//     CXBox();
//     virtual void plan(const CVisionModule* pVision);
//     virtual CPlayerCommand * execute(const CVisionModule *pVision);
//     virtual bool isEmpty() const {
//         return false;
//     }
//     int getSocket();
//     bool bindAddr(int sockfd, char* ip_str, uint16_t port);
//     void interactClient();
//     void xbox_debug_info(const CVisionModule* pVision);
//     void xbox_debug_msg();
//     int get_event_num(string event_name);
//     void initXBox();

//     void multiXBox(const CVisionModule* pVision);
//     void singleXBox(const CVisionModule* pVision);

// private:
//     int binded;
//     uint16_t port;
//     char *ip_str;
//     int sockfd;
//     int mulplayer;
//     struct key_info { //every received message
//         string name;
//         string type;
//         int id;
//         int value;
//     } key_info;
//     string events[16]; // map of the id of each xbox to a certain number i
//     struct xbox_info { // last key infomation of the state of each car
//         CGeoPoint wheell;
//         CGeoPoint wheelr;
//         int buttonl = 0;
//         int buttonr = 0;
//         int vbuttonl = 0;
//         int vbuttonr = 0;
//         int keyA = 0;
//         int keyB = 0;
//         int keyX = 0;
//         int keyY = 0;
//     } xbox_info[16];
//     int robotNum;


// };

// #endif // CXBOX_H





// /*
// class CXBox
// {
// public:
//     CXBox();
// };

// #endif // CXBOX_H


// #ifndef SELFPASS_H
// #define SELFPASS_H
// #include <skill/PlayerTask.h>
// class CSelfPass: public CStatedTask
// {
// public:
//     CSelfPass();
//     virtual void plan(const CVisionModule* pVision);
//     virtual CPlayerCommand * execute(const CVisionModule *pVision);
//     virtual bool isEmpty() const {
//         return false;
//     }
//     CGeoPoint generateRandomPos(const CVisionModule* pVision);
//     CGeoPoint generateCandiPos(const CVisionModule* pVision);
//     CGeoPoint getSelfPassPos() { return next_pos; }
//     double getSelfPassQ() { return next_q; }

// private:
//     CGeoPoint final_pos, next_pos;
//     double final_angle, next_angle;
//     double next_q;
//     bool replan_flag;
//     int last_cycle;
// };
// #endif // SELFPASS_H


// */


