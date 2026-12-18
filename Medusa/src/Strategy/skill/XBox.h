// #ifndef CXBOX_H
// #define CXBOX_H
// #include <skill/PlayerTask.h>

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
//     void initXBox();
//     void multiXBox(const CVisionModule* pVision);
//     void singleXBox(const CVisionModule* pVision);
//     int calcPower(CGeoPoint P1, CGeoPoint P2, int max);
//     CGeoPoint pass1Pos(int leader, const CVisionModule* pVision);
//     CGeoPoint pass2Pos(int leader, const CVisionModule* pVision);

// private:
//     int mulplayer = 0;
//     int robotNum = -1;
//     int frareOn = 0;
//     int frareTime = 0;
//     int frareOffTime = 0;
//     const int frareTimeMax = 1000;
// };

// #endif // CXBOX_H

