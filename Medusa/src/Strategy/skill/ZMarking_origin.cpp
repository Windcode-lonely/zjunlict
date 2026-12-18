#include "ZMarking.h"
#include <skill/Factory.h>
#include "VisionModule.h"
#include "utils.h"
#include "geometry.h"
#include "defence/DefenceInfo.h"
#include "SkillUtils.h"
#include "TaskMediator.h"
namespace {
    bool IF_DEBUG;
    double MAX_ACC;     
    double MAX_VEL;
    // bool USE_CLOSE_MARKING;
}

CZMarking::CZMarking(){
    ZSS::ZParamManager::instance()->loadParam(IF_DEBUG, "Debug/ZMarking", true);
    ZSS::ZParamManager::instance()->loadParam(MAX_ACC,"ZMarking/MAX_ACC",600*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_VEL,"ZMarking/MAX_VEL",800*10);
    // ZSS::ZParamManager::instance()->loadParam(USE_CLOSE_MARKING,"ZMarking/USE_CLOSE_MARKING",true);
	_lastCycle = 0;
}

void CZMarking::plan(const CVisionModule* pVision){
    if ( pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1 ){
		setState(BEGINNING);
    }

	const MobileVisionT& ball = pVision->ball();
	int vecNumber = task().executor;   //我方小车
	int enemyNum = task().ball.Sender;  //敌方
    int pri = task().ball.receiver;
    int flag = task().player.flag;
    bool stop_mode = flag & PlayerStatus::AVOID_STOP_BALL_CIRCLE;
    bool half_field_mode = flag & PlayerStatus::AVOID_HALF_FIELD;

	const PlayerVisionT& me = pVision->ourPlayer(vecNumber);
	const PlayerVisionT& enemy = pVision->theirPlayer(enemyNum);

	CGeoPoint mePos = me.Pos();	
    CGeoPoint enemyPos = enemy.Pos();
    CGeoPoint markingPos = ZSkillUtils::instance()->getZMarkingPos(pVision, vecNumber, enemyNum, pri, flag);

	double me2ballDir = CVector(ball.Pos() - mePos).dir();
	double me2targetDir = CVector(markingPos - mePos).dir();

	TaskT MarkingTask(task());
    if(stop_mode) MarkingTask.player.flag |= PlayerStatus::AVOID_STOP_BALL_CIRCLE;

    MarkingTask.player.angle = me2ballDir;
    // MarkingTask.player.angle = me2targetDir;

    MarkingTask.player.pos = markingPos;
    if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_arc(MarkingTask.player.pos, 180, 0.0f, 360.0f);
    if(half_field_mode) {
        MarkingTask.player.specify_path_plan_area = true;
//        if(MarkingTask.player.pos.x() > -15) MarkingTask.player.pos.setX(-15);
    }
    if(enemy.Valid()){
        DefenceInfo::Instance()->setMarkList(pVision,vecNumber,enemyNum);
        DefenceInfo::Instance()->setMarkMode(vecNumber,enemyNum,false);
    }

    if(IF_DEBUG && enemy.Valid()){
        GDebugEngine::Instance()->gui_debug_line(enemyPos,MarkingTask.player.pos,COLOR_GRAY);
    }
    MarkingTask.player.flag = (flag | PlayerStatus::ALLOW_DSS);// use DSS add by Wang in 2019.5.29

    CVector enemy2ball = ball.RawPos() - enemy.Pos();
    CVector me2ball = ball.RawPos() - me.RawPos();

    double theta_1 = Utils::Normalize(enemy.Vel().dir() - enemy2ball.dir());//夹角 = 速度线 - 球线
    double enemyVn = enemy.Vel().mod()*sin(theta_1);
    double enemyVt = enemy.Vel().mod()*cos(theta_1);
    double meVn = enemyVn * me2ball.mod() / enemy2ball.mod();
    double meVt = enemyVt * me2ball.mod() / enemy2ball.mod();

    double theta_2 = atan2(meVn, meVt);
    double meVelDir = Utils::Normalize(theta_2 + me2ball.dir());//速度线 = 夹角 + 球线
    double meVelMod = 200*10;//sqrt(meVn*meVn + meVt*meVt);
    if(enemy.Vel().mod() <  50*10) meVelMod = 0;
//    if(Utils::InOurPenaltyArea(MarkingTask.player.pos + Utils::Polar2Vector(meVelMod/3, meVelDir), PARAM::Vehicle::V2::PLAYER_SIZE) 
// || Utils::InTheirPenaltyArea(MarkingTask.player.pos + Utils::Polar2Vector(meVelMod/3, meVelDir), PARAM::Vehicle::V2::PLAYER_SIZE)) meVelMod = 0;

    MarkingTask.player.vel = Utils::Polar2Vector(meVelMod, meVelDir); 
    // MarkingTask.player.vel = Utils::Polar2Vector(0, meVelDir);
    MarkingTask.player.max_acceleration = MAX_ACC;
    MarkingTask.player.max_deceleration = MAX_ACC;
    MarkingTask.player.max_speed = MAX_VEL;

    setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(MarkingTask));

	_lastCycle = pVision->getCycle();
	CStatedTask::plan(pVision);
}


CPlayerCommand* CZMarking::execute(const CVisionModule* pVision){
	if( subTask() ) return subTask()->execute(pVision);
    return nullptr;
}
