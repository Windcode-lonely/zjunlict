#include "OpenACCModule.h"
#include "OpenACCCore.h"
#include "Semaphore.h"
#include "ctime"

extern Semaphore messi_to_cuda;
extern Semaphore vision_to_cuda;
Semaphore openacc_to_data(0);

namespace{
    const bool ACC_DEBUG = true;
    const bool ACC_SHOW_ALL_PATH = false;
}

ACCModule::ACCModule(){
    initACC();    
}

ACCModule::~ACCModule(){
    //free memory
}

void ACCModule::init(const CVisionModule *pVision) {
    this->pVision = pVision;
    ZACCCore::instance()->init_data();
}

void ACCModule::initACC(){
    // load param 
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->SELF_PASS, "Messi/SelfPass", true);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->show_pass_points, "Alert/ShowPassPoints", false);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->show_pass_lines, "Alert/ShowPassLines", false);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->show_run_pos, "Alert/ShowRunPos", false);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->show_heatmap, "HeatMap/Show", false);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->show_other_pos_score, "HeatMap/ShowOtherPos", false);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->show_other_pos_score_2, "HeatMap/ShowOtherPos2", false);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->show_shoot_pos, "HeatMap/ShowShootPos", true);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->show_free_kick_pos, "HeatMap/ShowFreeKickPos", true);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->showWeightNum, "HeatMap/ShowWeightNum", 0);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->show_result_info, "CUDA/ShowResultInfo", false);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->IS_SIMULATION,"Alert/IsSimulation",false);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->FREE_KICK_DEBUG, "FreeKick/DEBUG", false);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->IGNORE_THEIR_GUARD, "Messi/IGNORE_THEIR_GUARD", true);
    ZSS::ZParamManager::instance()->loadParam(ZACCCore::instance()->saveData, "Messi/needUpdateParameters", false);
}

void ACCModule::run(){
    double start,end;
    start = clock();
    updateInfo();
    ZACCCore::instance()->updateBestPass();
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000,2800),QString("best pass score : %1").arg( ZACCCore::instance()->bestFlatPass2Q).toLatin1(), COLOR_CYAN);
    
    if (ACC_DEBUG){

        //-- draw passable and best path
        if (ZACCCore::instance()->PAIR_EXIST){
            drawPath();
        }

        //-- run time
        end = clock();
        cout<<" OpenACC: "<< (double)(end - start)/CLOCKS_PER_SEC * 1000 <<"ms"<<endl;
    
    }
    
}

void ACCModule::drawPath(){
    
    if (ACC_SHOW_ALL_PATH){
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000,2500),QString("passible pairs : %1").arg( ZACCCore::instance()->Pairs.size()).toLatin1(), COLOR_CYAN);
        // for (int i=0; i<ZACCCore::instance()->Pairs.size();i++){
        //     CGeoPoint p1(ZACCCore::instance()->Pairs.at(i).a.x, ZACCCore::instance()->Pairs.at(i).a.y);
        //     CGeoPoint p2(ZACCCore::instance()->Pairs.at(i).b.x, ZACCCore::instance()->Pairs.at(i).b.y);
        //     GDebugEngine::Instance()->gui_debug_line(p1, p2, COLOR_WHITE);
        // }
    }
    

    CGeoPoint p1(ZACCCore::instance()->bestFlatMidPos.x, ZACCCore::instance()->bestFlatMidPos.y);
    CGeoPoint p2(ZACCCore::instance()->bestFlatEndPos.x, ZACCCore::instance()->bestFlatEndPos.y);
    GDebugEngine::Instance()->gui_debug_x(this->leaderPos, COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_line(this->leaderPos, p1, COLOR_GREEN);
    GDebugEngine::Instance()->gui_debug_line(p1, p2, COLOR_GREEN);
}


void ACCModule::uselessFun(){
    ZACCCore::instance()->uselessFun();
}

void ACCModule::setLeader(int _leader){
    this->leader = _leader;
}

void ACCModule::setLeaderPos(CGeoPoint _leaderPos){
    this->leaderPos = _leaderPos;
}

float ACCModule::getBestFlatPass2Q(){
    return ZACCCore::instance()->bestFlatPass2Q;
}

int ACCModule::getBestReceiver2(){
    return ZACCCore::instance()->bestFlatMidNum;
}

CGeoPoint ACCModule::getBestReceiverPos2(){
    return CGeoPoint(ZACCCore::instance()->bestFlatMidPos.x, ZACCCore::instance()->bestFlatMidPos.y);
}

CGeoPoint ACCModule::getBestOtherPos2(){
    return CGeoPoint(ZACCCore::instance()->bestFlatEndPos.x, ZACCCore::instance()->bestFlatEndPos.y);
}

void ACCModule::updateInfo(){
    
    int n = PLAYER_NUM_A; //一支队伍最大球员编号数量
    //update vision
    for (int i=0; i<n; i++){
        ZACCCore::instance()->players[i].Pos.x = this->pVision->ourPlayer(i).Pos().x();
        ZACCCore::instance()->players[i].Pos.y = this->pVision->ourPlayer(i).Pos().y();
        ZACCCore::instance()->players[i].Vel.x = this->pVision->ourPlayer(i).VelX();
        ZACCCore::instance()->players[i].Vel.y = this->pVision->ourPlayer(i).VelY();
        ZACCCore::instance()->players[i].isValid = this->pVision->ourPlayer(i).Valid();
        //判断禁区和后卫
        if(Utils::InOurPenaltyArea(this->pVision->ourPlayer(i).Pos(), 6*PLAYER_SIZE_A))
            ZACCCore::instance()->players[i].isValid = false;

        ZACCCore::instance()->enemies[i].Pos.x = this->pVision->theirPlayer(i).Pos().x();
        ZACCCore::instance()->enemies[i].Pos.y = this->pVision->theirPlayer(i).Pos().y();
        ZACCCore::instance()->enemies[i].Vel.x = this->pVision->theirPlayer(i).VelX();
        ZACCCore::instance()->enemies[i].Vel.y = this->pVision->theirPlayer(i).VelY();
        ZACCCore::instance()->enemies[i].isValid = this->pVision->theirPlayer(i).Valid();
    }
    
    ZACCCore::instance()->_leader = leader;
    // ZACCCore::instance()->leaderPoint.x = this->pVision->ourPlayer(leader).Pos().x();
    // ZACCCore::instance()->leaderPoint.y = this->pVision->ourPlayer(leader).Pos().y();
    ZACCCore::instance()->_leaderPoint.x = leaderPos.x();
    ZACCCore::instance()->_leaderPoint.y = leaderPos.y();
    ZACCCore::instance()->trueLeaderPoint.x = this->pVision->ourPlayer(leader).Pos().x();
    ZACCCore::instance()->trueLeaderPoint.y = this->pVision->ourPlayer(leader).Pos().y();
    ZACCCore::instance()->_ballPoint.x = this->pVision->ball().Pos().x();
    ZACCCore::instance()->_ballPoint.y = this->pVision->ball().Pos().y();
}


bool ACCModule::isSecure(CGeoPoint target, CGeoPoint ballPos, int player, bool is_flat){


}
