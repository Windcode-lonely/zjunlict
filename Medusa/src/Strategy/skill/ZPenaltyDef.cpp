#include "ZPenaltyDef.h"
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
CZPenaltyDef::CZPenaltyDef()
{   newCycle = false;
    penaltyDefCycle = 0;
    isFirstTime = true;
    startPenaltyDef = true;
    penaltyDefOver = false;
    inPenaltyDefCycle = false;
    directComeOut = false;
    theyChip = false;
    theyCanChip = false;
    theyCantChip = false;
    theyChipWhenThreaten = false;
    threatenAndCower = false;
    prepareDef = false;
    timerStarted = false;
    defSucceed = false;
    isThreatening = false;
    isCowering = false;
    threatenOver = false;
    cowerOver = false;
    lastPenaltyConceded = false;
    hasPenaltyResult = false;
    defMode = DIRECT_COMEOUT;
    resultMode = DIRECT_COMEOUT;
    for(int i = 0; i < 5; i++){
        modeSuccess[i] = 0;
        modeConcede[i] = 0;
    }
    distDiff = 0;
    ZSS::ZParamManager::instance()->loadParam(distDiff, "PenaltyDef/distDiff", 200);
    ZSS::ZParamManager::instance()->loadParam(theyCantChip, "PenaltyDef/theyCantChip", false);

    clearData();
}


void CZPenaltyDef::plan(const CVisionModule* pVision){
    //打印调试信息
    showDebug();
    //判断点球防守的阶段
    judgePenaltyDefCycle();
    //读取记录的防守数据
    readData(); 
    //我方守门员
    keeperNum = task().executor;
    //对方点球手
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(vision->theirPlayer(i).Valid() && !Utils::InTheirPenaltyArea(vision->theirPlayer(i).Pos(), 0) && vision->theirPlayer(i).Pos().dist(vision->ball().Pos()) <= 700){
            kickerNum = i;
            break;
        }
    }
    // 挑球判断
    if(ZSkillUtils::instance()->isInFlyTime()){
        theyCanChip = true;
    }
    //开始规划防守
    //准备防守，还没normalstart
    if(prepareDef){
        setSubTask(PlayerRole::makeItGoto(keeperNum, CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2, 0), 0));
    }

    //normalstart
    else if(startPenaltyDef){
        //开启计时器
        if(timerStarted){
            startTime = std::chrono::steady_clock::now();
            timerStarted = false;
        }
        //判断挑球
        judgeChip();
        //学习经验
        machineLearning();
        //分配Task
        setModeTask(defMode, params);
    }
    //点球防守·结束,记录数据
    if(penaltyDefOver){
        updateModeResult();
        recordData();
    }
    CStatedTask::plan(pVision);

}


CPlayerCommand* CZPenaltyDef::execute(const CVisionModule *pVision)
{
    if(subTask()) return subTask()->execute(pVision);
    return nullptr;
}

bool CZPenaltyDef::readData(){
    std::ifstream inFile("record/penaltyDef.txt");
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
            if (key == "theyCanChip") data[index].theyCanChip = (value == "true");
            else if (key == "threatenAndCowerSucceed") data[index].threatenAndCowerSucceed = (value == "true");
            else if (key == "defSucceed") {
                data[index].defSucceed = (value == "true");
                index++;
            }
        }
    }
    inFile.close();
    isFirstTime = false;
    return true;
}

void CZPenaltyDef::recordData(){
    std::ofstream outFile("record/penaltyDef.txt", std::ios::app);
    if(!outFile){
        std::cerr << "open file error" << std::endl;
        return;
    }
    outFile << "mode: " << static_cast<int>(resultMode) << "\n";
    outFile << "conceded: " << lastPenaltyConceded << "\n";
    outFile << "success: " << !lastPenaltyConceded << "\n";
    outFile << "comeoutSuccess: " << modeSuccess[DIRECT_COMEOUT] << "\n";
    outFile << "comeoutConcede: " << modeConcede[DIRECT_COMEOUT] << "\n";
    outFile << "threatenSuccess: " << modeSuccess[THREATEN_COWER] << "\n";
    outFile << "threatenConcede: " << modeConcede[THREATEN_COWER] << "\n";
    outFile << "zgoalieSuccess: " << modeSuccess[ZGOALIE] << "\n";
    outFile << "zgoalieConcede: " << modeConcede[ZGOALIE] << "\n";
    outFile << "nextMode: " << static_cast<int>(defMode) << "\n";
}

void CZPenaltyDef::clearData(){
    std::ofstream outFile("record/penaltyDef.txt");
    outFile.close();
    return;
}

void CZPenaltyDef::machineLearning(){
    //判断模式
    judgePenaltyDefMode();
    //调整相关参数
    adjustParams();
}

void CZPenaltyDef::showDebug(){
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), QString("zpenaltyDef").toLatin1(), COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2400), QString("startPenaltyDef %1").arg(startPenaltyDef).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2600), QString("keeperNum %1").arg(keeperNum).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3000), QString("kickerNum %1").arg(kickerNum).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2200), QString("theyChip %1").arg(theyChip).toLatin1(), 2);       
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3400), QString("isFirstTime %1").arg(isFirstTime).toLatin1(), 2);      
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3600), QString("defMode %1").arg(defMode).toLatin1(), 2);      
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2000), QString("penaltyDefCycle %1").arg(penaltyDefCycle).toLatin1(), 2);     
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 4200), QString("comeout S/C %1/%2").arg(modeSuccess[DIRECT_COMEOUT]).arg(modeConcede[DIRECT_COMEOUT]).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 4400), QString("threaten S/C %1/%2").arg(modeSuccess[THREATEN_COWER]).arg(modeConcede[THREATEN_COWER]).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 4600), QString("zgoalie S/C %1/%2").arg(modeSuccess[ZGOALIE]).arg(modeConcede[ZGOALIE]).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 4800), QString("nextMode %1").arg(defMode).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6000, 900), QString("penaltyOver %1").arg(penaltyDefOver).toLatin1(), COLOR_RED);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6000, 700), QString("lastResult %1").arg(hasPenaltyResult ? (lastPenaltyConceded ? "conceded" : "success") : "none").toLatin1(), COLOR_RED);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6000, 500), QString("penaltyRound %1").arg(penaltyDefCycle + 1).toLatin1(), COLOR_RED);

}

void CZPenaltyDef::judgePenaltyDefCycle(){
    penaltyDefOver = false;
    currentRefereeMsg = vision->getCurrentRefereeMsg();
    bool cycleEnded = false;
    bool conceded = isBallInOurGoal();
    if(((vision->ball().VelX() > 150 && vision->ourPlayer(keeperNum).Pos().dist(vision->ball().Pos()) <= 300) ||
        conceded ||
         (fabs(vision->ball().VelX()) < 100  && vision->ourPlayer(keeperNum).Pos().dist(vision->ball().Pos()) <= 230)) && newCycle){
        lastPenaltyConceded = conceded;
        hasPenaltyResult = true;
        resultMode = defMode;
        penaltyDefOver = true;
        penaltyDefCycle++;
        newCycle = false;
        cycleEnded = true;
    }
    if(currentRefereeMsg == "TheirPenaltyKick" && !vision->gameState().canEitherKickBall()){
        prepareDef = true;
    }
    else if(currentRefereeMsg == "TheirPenaltyKick" && vision->gameState().canEitherKickBall() && !newCycle && !cycleEnded){
        startPenaltyDef = true;
        timerStarted = true;
        penaltyDefOver = false;
        prepareDef = false;
        inPenaltyDefCycle = true;
        threatenOver = false;
        newCycle = true;
    }
    lastRefereeMsg = currentRefereeMsg;
}

void CZPenaltyDef::judgePenaltyDefMode(){
    return;
}

void CZPenaltyDef::adjustParams(){

    return;
}

void CZPenaltyDef::setModeTask(penaltyDefModes mode, PenaltyDefParams param){
    auto currentTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(currentTime - startTime);   
    double durationInSeconds = static_cast<double>(duration.count());
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3800), QString("in setModeTask").toLatin1(), 2);     
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 4000), QString("duration %1").arg(durationInSeconds).toLatin1(), 2);     
    switch (mode)
    {
    case penaltyDefModes::DIRECT_COMEOUT : {
        // int kickFlag = PlayerStatus::KICK | PlayerStatus::RUSH | PlayerStatus::DRIBBLE | PlayerStatus::CHIP | PlayerStatus::FORCE_KICK;
        int kickFlag = PlayerStatus::KICK | PlayerStatus::RUSH | PlayerStatus::DRIBBLE | PlayerStatus::CHIP;
        double keeperDir = Utils::Normalize(vision->ourPlayer(keeperNum).Dir());
        if(fabs(keeperDir) <= PARAM::Math::PI / 2){
            kickFlag |= PlayerStatus::FORCE_KICK;
        }
        setSubTask(PlayerRole::makeItGetBallV4(keeperNum, kickFlag, CGeoPoint(6000, 0), CGeoPoint(9999, 9999), 3000, -1));  
        break;
    }
    case penaltyDefModes::THREATEN_COWER : {
        if(!threatenOver){
            isThreatening = true;
        }
        int kickFlag = PlayerStatus::KICK | PlayerStatus::RUSH | PlayerStatus::DRIBBLE | PlayerStatus::CHIP;
        double keeperDir = Utils::Normalize(vision->ourPlayer(keeperNum).Dir());
        if(fabs(keeperDir) <= PARAM::Math::PI / 2){
            kickFlag |= PlayerStatus::FORCE_KICK;
        }
        theyChip = ZSkillUtils::instance()->isInFlyTime();
        bool forceZGoalie = false;
        bool needZget = false;
        double dist1 = vision->ourPlayer(keeperNum).Pos().dist(vision->ball().Pos());
        double dist2 = vision->theirPlayer(kickerNum).Pos().dist(vision->ball().Pos());
        if(dist2 - dist1 >= distDiff && !Utils::InOurPenaltyArea(vision->ball().Pos(), 500)){
            needZget = true;
        }
        if(Utils::InOurPenaltyArea(vision->ball().Pos(), 1000) && vision->ourPlayer(keeperNum).Pos().dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)) <= 500){
            needZget = false;
        }
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 800), QString("needZget %1").arg(needZget).toLatin1(), 2);
        forceZGoalie = theyChip || !needZget;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(500, 500), QString("ballVelX %1").arg(vision->ball().VelX()).toLatin1(), 2);
        if(isThreatening && !threatenOver && !needZget && (fabs(vision->ball().VelX()) >= 400 || vision->ball().Pos().x() < 1900)){
            setSubTask(PlayerRole::makeItGoto(keeperNum, CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2 + PARAM::Field::PENALTY_AREA_DEPTH + 50, 0), 0));
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 1800), QString("threaten").toLatin1(), 2);     

        }
        else if(isCowering && !cowerOver && !needZget){
            setSubTask(PlayerRole::makeItGoto(keeperNum, CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2, 0), 0));
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 1600), QString("cower").toLatin1(), 2);     
        }
        else if(vision->ball().Pos().x() < 1900){
            setSubTask(PlayerRole::makeItZGoalie(keeperNum, CGeoPoint(0, 0), 3000, kickFlag));
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 1400), QString("normal zgoalie").toLatin1(), 2);     
        }
        if((theyChip || Utils::InOurPenaltyArea(vision->ball().Pos(), 1000))){
            setSubTask(PlayerRole::makeItZGoalie(keeperNum, CGeoPoint(0, 0), 3000, kickFlag));
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 1200), QString("chip force zgoalie").toLatin1(), 2);     
        }
        if(needZget){
            setSubTask(PlayerRole::makeItGetBallV4(keeperNum, kickFlag, CGeoPoint(6000, 0), CGeoPoint(9999, 9999), 3000, -1));  
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 1000), QString("need zget").toLatin1(), 2);     

        }
        if(vision->ourPlayer(keeperNum).Pos().dist(CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2 + PARAM::Field::PENALTY_AREA_DEPTH + 50, 0)) <= 200){
            threatenOver = true;
            isThreatening = false;
            cowerOver = false;
            isCowering = true;
        }
        else if(vision->ourPlayer(keeperNum).Pos().dist(CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2, 0)) <= 200){
            cowerOver = true;
            isCowering = false;
        }
        
        
        break;
    }
    case penaltyDefModes::ZGOALIE : {
        int kickFlag = PlayerStatus::KICK | PlayerStatus::RUSH | PlayerStatus::DRIBBLE | PlayerStatus::CHIP;
        double keeperDir = Utils::Normalize(vision->ourPlayer(keeperNum).Dir());
        if(fabs(keeperDir) <= PARAM::Math::PI / 2){
            kickFlag |= PlayerStatus::FORCE_KICK;
        }
        setSubTask(PlayerRole::makeItZGoalie(keeperNum, CGeoPoint(0, 0), 3000, kickFlag));
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 600), QString("zgoalie mode").toLatin1(), 2);
        break;
    }
    }
    return;
}

void CZPenaltyDef::judgeChip(){
    theyChip = ZSkillUtils::instance()->isInFlyTime();
}

bool CZPenaltyDef::isBallInOurGoal(){
    const CGeoPoint ballPos = vision->ball().Pos();
    return ballPos.x() < -PARAM::Field::PITCH_LENGTH / 2
        && ballPos.x() > -PARAM::Field::PITCH_LENGTH / 2 - PARAM::Field::GOAL_DEPTH
        && fabs(ballPos.y()) < PARAM::Field::GOAL_WIDTH / 2;
}

penaltyDefModes CZPenaltyDef::nextMode(penaltyDefModes mode){
    switch(mode){
    case DIRECT_COMEOUT:
        return THREATEN_COWER;
    case THREATEN_COWER:
        return ZGOALIE;
    case ZGOALIE:
        return DIRECT_COMEOUT;
    default:
        return DIRECT_COMEOUT;
    }
}


void CZPenaltyDef::updateModeResult(){
    int modeIndex = static_cast<int>(resultMode);
    if(modeIndex < 0 || modeIndex >= 5){
        return;
    }

    if(lastPenaltyConceded){
        modeConcede[modeIndex]++;
    }
    else{
        modeSuccess[modeIndex]++;
    }

    if(modeConcede[modeIndex] > modeSuccess[modeIndex]){
        defMode = nextMode(resultMode);
    }
}
