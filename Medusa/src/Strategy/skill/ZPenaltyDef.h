#ifndef CZPENALTYDEF_H
#define CZPENALTYDEF_H

#include <skill/PlayerTask.h>
#include <iostream>
#include <string>
#include <chrono>
typedef struct DataDef
{
    bool theyCanChip;
    bool threatenAndCowerSucceed;
    bool defSucceed;
};
typedef struct PenaltyDefParams
{

};
typedef enum {
    THREATEN_COWER = 1,
    DIRECT_COMEOUT = 2,
    ZGOALIE = 3,
    DELAY_COMEOUT = 4,
}penaltyDefModes;
class CZPenaltyDef : public CStatedTask{
public:
    CZPenaltyDef();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
protected:
    virtual void toStream(std::ostream& os) const { os << "Goalie 2018"; }
private:
    bool readData();
    void recordData();
    void clearData();
    void machineLearning();
    void showDebug();
    void judgePenaltyDefCycle();
    void judgePenaltyDefMode();
    void adjustParams();
    void setModeTask(penaltyDefModes mode, PenaltyDefParams param);
    void judgeChip();
    bool isBallInOurGoal();
    void updateModeResult();
    penaltyDefModes nextMode(penaltyDefModes mode);
    double distDiff;
    int kickerNum;
    int keeperNum;
    int penaltyDefCycle;
    bool isFirstTime;
    bool startPenaltyDef;
    bool penaltyDefOver;
    bool inPenaltyDefCycle;
    bool directComeOut;
    bool theyChip;
    bool theyCanChip;
    bool theyChipWhenThreaten;
    bool threatenAndCower;
    bool prepareDef;
    bool timerStarted;
    bool defSucceed;
    bool isThreatening;
    bool isCowering;
    bool threatenOver;
    bool cowerOver;
    bool newCycle;
    bool theyCantChip;
    bool lastPenaltyConceded;
    bool hasPenaltyResult;
    std::chrono::time_point<std::chrono::steady_clock> startTime; //计时器开始时间
    penaltyDefModes defMode;
    penaltyDefModes lastMode;
    penaltyDefModes resultMode;
    PenaltyDefParams params;
    DataDef data[20];
    int modeSuccess[5];
    int modeConcede[5];
    std::string currentRefereeMsg;
    std::string lastRefereeMsg;

};

#endif 
