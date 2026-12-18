#include "ZPenaltyKick.h"
#include "GDebugEngine.h"
#include <VisionModule.h>
#include "RobotSensor.h"
#include "skill/Factory.h"
#include "ControlModel.h"
#include <utils.h>
#include <DribbleStatus.h>
#include <ControlModel.h>
#include "TaskMediator.h"
#include "SkillUtils.h"
#include "WorldModel.h"
#include "ShootModule.h"
#include "CUDAModule/CUDAModule.h"
#include "kickregulation.h"
#include "messidecisionnew.h"
#include <fstream>
#include <cmath>


//初始化
CZPenaltyKick::CZPenaltyKick(){
    
    zgetAngle = 0.3; 
    zgetPower = 1800;
    firstZGET = true;
    shootLine = 2200;
    selfPassPower = 500;
    penaltyCycle = 0;
    finishOutput = false;
    startPenaltyKick = false;
    penaltyOver = false;
    inPenaltyCycle = false;
    preparePenalty = false;
    smallZGETPower = 500;
    forceChipTime = 7.5;
    newCycle = false;
    params.selfPassPower = selfPassPower;
    params.shootLine = shootLine;
    params.zgetAngle = zgetAngle;
    params.zgetPower = zgetPower;
    params.smallZGETPower = smallZGETPower;
    clearData();   //第一次构造，清空记录点球数据的文件
    ZSS::ZParamManager::instance()->loadParam(params.zgetAngle, "Penalty/zgetAngle", 0.2);
    ZSS::ZParamManager::instance()->loadParam(params.zgetPower, "Penalty/zgetPower", 1800);
    ZSS::ZParamManager::instance()->loadParam(params.shootLine, "Penalty/shootLine", 2000);
    ZSS::ZParamManager::instance()->loadParam(params.selfPassPower, "Penalty/selfPassPower", 500);
    ZSS::ZParamManager::instance()->loadParam(params.forceChipTime, "Penalty/forceChipTime", 7.5);

}

//规划函数
void CZPenaltyKick::plan(const CVisionModule* pVision) {
    //判断当前处于踢点球的哪一个阶段、第几轮点球
    judgePenaltyCycle();
    //读取记录的点球数据
    readData();
    //我方踢点球的人
    robotNum = task().executor;
    //判断对方守门员
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(vision->theirPlayer(i).Valid() && Utils::InTheirPenaltyArea(vision->theirPlayer(i).Pos(), 0)){
            keeperNum = i;
            break;
        }
    }
    //开始规划
    //准备，没normalstart
    if(preparePenalty){
        setSubTask(PlayerRole::makeItStaticGetBallNew(robotNum, params.zgetAngle, CVector(0,0), PlayerStatus::DODGE_BALL, 12, CMU_TRAJ));
    }
    //normalStart
    else if(startPenaltyKick){
        //开启计时器
        if(timerStarted){
            startTime = std::chrono::steady_clock::now();
            timerStarted = false;
        }
        //学习经验
        machineLearning();
        //分配Task
        setModeTask(penaltyMode, params);
    }
    //点球结束,记录数据
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 600), QString("penaltyOver %1").arg(penaltyOver).toLatin1(), 2);      
    if(penaltyOver){
        recordData();
    }
    //打印调试信息
    showDebug();
    return CStatedTask::plan(pVision);
}

CPlayerCommand* CZPenaltyKick::execute(const CVisionModule* pVision) {
    if (subTask()) {
        return subTask()->execute(pVision);
    }
    return nullptr;
}

bool CZPenaltyKick::keeperComeOut(){
    if(fabs(vision->theirPlayer(keeperNum).Pos().y()) <= 1800 && vision->theirPlayer(keeperNum).Pos().x() > 4200){
        return false;
    }
    else{
        data[penaltyCycle - 1].theirKeeperComeOut = true;
        theirKeeperComeOut = true;
        return true;
    }
}

bool CZPenaltyKick::needChip(){
    if(keeperComeOut() && !Utils::InTheirPenaltyArea(vision->theirPlayer(keeperNum).Pos(), 700)){
        return true;
    }
    else{
        return false;
    }

}
bool CZPenaltyKick::needShoot(){
    if(vision->ourPlayer(robotNum).Pos().x() > shootLine && Utils::InTheirPenaltyArea(vision->theirPlayer(keeperNum).Pos(), 0)){
        return true;
    }
    else{
        return false;
    }
}

//清空记录点球数据的文件
void CZPenaltyKick::clearData() {
    std::ofstream outFile("record/penaltyKick.txt");
    outFile.close();
}


//记录点球数据
void CZPenaltyKick::recordData(){    //读取数据，若空白
    std::ofstream outFile("record/penaltyKick.txt", std::ios::app);

    if (!outFile) {
        std::cerr << "Unable to open file for writing.";
        return;
    }
    outFile << "theirKeeperComeOut: " << theirKeeperComeOut << "\n";
    outFile << "theyThreatenAndCower: " << theyThreatenAndCower << "\n";
    outFile << "achieveGoal: " << achieveGoal << "\n";
    outFile.close();
}

//从第二次点球开始，读取记录的点球数据
bool CZPenaltyKick::readData(){
    std::ifstream inFile("record/penaltyKick.txt");
    int index = 1;
    if (inFile.peek() == std::ifstream::traits_type::eof()) {
        // The file is empty
        isFirstTime = true;
        return false;
    }
    std::string line;
    while (std::getline(inFile, line) && index < 20) {
        std::istringstream iss(line);
        std::string key;
        if (std::getline(iss, key, ':')) {
            std::string value;
            std::getline(iss, value);
            if (key == "theirKeeperComeOut") data[index].theirKeeperComeOut = (value == "true");
            else if (key == "theyThreatenAndCower") data[index].theyThreatenAndCower = (value == "true");
            else if (key == "achieveGoal") {
                data[index].achieveGoal = (value == "true");
                index++;
            }
        }
    }
    inFile.close();
    isFirstTime = false;
    return true;
}

//判断我们处于第几轮点球
void CZPenaltyKick::judgePenaltyCycle(){
    penaltyOver = false;
    currentRefereeMsg = vision->getCurrentRefereeMsg();
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 600), QString("lastRefereeMsg").toLatin1() + lastRefereeMsg.c_str(), 2);      
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 800), QString("currentRefereeMsg").toLatin1() + currentRefereeMsg.c_str(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 1200), QString("ball VelX %1").arg(vision->ball().VelX()).toLatin1(), 2);  
    if(((vision->ball().VelX() < -400 && vision->theirPlayer(keeperNum).Pos().dist(vision->ball().Pos()) <= 300) || vision->ball().Pos().x() > PARAM::Field::PITCH_LENGTH / 2) && newCycle){
        penaltyOver = true;
        penaltyCycle++;
        firstZGET = true;
        newCycle = false;
    }
    if(currentRefereeMsg == "OurPenaltyKick" && !vision->gameState().canEitherKickBall()){
        preparePenalty = true;
        firstZGET = true;
    }
    else if(currentRefereeMsg == "OurPenaltyKick" && vision->gameState().canEitherKickBall() && !newCycle){
        startPenaltyKick = true;
        timerStarted = true;
        penaltyOver = false;
        preparePenalty = false;
        inPenaltyCycle = true;
        newCycle = true;

    }
    lastRefereeMsg = currentRefereeMsg;
    
}

//Debug
void CZPenaltyKick::showDebug(){
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), "PenaltyKick");
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2400), QString("startPenaltyKick %1").arg(startPenaltyKick).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2600), QString("robotNum %1").arg(robotNum).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2800), QString("shootLine %1").arg(shootLine).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3000), QString("(robotNum).Pos().x() %1").arg(vision->ourPlayer(robotNum).Pos().x()).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3200), QString("theirKeeper %1").arg(keeperNum).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2000), QString("needshoot %1").arg(needShoot()).toLatin1(), 2);                
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2200), QString("needchip %1").arg(needChip()).toLatin1(), 2);       
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3400), QString("isFirstTime %1").arg(isFirstTime).toLatin1(), 2);      
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3600), QString("penaltyMode %1").arg(penaltyMode).toLatin1(), 2);      
}

//从读取到的数据中学习经验
void CZPenaltyKick::machineLearning(){
    //判断模式
    judgePenaltyMode();
    //调整相关参数
    adjustParams();
}

//判断点球模式
void CZPenaltyKick::judgePenaltyMode(){
    if(isFirstTime){
        penaltyMode = NORMAL;
    }
    else{
        if(data[penaltyCycle - 1].achieveGoal){
            penaltyMode = lastMode;
        }
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 1800), QString("data[penaltyCycle - 1].theirKeeperComeOut %1").arg(data[penaltyCycle - 1].theirKeeperComeOut).toLatin1(), 2);  
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 1600), QString("penaltyCycle %1").arg(penaltyCycle).toLatin1(), 2);  
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 1400), QString("firstZGET %1").arg(firstZGET).toLatin1(), 2);  
        if(data[penaltyCycle - 1].theirKeeperComeOut){
            penaltyMode = SMALLZGET_CHIP;
        }
        else if(data[penaltyCycle - 1].theyThreatenAndCower){
            penaltyMode = DELAY_CHIP_SHOOT;
        }
        else{
            penaltyMode = NORMAL;
        }
    }
    lastMode = penaltyMode;
}

//调整相关参数
void CZPenaltyKick::adjustParams(){

}




//分配不同点球模式的任务
void CZPenaltyKick::setModeTask(penaltyModes mode, PenaltyParams param){
    auto currentTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(currentTime - startTime);   
    double durationInSeconds = static_cast<double>(duration.count());
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3800), QString("in setModeTask").toLatin1(), 2);     
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 4000), QString("duration %1").arg(durationInSeconds).toLatin1(), 2);     
    switch (mode)
    {
    case penaltyModes::NORMAL : {
        int kickFlag = PlayerStatus::KICK | PlayerStatus::RUSH | PlayerStatus::DRIBBLE;
        int shootFlag = PlayerStatus::KICK | PlayerStatus::RUSH | PlayerStatus::DRIBBLE;    
        if(durationInSeconds >= params.forceChipTime){
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), QString("force chip!!!!!!!").toLatin1(), 2);     
            kickFlag |= PlayerStatus::CHIP;
            setSubTask(PlayerRole::makeItGetBallV4(robotNum, kickFlag, CGeoPoint(6000, 0), CGeoPoint(9999, 9999), getChipPower(), 0.7));
        }  
        else if(firstZGET){
            int forceKickFlag = kickFlag | PlayerStatus::FORCE_KICK;
            setSubTask(PlayerRole::makeItGetBallV4(robotNum, forceKickFlag, CGeoPoint(-2000 + 2000 * cos(params.zgetAngle), - 2000 * sin(params.zgetAngle)), CGeoPoint(9999,9999), zgetPower, 0.5));
            if(RobotSensor::Instance()->IsKickerOn(robotNum)){
                firstZGET = false;
            }
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 4200), QString("in first ZGET").toLatin1(), 2);     
        }
        else{  
            if(needShoot()){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 800), QString("in need shoot").toLatin1(), 2);
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, shootFlag, MessiDecisionNew::Instance()->getShootTarget(),CGeoPoint(9999, 9999), 6300, 0.9));
            }       
            else if(needChip()){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3800), QString("in need chip").toLatin1(), 2);     
                kickFlag |= PlayerStatus::CHIP;
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, kickFlag, CGeoPoint(6000, 0), CGeoPoint(9999, 9999), getChipPower(), 0.5));
            }
            else{
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, shootFlag, MessiDecisionNew::Instance()->getShootTarget(), CGeoPoint(9999, 9999), selfPassPower, 0.9));
            }
        }
        break;
    }
    case penaltyModes::SMALLZGET_CHIP : {
        int kickFlag = PlayerStatus::KICK | PlayerStatus::RUSH | PlayerStatus::DRIBBLE;    
        if(durationInSeconds >= params.forceChipTime){
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), QString("force chip!!!!!!!").toLatin1(), 2);     
            kickFlag |= PlayerStatus::CHIP;
            setSubTask(PlayerRole::makeItGetBallV4(robotNum, kickFlag, CGeoPoint(6000, 0), CGeoPoint(9999, 9999), getChipPower(), 0.7));
        }  
        else if(firstZGET){
            int forceKickFlag = kickFlag | PlayerStatus::FORCE_KICK;
            setSubTask(PlayerRole::makeItGetBallV4(robotNum, forceKickFlag, CGeoPoint(-2000 + 500 * cos(params.zgetAngle), 500 * sin(params.zgetAngle)), CGeoPoint(9999,9999), smallZGETPower, 0.7));
            if(RobotSensor::Instance()->IsKickerOn(robotNum)){
                firstZGET = false;
            }
        }
        else{         
            kickFlag |= PlayerStatus::CHIP;
            setSubTask(PlayerRole::makeItGetBallV4(robotNum, kickFlag, CGeoPoint(6000, 0), CGeoPoint(9999, 9999), getChipPower(), 0.5));
        }
        break;
    }
    }
}

//获取挑球力度
double CZPenaltyKick::getChipPower(){
    double chipPower = 0;
    chipPower = BallModel::instance()->chipPassVel(vision, CGeoPoint(6000, 0));
    return chipPower;
}
