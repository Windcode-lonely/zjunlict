#include "CUDAModule.h"
#include <cuda.h>
#include "cuda_runtime.h"
#include "device_launch_parameters.h"
#include "cuda_runtime.h"
#include <vector>
#include <QDebug>
#include <GDebugEngine.h>
#include <geometry.h>
#include "parammanager.h"
#include "Semaphore.h"
#include "PlayInterface.h"
#include "TaskMediator.h"
#include "ShootRangeList.h"
#include "parammanager.h"
#include "drawscore.h"
#include "runpos.h"
#include <algorithm>
#include "Global.h"
#include "RefereeBoxIf.h"
#include "passposevaluate.h"
#include "RobotSensor.h"
#include <sys/time.h>
#include <stdio.h>
#include "kickregulation.h"

#define FRAME_PERIOD (1 / 70.0)
#define PLAYER_NUM (16)
#define SAMPLE_NUM (17)
#define ANGLE_NUM (14)
#define POINT_TYPES (1)
#define DIST_NUM (8)
#define STEP_NUM (10)
#define FOOT_DIST (350)
#define PUSH_CYCLE (15)

extern Semaphore messi_to_cuda;
extern Semaphore vision_to_cuda;
Semaphore cuda_to_data(0);

extern "C" {
    extern "C" void BestPass(Player* players, Point* ball, nType* result, int leader, double theirFlatResponseTime, double theirChipResponseTime, bool isSim);
    extern "C" void BestSelfPass(Player* players, Point* ball, Point target, Point predictBallPos, int sample_num, nType* result, int leader, double theirFlatResponseTime, bool isSim);
    extern "C" void BestWeakSidePass(Player* players, Point* ball, nType* result, int leader, double theirFlatResponseTime, double theirChipResponseTime, bool isSim);
//    void PosScore(Player* players, Point* ballPos, Point* bestPositions);
}

namespace {
bool STATIC_MODE = false;
bool show_heatmap = false;
bool show_shoot_pos = true;
bool show_other_pos_score = false;
bool show_other_pos_score_2 = false;
bool show_free_kick_pos = false;
bool show_support_pos = false;
bool show_pass_points = true;
bool show_pass_lines = false;
bool show_run_pos = false;
bool show_result_info = false;
bool show_selfpass_debug = false;
bool show_selfpass_points = false;
bool SP_IGNORE_THEIR_GUARD = true;
int showWeightNum = 0;
bool IS_SIMULATION = true;
bool FREE_KICK_DEBUG = false;
bool IGNORE_THEIR_GUARD = true;
bool TIKI_TAKA = false;//zak add
bool TOUCH_MODE = false;
bool PASS_EVALUATE_DEBUG = false;
double SELFPASS_OFFSET = 0;
// 摩擦系数
double ROLLING_FRICTION = 40;
double SLIDING_FRICTION = ROLLING_FRICTION * 15;
//传球角度误差, 角度制
double PASS_ANGLE_ERROR = 4;
std::thread* passPosThread = nullptr;
std::thread* scoreThread = nullptr;
std::thread* freeKickThread = nullptr;
std::thread* LautaroThread = nullptr;
double THEIR_CHIP_RESPONSE_TIME = 0.0;
double THEIR_RESPONSE_TIME = 0.0;
bool saveData = false;
double close_thread = 500;
double far_thread = 3000;
// wang lijie add
bool USE_DOUBLE_STRIKER = false;
}
CUDAModule::CUDAModule()
    : bestFlatPassPos(CGeoPoint(9999, 9999))
    , bestChipPassPos(CGeoPoint(9999, 9999))
    , bestFlatShootPos(CGeoPoint(9999, 9999))
    , bestChipShootPos(CGeoPoint(9999, 9999))
    , bestSelfPassPos(CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-100, 0))
    , selfPassFinalPos(CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-100, 0))
    , bestSelfPassQ(-9999)
    , bestFlatPassQ(-9999)
    , bestChipPassQ(-9999)
    , bestFlatShootQ(-9999)
    , bestChipShootQ(-9999)
    , bestFlatPassVel(0)
    , bestChipPassVel(0)
    , bestFlatShootVel(0)
    , bestChipShootVel(0)
    , leader(1)
    , receiver(2)
    , neymar(-1)
    , passParameters({0})
    , pVision(nullptr){
    ZSS::ZParamManager::instance()->loadParam(show_pass_points, "Alert/ShowPassPoints", false);
    ZSS::ZParamManager::instance()->loadParam(show_pass_lines, "Alert/ShowPassLines", false);
    ZSS::ZParamManager::instance()->loadParam(show_run_pos, "Alert/ShowRunPos", false);
    ZSS::ZParamManager::instance()->loadParam(show_heatmap, "HeatMap/Show", false);
    ZSS::ZParamManager::instance()->loadParam(show_other_pos_score, "HeatMap/ShowOtherPos", false);
    ZSS::ZParamManager::instance()->loadParam(show_other_pos_score_2, "HeatMap/ShowOtherPos2", false);
    ZSS::ZParamManager::instance()->loadParam(show_shoot_pos, "HeatMap/ShowShootPos", true);
    ZSS::ZParamManager::instance()->loadParam(show_free_kick_pos, "HeatMap/ShowFreeKickPos", true);
    ZSS::ZParamManager::instance()->loadParam(show_support_pos, "HeatMap/ShowSupportPos", false);
    ZSS::ZParamManager::instance()->loadParam(showWeightNum, "HeatMap/ShowWeightNum", 0);
    ZSS::ZParamManager::instance()->loadParam(show_result_info, "CUDA/ShowResultInfo", false);
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    ZSS::ZParamManager::instance()->loadParam(FREE_KICK_DEBUG, "FreeKick/DEBUG", false);
    ZSS::ZParamManager::instance()->loadParam(IGNORE_THEIR_GUARD, "Messi/IGNORE_THEIR_GUARD", true);
    ZSS::ZParamManager::instance()->loadParam(PASS_ANGLE_ERROR, "Messi/PASS_ANGLE_ERROR", 4);
    ZSS::ZParamManager::instance()->loadParam(THEIR_CHIP_RESPONSE_TIME, "Messi/THEIR_CHIP_RESPONSE_TIME", 0.0);
    ZSS::ZParamManager::instance()->loadParam(THEIR_RESPONSE_TIME, "Messi/THEIR_RESPONSE_TIME", 0.0);
    ZSS::ZParamManager::instance()->loadParam(saveData, "Messi/needUpdateParameters", false);
    ZSS::ZParamManager::instance()->loadParam(TIKI_TAKA,"Messi/TIKI_TAKA",true);
    ZSS::ZParamManager::instance()->loadParam(TOUCH_MODE,"Messi/TOUCH_MODE",false);
    ZSS::ZParamManager::instance()->loadParam(PASS_EVALUATE_DEBUG, "Debug/PASS_EVALUATE_DEBUG", false);
    ZSS::ZParamManager::instance()->loadParam(SELFPASS_OFFSET, "Messi/SELFPASS_OFFSET", 10.0);
    ZSS::ZParamManager::instance()->loadParam(USE_DOUBLE_STRIKER, "MessiNew/DOUBLE_STRIKER", false);
    auto cudastatus = cudaMallocManaged((void**)&players, 2 * PARAM::Field::MAX_PLAYER * sizeof(Player));
    cudaMallocManaged((void**)&ball, sizeof(Point));
    cudaMallocManaged((void**)&rollingFraction, sizeof(float));
    cudaMallocManaged((void**)&slidingFraction, sizeof(float));
    //cudaMallocManaged((void**)&IS_SIMULATION, sizeof(bool));
    if(cudastatus != cudaSuccess){
        qDebug() <<  "CUDA ERROR: " <<cudaGetErrorString(cudastatus);
    }
    if(IS_SIMULATION)
        ZSS::ZParamManager::instance()->loadParam(ROLLING_FRICTION, "AlertParam/Friction4Sim", 400.0);
    else
        ZSS::ZParamManager::instance()->loadParam(ROLLING_FRICTION, "AlertParam/Friction4Real", 400.0);
    SLIDING_FRICTION = ROLLING_FRICTION * 15;
    *rollingFraction = static_cast<float>(ROLLING_FRICTION);
    *slidingFraction = static_cast<float>(SLIDING_FRICTION);

//    passPosThread = new std::thread([ = ] {run();});
//    passPosThread->detach();
    scoreThread = new std::thread([ = ] { drawScore();});
    scoreThread->detach();
    // freeKickThread = new std::thread([ = ] { calculateFreeKickPos();});
    // freeKickThread->detach();
    if(USE_DOUBLE_STRIKER){
        LautaroThread = new std::thread([ = ] { calculateLautaroWaitPos();});
        LautaroThread->detach();
    }
}

CUDAModule::~CUDAModule() {
    cudaFree(players);
    cudaFree(ball);
}

void CUDAModule::initialize(const CVisionModule *pVision) {
    // 更新图像信息
    this->pVision = pVision;
}

ZSS_THREAD_FUNCTION void CUDAModule::run() {
    while(true) {
        messi_to_cuda.Wait();
        ZCUDAModule::instance()->calculateBestPass();
    }
}

//wanglijie add
void CUDAModule::calculateLautaroWaitPos(){
    while(true){
        if(USE_DOUBLE_STRIKER){
             vector<CGeoPoint> candidates = PassPosEvaluate::instance()->generateLautaroWaitPoints(CGeoPoint(3200, 1800));
            double score = -9999;
            for(int i = 0; i < candidates.size(); i++){
                vector<float> scores = PassPosEvaluate::instance()->evaluateFunc(candidates[i], CGeoPoint(3200, 1800), LAUTARO_WAIT);
                if(scores.front() > score){
                    score = scores.front();
                    bestLautaroWaitPos = candidates[i];
                }
            }
        }
    }
   
}

ZSS_THREAD_FUNCTION void CUDAModule::drawScore() {
    while(true) {
        vision_to_cuda.Wait();
        if(show_heatmap){
            for (auto x = -PARAM::Field::PITCH_LENGTH/2; x < PARAM::Field::PITCH_LENGTH/2; x+=100) {
                for (auto y = PARAM::Field::PITCH_WIDTH/2; y > -PARAM::Field::PITCH_WIDTH/2; y-=100) {
                    std::vector<float> scores;
                    if (show_other_pos_score) {
                        scores = RunPosModule::Instance()->evaluateFunc(pVision,CGeoPoint(x,y));
                    }
                    else {
                        CGeoPoint candidate(x, y);
                        if(show_shoot_pos)
                            scores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,PASS_CHIP);
                        else if (show_free_kick_pos)
                            scores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,FREE_KICK);
                        else if (show_support_pos){
                            scores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,SUPPORT);
                            // vector <CGeoPoint> candidates = PassPosEvaluate::instance()->generateLautaroWaitPoints(CGeoPoint(3800, 1800));
                            // for(auto& can : candidates){
                            //     scores = PassPosEvaluate::instance()->evaluateFunc(can,leaderPos,LAUTARO_WAIT);
                            // }
                        }
                            // scores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,LAUTARO_WAIT);
                        else
                            scores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,PASS);
                    }
                    if(showWeightNum < 0 || showWeightNum > static_cast<int>(scores.size())-1)
                        showWeightNum = 0;
                    float Q = scores.at(showWeightNum);
                    DrawScore::instance()->storePoint(x, y, Q);
                }
            }
            DrawScore::instance()->sendPackages();
        }
    }
}

// 重置传球点
void CUDAModule::reset() {
    bestFlatPassPos = CGeoPoint(9999, 9999);
    bestChipPassPos = CGeoPoint(9999, 9999);
    bestFlatShootPos = CGeoPoint(9999, 9999);
    bestChipShootPos = CGeoPoint(9999, 9999);
    bestDirectPoint = CGeoPoint(9999, 9999);
    bestFlatPassQ = -9999;
    bestChipPassQ = -9999;
    bestFlatShootQ = -9999;
    bestChipShootQ = -9999;
    bestDirectQ = -9999;
    passPoints.clear();
    chipPoints.clear();
    if(PASS_EVALUATE_DEBUG)
    {
        flatPassInfo.clear();
        chipPassInfo.clear();
        flatShootInfo.clear();
        chipShootInfo.clear();
    }
}

void CUDAModule::calculateBestPass() {
    // 1400-3500y
    if(this->pVision->getValidNum() <= 1) return;

    int i,j;
    static nType result[2 * POINT_TYPES* PLAYER_NUM * ANGLE_NUM * DIST_NUM * PLAYER_NUM];
    //传球方式*撒点方式*传球球员*传球角度*传球距离*防守球员
    //如果运行效率不高，可以把CUDAModule和SkillUtils.cu中的POINT_TYPES设为1
    reset();

    for(i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        players[i].Pos.x = this->pVision->ourPlayer(i).Pos().x();
        players[i].Pos.y = this->pVision->ourPlayer(i).Pos().y();
        players[i].Vel.x = this->pVision->ourPlayer(i).VelX();
        players[i].Vel.y = this->pVision->ourPlayer(i).VelY();
        //printf("(vx,vy):(%f,%f)\n",players[i].Vel.x,players[i].Vel.y);
        players[i].isValid = this->pVision->ourPlayer(i).Valid();
        players[i].dir = this->pVision->ourPlayer(i).Dir();
//        if(receiver < 0)
//            players[i].isValid = this->pVision->ourPlayer(i).Valid();
//        else
//            players[i].isValid = (i == receiver) ? this->pVision->ourPlayer(i).Valid() : false;
        //判断禁区和后卫
        if(Utils::InOurPenaltyArea(this->pVision->ourPlayer(i).Pos(), 6*PARAM::Vehicle::V2::PLAYER_SIZE))
            players[i].isValid = false;
        if(TaskMediator::Instance()->isGoalie(i))
            players[i].isValid = false;
    }
    for(i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        players[i + PARAM::Field::MAX_PLAYER].Pos.x = this->pVision->theirPlayer(i).Pos().x();
        players[i + PARAM::Field::MAX_PLAYER].Pos.y = this->pVision->theirPlayer(i).Pos().y();
        players[i + PARAM::Field::MAX_PLAYER].Vel.x = this->pVision->theirPlayer(i).VelX();
        players[i + PARAM::Field::MAX_PLAYER].Vel.y = this->pVision->theirPlayer(i).VelY();
        players[i + PARAM::Field::MAX_PLAYER].isValid = this->pVision->theirPlayer(i).Valid();
        players[i + PARAM::Field::MAX_PLAYER].dir = this->pVision->theirPlayer(i).Dir();
        //判断禁区和后卫
        if(Utils::InTheirPenaltyArea(this->pVision->theirPlayer(i).Pos(), SP_IGNORE_THEIR_GUARD ? 6*PARAM::Vehicle::V2::PLAYER_SIZE : 0))
            players[i + PARAM::Field::MAX_PLAYER].isValid = false;
        //printf("%d (%f,%f)\n",i + PARAM::Field::MAX_PLAYER,players[i + PARAM::Field::MAX_PLAYER].Pos.x,players[i + PARAM::Field::MAX_PLAYER].Pos.y);
    }
    if(leader >= 0)
        players[leader].isValid = false;

    ball->x = leaderPos.x();
    ball->y = leaderPos.y();

    //printf("bushibaasir\n");

    BestPass(players, ball, result, leader, THEIR_RESPONSE_TIME, THEIR_CHIP_RESPONSE_TIME, IS_SIMULATION);

    //printf("jiushiaasir\n");

    static bool passValid[POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM][2];

    for(i = 0; i < POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM; ++i){
        ///// i%POINT_TYPES==0 接球车周围撒的点，i%POINT_TYPES==1 传球车前面撒的点
        passValid[i][0] = passValid[i][1] = true;
        for(j = 0; j < PLAYER_NUM; ++j){
            if(result[i * PLAYER_NUM + j].isValid == 0)
                passValid[i][0] = 0;
            if(result[POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM * PLAYER_NUM + i * PLAYER_NUM + j].isValid == 0)
                passValid[i][1] = 0; 
        }
//        if(result[i * PLAYER_NUM].playerIndex == 6)
//            printf("\nresult:%d\n",passValid[i][0]);
    }

    // Flat
    for(i = 0; i < POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM; i++) {
        //printf("intertime:%f\n", result[i].interTime);
        if(result[i * PLAYER_NUM].interTime < 10 && result[i * PLAYER_NUM].interTime > 0 /*&& result[left].interTime < 10 && result[left].interTime > 0 && result[right].interTime < 10 && result[right].interTime > 0*/) {
            CGeoPoint candidate(result[i * PLAYER_NUM].interPos.x, result[i * PLAYER_NUM].interPos.y), p1(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), p2(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
            float vel = result[i * PLAYER_NUM].Vel;
            float dir = result[i * PLAYER_NUM].dir;
//            if(!Utils::isValidFlatPass(pVision, leaderPos, candidate, false, true)) continue;
//            // 互传
//            if(result[i * PLAYER_NUM].playerIndex != leader){
//                if(!PassPosEvaluate::instance()->validPass(candidate,leaderPos,true)) continue;
//            }
//            // 自传
//            else {
//                if(!(PassPosEvaluate::instance()->validSelfPass(candidate,leaderPos)))continue;
//            }
            double interTime = result[i * PLAYER_NUM].interTime;
            if(passValid[i][0] && (/*(SELF_PASS && result[i * PLAYER_NUM].playerIndex == leader && ZSkillUtils::instance()->validShootPos(pVision, leaderPos, result[i * PLAYER_NUM].Vel, CGeoPoint(result[i * PLAYER_NUM].interPos.x, result[i * PLAYER_NUM].interPos.y), interTime, 9999, -9999, true, false, false))
                               || */PassPosEvaluate::instance()->validPass(candidate, leaderPos, true)) && (!TOUCH_MODE || PassPosEvaluate::instance()->canTouch(candidate, leaderPos, vision->ball().Pos()))) {
            passPoints.push_back(result[i * PLAYER_NUM]);
//            if(result[i * PLAYER_NUM].playerIndex == 6) printf("catcher:%d\n",result[i * PLAYER_NUM].playerIndex);
//            }
            // 更新最佳平射传球点
            // zak add: fit mullerrun
            if(TIKI_TAKA){
                if(pVision->ball().X() < -PARAM::Field::PITCH_LENGTH / 6){
                    std::vector<float> passScores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,BACK);
                    float passScore = passScores.front();
                    if (passScore > bestFlatPassQ) {
                        bestFlatPassQ = passScore;
                        bestFlatPassPos = candidate;
                        bestFlatPassNum = result[i * PLAYER_NUM].playerIndex;
                        bestFlatPassVel = result[i *  PLAYER_NUM].Vel;
                        flatPassInfo = passScores;
                    }
                    if (passScore > 50 && KickRegulation::instance()->regulateCheck(MessiDecisionNew::Instance()->getLeaderNum(), vel, dir) 
                        && fabs(Utils::Normalize(pVision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).Dir() - dir)) < PARAM::Math::PI / 4)
                        if (passScore > bestDirectQ) {
                            bestDirectQ = passScore;
                            bestDirectPoint = candidate;
                            bestDirectNum = result[i * PLAYER_NUM].playerIndex;
                            bestDirectVel = result[i *  PLAYER_NUM].Vel;
                        }
                    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,1000),"Receiver on back-pass mode");
                }
                else{
                    std::vector<float> passScores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,SUPPORT);
                    float passScore = passScores.front();
                    if (passScore > bestFlatPassQ) {
                        bestFlatPassQ = passScore;
                        bestFlatPassPos = candidate;
                        bestFlatPassNum = result[i * PLAYER_NUM].playerIndex;
                        bestFlatPassVel = result[i *  PLAYER_NUM].Vel;
                        flatPassInfo = passScores;
                    }
                    if (passScore > 50 && KickRegulation::instance()->regulateCheck(MessiDecisionNew::Instance()->getLeaderNum(), vel, dir)
                        && fabs(Utils::Normalize(pVision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).Dir() - dir)) < PARAM::Math::PI / 4)
                        if (passScore > bestDirectQ) {
                            bestDirectQ = passScore;
                            bestDirectPoint = candidate;
                            bestDirectNum = result[i * PLAYER_NUM].playerIndex;
                            bestDirectVel = result[i *  PLAYER_NUM].Vel;
                        }
                        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,1000),"Receiver on supporting mode");
                    // }
                }
            }
            else{
                // std::vector<float> passScores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,PASS);
                std::vector<float> passScores;
                if (MessiDecisionNew::Instance()->getAttackState() == CMessiDecisionNew::AttackStates::counterAttack) {
                    passScores = PassPosEvaluate::instance()->evaluateFunc(candidate, leaderPos, COUNTER_PASS);
                } else if (MessiDecisionNew::Instance()->getAttackState() == CMessiDecisionNew::AttackStates::suppressiveAttack) {
                    passScores = PassPosEvaluate::instance()->evaluateFunc(candidate, leaderPos, SUPPRESSIVE_PASS);
                } else {
                    passScores = PassPosEvaluate::instance()->evaluateFunc(candidate, leaderPos, PASS);
                }
                float passScore = passScores.front();
                if (passScore > bestFlatPassQ) {
                    bestFlatPassQ = passScore;
                    bestFlatPassPos = candidate;
                    bestFlatPassNum = result[i * PLAYER_NUM].playerIndex;
                    bestFlatPassVel = result[i *  PLAYER_NUM].Vel;
                    flatPassInfo = passScores;
                }
                if (passScore > 50 && KickRegulation::instance()->regulateCheck(MessiDecisionNew::Instance()->getLeaderNum(), vel, dir)
                    && fabs(Utils::Normalize(pVision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).Dir() - dir)) < PARAM::Math::PI / 3)
                    if (passScore > bestDirectQ) {
                        bestDirectQ = passScore;
                        bestDirectPoint = candidate;
                        bestDirectNum = result[i * PLAYER_NUM].playerIndex;
                        bestDirectVel = result[i *  PLAYER_NUM].Vel;
                    }
            }
            // 更新最佳平射射门点
            std::vector<float> shootScores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,SHOOT);
            float shootScore = shootScores.front();
            if(shootScore > bestFlatShootQ){
                bestFlatShootQ = shootScore;
                bestFlatShootPos = candidate;
                bestFlatShootNum = result[i * PLAYER_NUM].playerIndex;
                bestFlatShootVel = result[i * PLAYER_NUM].Vel;
                flatShootInfo = shootScores;
            }
            if (shootScore > 50 && KickRegulation::instance()->regulateCheck(MessiDecisionNew::Instance()->getLeaderNum(), vel, dir)&& fabs(Utils::Normalize(pVision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).Dir() - dir)) < PARAM::Math::PI / 3)
                if (shootScore > bestDirectQ) {
                    bestDirectQ = shootScore;
                    bestDirectPoint = candidate;
                    bestDirectNum = result[i * PLAYER_NUM].playerIndex;
                    bestDirectVel = result[i *  PLAYER_NUM].Vel;
                }
            }
        }
    }
    // Chip
    for(int i = POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM; i < POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM * 2; i++) {
        if(result[i * PLAYER_NUM].interTime < /*10*/20 && result[i * PLAYER_NUM].interTime > 0) {
            CGeoPoint candidate(result[i * PLAYER_NUM].interPos.x, result[i * PLAYER_NUM].interPos.y), p1(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), p2(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
//            if(!Utils::isValidChipPass(pVision, leaderPos, candidate)) continue;
//            if(result[i * PLAYER_NUM].playerIndex != leader && !PassPosEvaluate::instance()->validPass(candidate,leaderPos,false)) continue;
//            if(result[i * PLAYER_NUM].playerIndex == leader) continue;
//            if(p0.dist(leaderPos) > 600) continue;
            // if(passValid[i - POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM][1] && ((SELF_PASS && result[i * PLAYER_NUM].playerIndex == leader) || PassPosEvaluate::instance()->validPass(candidate, leaderPos, false)))   {
            if(passValid[i - POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM][1] && PassPosEvaluate::instance()->validPass(candidate, leaderPos, false) && (!TOUCH_MODE || PassPosEvaluate::instance()->canTouch(candidate, leaderPos, vision->ball().Pos()))) {
            chipPoints.push_back(result[i * PLAYER_NUM]);
            // 更新最佳挑射传球点
            // zak add: fit mullerrun
            if(TIKI_TAKA){
                if(pVision->ball().X() < -PARAM::Field::PITCH_LENGTH / 6){
                    std::vector<float> passScores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,BACK_CHIP);
                    float passScore = passScores.front();
                    if (passScore > bestChipPassQ) {
                        bestChipPassQ = passScore;
                        bestChipPassPos = candidate;
                        bestChipPassNum = result[i * PLAYER_NUM].playerIndex;
                        bestChipPassVel = result[i * PLAYER_NUM].Vel;
                        chipPassInfo = passScores;
                    }
                    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,1000),"Receiver on back-pass mode");
                }
                else{
                    // zak change 2023/4/6: idealy, a shooter could get better score using SHOOT mode
                    // therefore, supporters should always consider passing first
                    // float defendDist = 800;
                    // std::vector<int> enemyNearby;
                    // int nearbyEnemyNum = WorldModel::Instance()->getEnemyAmountInArea(leaderPos, defendDist, enemyNearby);
                    // if((nearbyEnemyNum >= 2 || pVision->ball().X() < 2000) && !(pVision->ball().X() > 3500)){
                        // std::vector<float> passScores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,SUPPORT_CHIP);
                        std::vector<float> passScores;
                        if (MessiDecisionNew::Instance()->getAttackState() == CMessiDecisionNew::AttackStates::counterAttack) {
                            passScores = PassPosEvaluate::instance()->evaluateFunc(candidate, leaderPos, COUNTER_PASS);
                        } else if (MessiDecisionNew::Instance()->getAttackState() == CMessiDecisionNew::AttackStates::suppressiveAttack) {
                            passScores = PassPosEvaluate::instance()->evaluateFunc(candidate, leaderPos, SUPPRESSIVE_PASS);
                        } else {
                            passScores = PassPosEvaluate::instance()->evaluateFunc(candidate, leaderPos, PASS);
                        }

                        float passScore = passScores.front();
                        if (passScore > bestChipPassQ) {
                            bestChipPassQ = passScore;
                            bestChipPassPos = candidate;
                            bestChipPassNum = result[i * PLAYER_NUM].playerIndex;
                            bestChipPassVel = result[i * PLAYER_NUM].Vel;
                            chipPassInfo = passScores;
                        }
                        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,1000),"Receiver on supporting mode");
                    // }
                }
                // 更新最佳挑射射门点
                std::vector<float> shootScores =PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,SHOOT_CHIP);
                float shootScore = shootScores.front();
                if(shootScore > bestChipShootQ){
                    bestChipShootQ = shootScore;
                    bestChipShootPos = candidate;
                    bestChipShootNum = result[i * PLAYER_NUM].playerIndex;
                    bestChipShootVel = result[i * PLAYER_NUM].Vel;
                    chipShootInfo = shootScores;
                }
            }else{
                if (pVision->ball().X() < PARAM::Field::PITCH_LENGTH / 4) {
                    std::vector<float> passScores =  PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,PASS);
                    float passScore = passScores.front();
                    if (passScore > bestChipPassQ) {
                        bestChipPassQ = passScore;
                        bestChipPassPos = candidate;
                        bestChipPassNum = result[i * PLAYER_NUM].playerIndex;
                        bestChipPassVel = result[i * PLAYER_NUM].Vel;
                        chipPassInfo = passScores;
                    }
                } else {
                    std::vector<float> passScores =  PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,PASS_CHIP);
                    float passScore = passScores.front();
                    if (passScore > bestChipPassQ) {
                        bestChipPassQ = passScore;
                        bestChipPassPos = candidate;
                        bestChipPassNum = result[i * PLAYER_NUM].playerIndex;
                        bestChipPassVel = result[i * PLAYER_NUM].Vel;
                        chipPassInfo = passScores;
                    }
                }
                
                // 更新最佳挑射射门点
                std::vector<float> shootScores =PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,SHOOT);
                float shootScore = shootScores.front();
                if(shootScore > bestChipShootQ){
                    bestChipShootQ = shootScore;
                    bestChipShootPos = candidate;
                    bestChipShootNum = result[i * PLAYER_NUM].playerIndex;
                    bestChipShootVel = result[i * PLAYER_NUM].Vel;
                    chipShootInfo = shootScores;
                }
            }
            }
        }
    }
    // DEBUG INFO
    if(show_result_info){
        //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, 20), QString("Flat-Pass Q: %1  Player: %2  Vel: %3").arg(bestFlatPassQ).arg(bestFlatPassNum).arg(bestFlatPassVel).toLatin1());
        //GDebugEngine::Instance()->gui_debug_line(leaderPos, bestFlatPassPos, COLOR_GREEN);
        //GDebugEngine::Instance()->gui_debug_msg(bestFlatPassPos, QString("Pass").toLatin1(), COLOR_BLUE);
        //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, 40), QString("Chip-Pass Q: %1  Player: %2  Vel: %3").arg(bestChipPassQ).arg(bestChipPassNum).arg(bestChipPassVel).toLatin1());
        //GDebugEngine::Instance()->gui_debug_line(leaderPos, bestChipPassPos, COLOR_YELLOW);
        //GDebugEngine::Instance()->gui_debug_msg(bestChipPassPos, QString("Pass").toLatin1(), COLOR_ORANGE);
        //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, 60), QString("Flat-Shoot Q: %1  Player: %2  Vel: %3").arg(bestFlatShootQ).arg(bestFlatShootNum).arg(bestFlatShootVel).toLatin1());
        GDebugEngine::Instance()->gui_debug_line(leaderPos, bestFlatShootPos, COLOR_GREEN);
        //GDebugEngine::Instance()->gui_debug_msg(bestFlatShootPos, QString("Shoot").toLatin1(), COLOR_BLUE);
        //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, 80), QString("Chip-Shoot Q: %1  Player: %2  Vel: %3").arg(bestChipShootQ).arg(bestChipShootNum).arg(bestChipShootVel).toLatin1());
        GDebugEngine::Instance()->gui_debug_line(leaderPos, bestChipShootPos, COLOR_YELLOW);
        //GDebugEngine::Instance()->gui_debug_msg(bestChipShootPos, QString("Shoot").toLatin1(), COLOR_ORANGE);
    }
    if (show_pass_lines) {
        if(Utils::IsInField(bestFlatPassPos)){
            GDebugEngine::Instance()->gui_debug_x(bestFlatPassPos, COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_line(leaderPos, bestFlatPassPos, COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_line(bestFlatPassPos, CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0), COLOR_GREEN);
        }
        if(Utils::IsInField(bestChipPassPos)){
            GDebugEngine::Instance()->gui_debug_x(bestChipPassPos, COLOR_YELLOW);
            GDebugEngine::Instance()->gui_debug_line(leaderPos, bestChipPassPos, COLOR_YELLOW);
            GDebugEngine::Instance()->gui_debug_line(bestChipPassPos, CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0), COLOR_YELLOW);
        }
    }
//    printf("pass cnt: %d\n", passPoints.size());
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -3300),QString::number(passPoints.size()).toLatin1(),COLOR_YELLOW);
    if (show_pass_points) {
        std::vector<CGeoPoint> points;
        for(i = 0; i < passPoints.size(); i += 1) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(passPoints[i].interPos.x, passPoints[i].interPos.y), QString("%1").arg(passPoints[i].playerIndex).toLatin1(), COLOR_BLUE);
            points.push_back(CGeoPoint(passPoints[i].interPos.x, passPoints[i].interPos.y));
//            GDebugEngine::Instance()->gui_debug_line(CGeoPoint(passPoints[i].interPos.x, passPoints[i].interPos.y), ballPos, COLOR_GRAY);
//            GDebugEngine::Instance()->gui_debug_line(CGeoPoint(passPoints[i].interPos.x, passPoints[i].interPos.y), pVision->ourplayer(passPoints[i].playerIndex ).Pos(), COLOR_GRAY);
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(passPoints[i].interPos.x, passPoints[i].interPos.y),QString("%1 %2 %3 %4").arg(passPoints[i].Vel).arg(passPoints[i].dir).arg(passPoints[i].interTime).arg(passPoints[i].deltaTime).toLatin1(), COLOR_RED);
        }
        GDebugEngine::Instance()->gui_debug_points(points, COLOR_CYAN);
        points.clear();
        for(int i = 0; i < chipPoints.size(); i += 1) {
            points.push_back(CGeoPoint(chipPoints[i].interPos.x, chipPoints[i].interPos.y));
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(chipPoints[i].interPos.x, chipPoints[i].interPos.y), QString("%1").arg(chipPoints[i].playerIndex).toLatin1(), COLOR_BLUE);
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(chipPoints[i].interPos.x, chipPoints[i].interPos.y),QString("%1 , %2").arg(chipPoints[i].Vel).arg(chipPoints[i].dir).toLatin1(), COLOR_BLUE);
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(chipPoints[i].interPos.x, chipPoints[i].interPos.y), QString("%1").arg(chipPoints[i].interTime).toLatin1(), COLOR_GREEN);
        }
        GDebugEngine::Instance()->gui_debug_points(points, COLOR_ORANGE);
    }
    if(PASS_EVALUATE_DEBUG)
    {
        for(int i = 0; i < flatPassInfo.size(); i += 1) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, 150), QString("FlatPassInfo:").toLatin1(), COLOR_BLUE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -i * 150), std::to_string(flatPassInfo.at(i)).c_str(), COLOR_BLUE);
        }
        for(int i = 0; i < chipPassInfo.size(); i += 1) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, 150), QString("ChipPassInfo:").toLatin1(), COLOR_ORANGE);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, - i * 150), std::to_string(chipPassInfo.at(i)).c_str(), COLOR_ORANGE);
        }
        for(int i = 0; i < flatShootInfo.size(); i += 1) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -850), QString("FlatShootInfo:").toLatin1(), COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -1000 - i * 150), std::to_string(flatShootInfo.at(i)).c_str(), COLOR_GREEN);
        }
        for(int i = 0; i < chipShootInfo.size(); i += 1) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -850), QString("ChipShootInfo:").toLatin1(), COLOR_YELLOW);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000, -1000 - i * 150), std::to_string(chipShootInfo.at(i)).c_str(), COLOR_YELLOW);
        }
    }
}

//计算最佳定位球的点
void CUDAModule::calculateFreeKickPos(){
    while (true) {
        std::vector<CGeoPoint> candidates;
        std::vector<CGeoPoint> candidatesFlat;
        bool static_freekick = true;
        candidates = static_freekick ? PassPosEvaluate::instance()->generateFreeKickPoints_static():PassPosEvaluate::instance()->generateFreeKickPoints();
        candidatesFlat = PassPosEvaluate::instance()->generateFreeKickFlatPoints(vision->ball().Pos());
        vision_to_cuda.Wait();
        float bestScore = -9999;
        for (auto candidate : candidates) {
            if(FREE_KICK_DEBUG) GDebugEngine::Instance()->gui_debug_x(candidate);
            std::vector<float> shootScores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,FREE_KICK);

            float score = shootScores.front();
            if(score > bestScore){
                bestScore = score;

                bestFreeKickPos = candidate;
            }
        }
        float bestFlatScore = -9999;
        for (auto candidateFlat : candidatesFlat) {
            std::vector<float> freeKickFlatScores = PassPosEvaluate::instance()->evaluateFunc(candidateFlat,leaderPos,FREE_KICK_FLAT);
            float scoreFlat = freeKickFlatScores.front();
            if(scoreFlat > bestFlatScore){
                bestFlatScore = scoreFlat;
                freeKickFlatPos = candidateFlat;
            }
        }
        //GDebugEngine::Instance()->gui_debug_msg(bestFreeKickPos, QString("FFF").toLatin1(), COLOR_ORANGE);
        // GDebugEngine::Instance()->gui_debug_msg(freeKickFlatPos, QString("Flatfreekick").toLatin1(), COLOR_ORANGE);
        std::vector<float> bestscores = PassPosEvaluate::instance()->evaluateFunc(bestFreeKickPos,leaderPos,FREE_KICK);
        std::vector<float> bestscoresflat = PassPosEvaluate::instance()->evaluateFunc(freeKickFlatPos,leaderPos,FREE_KICK_FLAT);

        passParameters.clear();
        passParameters.assign(bestscores.begin()+1,bestscores.end());
        passParameters.assign(bestscoresflat.begin()+1,bestscoresflat.end());
        if (saveData)
            cuda_to_data.Signal();
    }
}


//ws
bool CUDAModule::IsTurnTooMuch(CGeoPoint candi)
{
    double theta_thread = 5*PARAM::Math::PI/6;
    const PlayerVisionT& me = this->pVision->ourPlayer(neymar);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    CVector me2candi = candi - me.RawPos();
    double theta = meDir.theta(me2candi);
    if (fabs(theta) > theta_thread) return true;
    else return false;
}

bool CUDAModule::posAcrossPenalty(CGeoPoint candi)
{
    double ourCushion = 1500;
    if (pVision->getValidNum() <= 2) ourCushion = 500;
    double theirCushion = 500;
    const PlayerVisionT& me = this->pVision->ourPlayer(neymar);
    CGeoLine me2Candi(me.RawPos(), candi);
    //judge pos across our penalty
    CGeoPoint ourLeftTop(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2+ourCushion);
    CGeoPoint ourRightDown(-PARAM::Field::PITCH_LENGTH/2+PARAM::Field::PENALTY_AREA_DEPTH+ourCushion, -PARAM::Field::PENALTY_AREA_WIDTH/2-ourCushion);
    CGeoRectangle ourPenaltyRectangle(ourLeftTop, ourRightDown);
    CGeoLineRectangleIntersection melineOurPenaltyIntersection(me2Candi, ourPenaltyRectangle);
    bool InOurPenalty = (melineOurPenaltyIntersection.point1()-candi)*(melineOurPenaltyIntersection.point2()-candi) < 0;
    bool AcrossOurPenalty = (me.RawPos()-melineOurPenaltyIntersection.point1())*(candi-melineOurPenaltyIntersection.point1()) < 0 && (me.RawPos()-melineOurPenaltyIntersection.point2())*(candi-melineOurPenaltyIntersection.point2()) < 0;
    if (melineOurPenaltyIntersection.intersectant() && (InOurPenalty || AcrossOurPenalty)) return true;
    //judge pos across their penalty
    CGeoPoint theirLeftTop(PARAM::Field::PITCH_LENGTH/2-PARAM::Field::PENALTY_AREA_DEPTH-theirCushion, PARAM::Field::PENALTY_AREA_WIDTH/2+theirCushion);
    CGeoPoint theirRightDown(PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PENALTY_AREA_WIDTH/2-theirCushion);
    CGeoRectangle theirPenaltyRectangle(theirLeftTop, theirRightDown);
    CGeoLineRectangleIntersection melineTheirPenaltyIntersection(me2Candi, theirPenaltyRectangle);
    bool InTheirPenalty = (melineTheirPenaltyIntersection.point1()-candi)*(melineTheirPenaltyIntersection.point2()-candi) < 0;
    bool AcrossTheirPenalty = (me.RawPos()-melineTheirPenaltyIntersection.point1())*(candi-melineTheirPenaltyIntersection.point1()) < 0 && (me.RawPos()-melineTheirPenaltyIntersection.point2())*(candi-melineTheirPenaltyIntersection.point2()) < 0;
    if (melineTheirPenaltyIntersection.intersectant() && (InTheirPenalty || AcrossTheirPenalty)) return true;
    return false;
}

bool CUDAModule::posTowardOutField(CGeoPoint candi)
{
    double extendLength = 800;
    const PlayerVisionT& me = this->pVision->ourPlayer(neymar);
    CGeoPoint extendPos = candi + Utils::Polar2Vector(extendLength, (candi-me.RawPos()).dir());
    if (Utils::IsInFieldV2(extendPos, 0)) return false;
    return true;
}

bool CUDAModule::posCollideTeammate(CGeoPoint candi)
{
    float threshold = 4*PARAM::Vehicle::V2::PLAYER_SIZE;
    float passLineDist = 9999;
    CGeoSegment BallLine(this->pVision->ball().Pos(), candi);
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->ourPlayer(i ).Valid())
            continue;
        CGeoPoint targetPos = vision->ourPlayer(i).Pos();
        float dist = std::min(BallLine.dist2Point(targetPos), 1000.0);
        if(dist < passLineDist)
            passLineDist = dist;
    }
    if(passLineDist < threshold){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(this->pVision->ball().Pos().x(),this->pVision->ball().Pos().y()+200),"teammate on route!!!");
        return true;
    }
    else
        return false;
}

//zak add: integrate jugements
bool CUDAModule::routeSafeCheck(CGeoPoint candi)
{
    /*if(IsTurnTooMuch(candi))
        return true;
    else */if(posAcrossPenalty(candi))
        return true;
    else if(posTowardOutField(candi))
        return true;
    return false;
//    else if(posCollideTeammate(candi))
//        return true;
}

//ws
float CUDAModule::calRotateTime(CGeoPoint candi)
{
    const PlayerVisionT& me = this->pVision->ourPlayer(neymar);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    CVector me2candi = candi - me.RawPos();
    double angle_dist = me2candi.theta(meDir);
    double aw_real, time_acc, time_dec, time_flat, rotateTime=0;
    if (fabs(angle_dist) > 0.2)
    {
        double acc_factor = 2.5, wmax = 10, dot_vw = 30;
        compute_motion_1d(-angle_dist, me.RotVel(), 0, dot_vw, dot_vw, wmax, acc_factor, acc_factor, 1.0, aw_real, rotateTime, time_acc, time_dec, time_flat, ROTATE);
    }
    return rotateTime;
}


long getCurrentTime()
{
   struct timeval tv;
   gettimeofday(&tv,NULL);
   return /*tv.tv_sec * 1000 + */tv.tv_usec/* / 1000*/;
}

//ws
void CUDAModule::calculateSelfPass() {
    QMutexLocker locker(&mutex);
//    printf("c/c++ program:%ld\n",getCurrentTime());
    if (neymar == -1)
    {
        return;
    }
    if (!this->pVision->ourPlayer(neymar).Valid() || !Utils::IsInField(selfPassFinalPos)) return;
    int i,j;
    static CGeoPoint last_ball = this->pVision->ball().Pos();   //ballinvalid时ballpos可能是-999999，导致后续计算溢出
    if(this->pVision->ball().Valid()){
        ball->x = this->pVision->ball().Pos().x();
        ball->y = this->pVision->ball().Pos().y();
        last_ball = this->pVision->ball().Pos();
    }
    else{
        ball->x = last_ball.x();
        ball->y = last_ball.y();
    }
    CGeoPoint ballPos = this->pVision->ball().Pos();
    Point target;
    target.x = selfPassFinalPos.x();
    target.y = selfPassFinalPos.y();

    Point predictBallPos;
    CVector meVel = this->pVision->ourPlayer(neymar).Vel();
    float meVelDir = meVel.dir();
    float meVelMod = meVel.mod();
    float pushDist = PUSH_CYCLE*FRAME_PERIOD*meVelMod;
    predictBallPos.x = ball->x + pushDist*cos(meVelDir);
    predictBallPos.y = ball->y + pushDist*sin(meVelDir);
    float dist_ball2target = sqrt(pow(target.x-predictBallPos.x, 2) + pow(target.y-predictBallPos.y, 2));
    int sample_num = int(dist_ball2target/FOOT_DIST + 1);
    nType result[sample_num * STEP_NUM * PLAYER_NUM];
    selfPassPoints.clear();
    for(i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        players[i].Pos.x = this->pVision->ourPlayer(i).Pos().x();
        players[i].Pos.y = this->pVision->ourPlayer(i).Pos().y();
        players[i].Vel.x = this->pVision->ourPlayer(i).VelX();
        players[i].Vel.y = this->pVision->ourPlayer(i).VelY();
        players[i].isValid = this->pVision->ourPlayer(i).Valid();
        if(Utils::InOurPenaltyArea(this->pVision->ourPlayer(i).Pos(), 6*PARAM::Vehicle::V2::PLAYER_SIZE))
            players[i].isValid = false;
    }
    for(i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        players[i + PARAM::Field::MAX_PLAYER].Pos.x = this->pVision->theirPlayer(i).Pos().x();
        players[i + PARAM::Field::MAX_PLAYER].Pos.y = this->pVision->theirPlayer(i).Pos().y();
        players[i + PARAM::Field::MAX_PLAYER].Vel.x = this->pVision->theirPlayer(i).VelX();
        players[i + PARAM::Field::MAX_PLAYER].Vel.y = this->pVision->theirPlayer(i).VelY();
        players[i + PARAM::Field::MAX_PLAYER].isValid = this->pVision->theirPlayer(i).Valid();
        //判断禁区和后卫
//        if(Utils::InTheirPenaltyArea(this->pVision->theirPlayer(i).Pos(), IGNORE_THEIR_GUARD ? 6*PARAM::Vehicle::V2::PLAYER_SIZE : 0))
//            players[i + PARAM::Field::MAX_PLAYER].isValid = false;
        if(Utils::InTheirPenaltyArea(this->pVision->theirPlayer(i).Pos(),6*PARAM::Vehicle::V2::PLAYER_SIZE))
            players[i + PARAM::Field::MAX_PLAYER].isValid = false;
    }
    BestSelfPass(players, ball, target, predictBallPos, sample_num, result, neymar, THEIR_RESPONSE_TIME, IS_SIMULATION);
    bool passValid[sample_num * STEP_NUM];
    float QforSafe[sample_num * STEP_NUM];
    for(i = 0; i < sample_num * STEP_NUM; ++i){ //for every candidate
        passValid[i] = true;
//        QforSafe[i] = 9999;
        QforSafe[i] = 0;
        for(j = 0; j < PLAYER_NUM; ++j){ //for every enemy car
//            /*if (result[i * PLAYER_NUM + j].Q < QforSafe[i])*/ if (j == 15) QforSafe[i] = result[i * PLAYER_NUM + j].Q;
            if (pVision->theirPlayer(j).Valid()) QforSafe[i] += result[i * PLAYER_NUM + j].Q;
            CGeoPoint candi(result[i*PLAYER_NUM].interPos.x, result[i*PLAYER_NUM].interPos.y);
            bool distJudge = (ballPos.dist(candi) < close_thread && !STATIC_MODE) || (ballPos.dist(candi) > far_thread && !STATIC_MODE);
            if(result[i * PLAYER_NUM + j].isValid == 0 || distJudge || routeSafeCheck(candi))
                passValid[i] = 0;
        }
        QforSafe[i] = pVision->getTheirValidNum()>0? QforSafe[i]/pVision->getTheirValidNum() : 0;
    }
    int testFlag = 0;
    std::vector<float> pointsScore;
    bestSelfPassQ = -9999;
    for(i = 0; i < sample_num * STEP_NUM; i++) { //for every candidate
        CGeoPoint candidate(result[i*PLAYER_NUM].interPos.x, result[i*PLAYER_NUM].interPos.y);
        result[i*PLAYER_NUM].isValid = passValid[i];
        selfPassPoints.push_back(result[i*PLAYER_NUM]);
        // score evaluate
//        float pScore = passValid[i] ? QforSafe[i] + PassPosEvaluate::instance()->evaluateSelfPass(candidate, this->pVision->ourPlayer(neymar).Pos(), this->pVision->ourPlayer(neymar).Dir(),  this->pVision->ourPlayer(neymar).RotVel(), selfPassFinalPos) : -9999;
        float pScore = passValid[i] ? SELFPASS_OFFSET + QforSafe[i] * 0.02 + PassPosEvaluate::instance()->evaluateFunc(candidate, this->pVision->ourPlayer(neymar).Pos(), SELF_PASS).front() : -9999;
        pointsScore.push_back(pScore);
        if (pScore > bestSelfPassQ && passValid[i])
        {
            bestSelfPassQ = pScore;
            bestSelfPassPos = candidate;
            testFlag = 1;
        }
    }
    if (bestSelfPassPos.dist(selfPassFinalPos) < 100) bestSelfPassPos = selfPassFinalPos;
    // DEBUG INFO
    if(show_selfpass_debug){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2400), QString("bestSelfPassQ: %1").arg(bestSelfPassQ).toLatin1());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2400), QString("finalSelfPassQ(%1, %2)").arg(selfPassFinalPos.x()).arg(selfPassFinalPos.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2600), QString("selfPassFinalPos: (%1, %2)").arg(selfPassFinalPos.x()).arg(selfPassFinalPos.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2800), QString("bestSelfPassPos: (%1, %2)").arg(bestSelfPassPos.x()).arg(bestSelfPassPos.y()).toLatin1());
    }
    if (show_selfpass_points) {

        std::vector<CGeoPoint> pointsValid;
        std::vector<CGeoPoint> pointsInvalid;
        for(i = 0; i < selfPassPoints.size(); i += 1) {
            if (selfPassPoints[i].isValid){
                CGeoPoint candidatePoint(selfPassPoints[i].interPos.x, selfPassPoints[i].interPos.y);
                pointsValid.push_back(candidatePoint);
                GDebugEngine::Instance()->gui_debug_msg(candidatePoint, QString("%1").arg(pointsScore[i] /*QforDist[i]*/).toLatin1(), 1, 0, 50, 20);
            }
            else
                pointsInvalid.push_back(CGeoPoint(selfPassPoints[i].interPos.x, selfPassPoints[i].interPos.y));

        }
        for (int i =0; i < pointsValid.size(); i++)
        {
            GDebugEngine::Instance()->gui_debug_x(pointsValid.at(i), 2);
        }
//        GDebugEngine::Instance()->gui_debug_points(pointsValid, COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_points(pointsInvalid, COLOR_BLUE);
    }
}

//add by wang lijie，directpass计算应该实时计算，频率更高
void CUDAModule::calculateDirectPass(){

    if(leader == -1)
        return;

    int i,j;
    static nType result[2 * POINT_TYPES* PLAYER_NUM * ANGLE_NUM * DIST_NUM * PLAYER_NUM];
    bestDirectPoint = CGeoPoint(9999, 9999);
    bestDirectQ = -9999;

    for(i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        players[i].Pos.x = this->pVision->ourPlayer(i).Pos().x();
        players[i].Pos.y = this->pVision->ourPlayer(i).Pos().y();
        players[i].Vel.x = this->pVision->ourPlayer(i).VelX();
        players[i].Vel.y = this->pVision->ourPlayer(i).VelY();
        //printf("(vx,vy):(%f,%f)\n",players[i].Vel.x,players[i].Vel.y);
        players[i].isValid = this->pVision->ourPlayer(i).Valid();
        players[i].dir = this->pVision->ourPlayer(i).Dir();
        //判断禁区和后卫
        if(Utils::InOurPenaltyArea(this->pVision->ourPlayer(i).Pos(), 6*PARAM::Vehicle::V2::PLAYER_SIZE))
            players[i].isValid = false;
        if(TaskMediator::Instance()->isGoalie(i))
            players[i].isValid = false;
    }
    for(i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        players[i + PARAM::Field::MAX_PLAYER].Pos.x = this->pVision->theirPlayer(i).Pos().x();
        players[i + PARAM::Field::MAX_PLAYER].Pos.y = this->pVision->theirPlayer(i).Pos().y();
        players[i + PARAM::Field::MAX_PLAYER].Vel.x = this->pVision->theirPlayer(i).VelX();
        players[i + PARAM::Field::MAX_PLAYER].Vel.y = this->pVision->theirPlayer(i).VelY();
        players[i + PARAM::Field::MAX_PLAYER].isValid = this->pVision->theirPlayer(i).Valid();
        players[i + PARAM::Field::MAX_PLAYER].dir = this->pVision->theirPlayer(i).Dir();
        //判断禁区和后卫
        if(Utils::InTheirPenaltyArea(this->pVision->theirPlayer(i).Pos(), SP_IGNORE_THEIR_GUARD ? 6*PARAM::Vehicle::V2::PLAYER_SIZE : 0))
            players[i + PARAM::Field::MAX_PLAYER].isValid = false;
        //printf("%d (%f,%f)\n",i + PARAM::Field::MAX_PLAYER,players[i + PARAM::Field::MAX_PLAYER].Pos.x,players[i + PARAM::Field::MAX_PLAYER].Pos.y);
    }

    players[leader].isValid = false;

    ball->x = leaderPos.x();
    ball->y = leaderPos.y();

    BestPass(players, ball, result, leader, THEIR_RESPONSE_TIME, THEIR_CHIP_RESPONSE_TIME, IS_SIMULATION);
    static bool passValid[POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM][2];

    for(i = 0; i < POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM; ++i){
        ///// i%POINT_TYPES==0 接球车周围撒的点，i%POINT_TYPES==1 传球车前面撒的点
        passValid[i][0] = passValid[i][1] = true;
        for(j = 0; j < PLAYER_NUM; ++j){
            if(result[i * PLAYER_NUM + j].isValid == 0)
                passValid[i][0] = 0;
            if(result[POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM * PLAYER_NUM + i * PLAYER_NUM + j].isValid == 0)
                passValid[i][1] = 0; 
        }
    }
    double flatQ = -9999;
    for(i = 0; i < POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM; i++) {
        if(result[i * PLAYER_NUM].interTime < 10 && result[i * PLAYER_NUM].interTime > 0) {
            CGeoPoint candidate(result[i * PLAYER_NUM].interPos.x, result[i * PLAYER_NUM].interPos.y), p1(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), p2(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
            float vel = result[i * PLAYER_NUM].Vel;
            float dir = result[i * PLAYER_NUM].dir;
            double interTime = result[i * PLAYER_NUM].interTime;
            if(passValid[i][0] && (PassPosEvaluate::instance()->validPass(candidate, leaderPos, true)) && (!TOUCH_MODE || PassPosEvaluate::instance()->canTouch(candidate, leaderPos, vision->ball().Pos()))) {
            passPoints.push_back(result[i * PLAYER_NUM]);
        
            std::vector<float> passScores = PassPosEvaluate::instance()->evaluateFunc(candidate,leaderPos,DIRECT_PASS);
            float passScore = passScores.front();
            if (passScore > flatQ) {
                flatQ = passScore;
            }
            if (passScore > 50 && KickRegulation::instance()->regulateCheck(MessiDecisionNew::Instance()->getLeaderNum(), vel, dir, false, 0.2)
                && fabs(Utils::Normalize(pVision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).Dir() - dir)) < PARAM::Math::PI / 6)
                if (passScore > bestDirectQ) {
                    bestDirectQ = passScore;
                    bestDirectPoint = candidate;
                    bestDirectNum = result[i * PLAYER_NUM].playerIndex;
                    bestDirectVel = result[i *  PLAYER_NUM].Vel;
                }
            }
        
        }
    }
}

void CUDAModule::calculateWeakSidePass(){

    if(leader == -1)
        return;

    int i,j;
    static nType result[2 * POINT_TYPES* PLAYER_NUM * ANGLE_NUM * DIST_NUM * PLAYER_NUM];

    bestWeakSidePos = CGeoPoint(9999, 9999);
    bestWeakSideQ = -9999;

    for(i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        players[i].Pos.x = this->pVision->ourPlayer(i).Pos().x();
        players[i].Pos.y = this->pVision->ourPlayer(i).Pos().y();
        players[i].Vel.x = this->pVision->ourPlayer(i).VelX();
        players[i].Vel.y = this->pVision->ourPlayer(i).VelY();
        //printf("(vx,vy):(%f,%f)\n",players[i].Vel.x,players[i].Vel.y);
        players[i].isValid = this->pVision->ourPlayer(i).Valid();
        players[i].dir = this->pVision->ourPlayer(i).Dir();
        //判断禁区和后卫
        if(Utils::InOurPenaltyArea(this->pVision->ourPlayer(i).Pos(), 6*PARAM::Vehicle::V2::PLAYER_SIZE))
            players[i].isValid = false;
        if(TaskMediator::Instance()->isGoalie(i))
            players[i].isValid = false;
    }
    for(i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        players[i + PARAM::Field::MAX_PLAYER].Pos.x = this->pVision->theirPlayer(i).Pos().x();
        players[i + PARAM::Field::MAX_PLAYER].Pos.y = this->pVision->theirPlayer(i).Pos().y();
        players[i + PARAM::Field::MAX_PLAYER].Vel.x = this->pVision->theirPlayer(i).VelX();
        players[i + PARAM::Field::MAX_PLAYER].Vel.y = this->pVision->theirPlayer(i).VelY();
        players[i + PARAM::Field::MAX_PLAYER].isValid = this->pVision->theirPlayer(i).Valid();
        players[i + PARAM::Field::MAX_PLAYER].dir = this->pVision->theirPlayer(i).Dir();
        //判断禁区和后卫
        if(Utils::InTheirPenaltyArea(this->pVision->theirPlayer(i).Pos(), SP_IGNORE_THEIR_GUARD ? 6*PARAM::Vehicle::V2::PLAYER_SIZE : 0))
            players[i + PARAM::Field::MAX_PLAYER].isValid = false;
        //printf("%d (%f,%f)\n",i + PARAM::Field::MAX_PLAYER,players[i + PARAM::Field::MAX_PLAYER].Pos.x,players[i + PARAM::Field::MAX_PLAYER].Pos.y);
    }

    players[leader].isValid = false;

    ball->x = leaderPos.x();
    ball->y = leaderPos.y();

    BestWeakSidePass(players, ball, result, leader, THEIR_RESPONSE_TIME, THEIR_CHIP_RESPONSE_TIME, IS_SIMULATION);
    static bool passValid[POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM][2];

    for(i = 0; i < POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM; ++i){
        ///// i%POINT_TYPES==0 接球车周围撒的点，i%POINT_TYPES==1 传球车前面撒的点
        passValid[i][0] = passValid[i][1] = true;
        for(j = 0; j < PLAYER_NUM; ++j){
            if(result[i * PLAYER_NUM + j].isValid == 0)
                passValid[i][0] = 0;
            if(result[POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM * PLAYER_NUM + i * PLAYER_NUM + j].isValid == 0)
                passValid[i][1] = 0; 
        }
    }
    for(int i = POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM; i < POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM * 2; i++) {
        if(result[i * PLAYER_NUM].interTime < 20 && result[i * PLAYER_NUM].interTime > 0) {
            CGeoPoint candidate(result[i * PLAYER_NUM].interPos.x, result[i * PLAYER_NUM].interPos.y), p1(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), p2(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
            float vel = result[i * PLAYER_NUM].Vel;
            float dir = result[i * PLAYER_NUM].dir;
            double interTime = result[i * PLAYER_NUM].interTime;
            if(passValid[i - POINT_TYPES * PLAYER_NUM * ANGLE_NUM * DIST_NUM][1] && PassPosEvaluate::instance()->validPass(candidate, leaderPos, false) 
                && (!TOUCH_MODE || PassPosEvaluate::instance()->canTouch(candidate, leaderPos, vision->ball().Pos())) && !Utils::InTheirPenaltyArea(candidate, 100)) {
                passPoints.push_back(result[i * PLAYER_NUM]);
                // GDebugEngine::Instance()->gui_debug_x(candidate, COLOR_GREEN);
                std::vector<float> passScores = PassPosEvaluate::instance()->evaluateFunc(candidate,pVision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).Pos(),WEAK_SIDE_PASS);
                float passScore = passScores.front();
                if (passScore > bestWeakSideQ && passScore > 30 /*&& fabs(Utils::Normalize(pVision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).Dir() - dir)) < PARAM::Math::PI / 3*/) {
                    bestWeakSideQ = passScore;
                    bestWeakSidePos = candidate;
                    bestWeakSideNum = result[i * PLAYER_NUM].playerIndex;
                    bestWeakSideVel = result[i *  PLAYER_NUM].Vel;
                }
            }
        }
    }
}
