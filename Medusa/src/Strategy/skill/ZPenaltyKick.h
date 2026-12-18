#ifndef CZPENALTYKICK_H
#define CZPENALTYKICK_H
// header files
#include <skill/PlayerTask.h>
#include <iostream>
#include <string>
#include <chrono>
//文件存储数据以及读取格式
typedef struct Data
{
    bool theirKeeperComeOut;
    bool theyThreatenAndCower;
    bool achieveGoal;
};
//点球的参数
typedef struct PenaltyParams
{
    double zgetPower;
    double zgetAngle;
    double selfPassPower;
    double smallZGETPower;
    double shootLine;
    double forceChipTime;
};
//点球的模式
typedef enum {
    NORMAL = 1,
    SMALLZGET_CHIP = 2,
    DELAY_CHIP_SHOOT = 3,
}penaltyModes;

class CZPenaltyKick : public CStatedTask {
public:
    CZPenaltyKick();
    virtual void plan(const CVisionModule* pVision);
    virtual bool isEmpty() const { return false; }
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
protected:
    virtual void toStream(std::ostream& os) const { os << "Skill: ZPenaltyKick\n" << std::endl; }
private:
    double getChipPower();
    bool keeperComeOut();
    bool needChip();
    bool needShoot();
    bool readData();
    void judgePenaltyCycle();
    void recordData();
    void clearData();
    void machineLearning();
    void setModeTask(penaltyModes mode, PenaltyParams param);
    void judgePenaltyMode();
    void adjustParams();
    void showDebug();
    int robotNum;
    int keeperNum;
    int penaltyCycle; //当前踢点球的轮数
    bool isFirstTime;
    bool startPenaltyKick;
    bool penaltyOver;
    bool inPenaltyCycle;
    bool preparePenalty;
    bool theirKeeperComeOut;  //对方守门员是否出击
    bool theyThreatenAndCower;
    bool achieveGoal;
    bool firstZGET;
    bool finishOutput;
    bool timerStarted;
    bool newCycle;
    double shootLine;     //我方射门线
    double zgetPower;  // 第一脚zget触球的力度
    double zgetAngle;  // 第一脚zget触球的角度
    double selfPassPower; //自传的力度
    double smallZGETPower; //小zget的力度，用于小zget加挑球的点球
    double forceChipTime; //超过该时间，强行进行挑起射门
    std::chrono::time_point<std::chrono::steady_clock> startTime; //计时器开始时间
    penaltyModes penaltyMode;
    penaltyModes lastMode;
    PenaltyParams params;
    CGeoPoint ZGETPos;  // 第一脚zget触球的位置
    Data data[20];
    std::string currentRefereeMsg;
    std::string lastRefereeMsg;
};

#endif // CZPenaltyKick_H
