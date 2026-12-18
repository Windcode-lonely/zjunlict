#include "Factory.h"
#include <TaskMediator.h>

#include <misc_types.h>
#include <WorldModel.h>
#include "CommandFactory.h"
#include "GDebugEngine.h"

/************************************************************************/
/*								concrete skill							*/
/************************************************************************/
//1.atom skills(TODO)
#include "GotoPosition.h"
#include "GotoPositionNew.h"
#include "GoImmortalRush.h"
#include "SmartGotoPosition.h"
#include "SmoothGoto.h"

//2.basic skills(TODO)
#include "StopRobot.h"
#include "Speed.h"
#include "OpenSpeed.h"
#include "InterceptBallV3.h"
#include "CrazyPush.h"
#include "GoAndTurnKickV3.h"
#include "ChaseKickV2.h"
#include "ChaseKickV3.h"
#include "ZChaseKick.h"
#include "TouchKick.h"
#include "PenaltyDefV2.h"
#include "StaticGetBallNew.h"
#include "GetBallV4.h"
#include "FreeKickoff.h"
#include "SlowGetBall.h"
#include "ZMarking.h"
#include "ZBlocking.h"
#include "GetBallV3.h"
#include "ReceivePass.h"
#include "PenaltyKick2017V1.h"
#include "PenaltyKick2017V2.h"
#include "GoAvoidShootLine.h"
#include "DribbleTurn.h"
#include "MarkingFront.h"
#include "DribbleTurnKick.h"
#include "InterceptBallV7.h"
#include "InterceptTouch.h"
#include "OpenSpeedCircle.h"
#include "ZGoalie.h"
#include "zhelper.h"
#include "ZPass.h"
#include "FetchBall.h"
#include "ZSupport.h"
#include "ZAttack.h"
#include "ZAttackNew.h"
// #include "XBox.h"
#include "ZCirclePass.h"
#include "HoldBall.h"
#include "GoAndTurnKickV4.h"
#include "ZBreak.h"
#include "zdrag.h"
#include "SmartGotoPositionV3.h"
#include "zback.h"
#include "Casillas.h"
#include "GotoPositionV3.h"
#include "CircleMotion.h"
#include "CircleMotionV2.h"
#include "ChaseBall.h"
#include "DubinsGoto.h"
#include "SelfPass.h"
#include "SiuuuBack.h"
#include "GamepadControl.h"
#include "ZPenaltyKick.h"
#include "ZPenaltyDef.h"
#include "NonzeroInter.h"
#include "FacingPass.h"
#include "ZPenaltyGet.h"


/************************************************************************/
/*                      TaskFactoryV2									*/
/* 请注意:																*/
/* 上层（CStatedScriptPlay) 通过调用 CBasicPlay 中的 setTask() 设定任务	*/
/* 并将每个策略执行小车对应的任务存放在 TaskMediator 里面				*/
/* 执行（ActionModule）通过任务的 execute() 接口生成任务小车对应的指令	*/
/************************************************************************/

//////////////////////////////////////////////////////////////////////////
// an template used as a task pool for storing tasks for executing player
template < class CTaskType >
CPlayerTask* CTaskFactoryV2::MakeTask(const TaskT& task )
{
	static CTaskType taskPool[PARAM::Field::MAX_PLAYER];
	taskPool[task.executor].reset(task);
	return &taskPool[task.executor];
}

//////////////////////////////////////////////////////////////////////////
// current now debugged skill for game

CPlayerTask* CTaskFactoryV2::SmoothGoto(const TaskT& task){
    return MakeTask< CSmoothGoto >(task);
}

CPlayerTask* CTaskFactoryV2::GotoPosition(const TaskT& task) {
    return MakeTask< CGotoPositionV2 >(task);
}

CPlayerTask* CTaskFactoryV2::GotoPositionNew(const TaskT& task) {
    return MakeTask< CGotoPositionV3 >(task);
}

CPlayerTask* CTaskFactoryV2::SmartGotoPosition(const TaskT& task) {
    return MakeTask< CSmartGotoPositionV3 >(task);
}

CPlayerTask* CTaskFactoryV2::GoImmortalRush(const TaskT& task) {
    return MakeTask< CGoImmortalRush >(task);
}

CPlayerTask* CTaskFactoryV2::GoAvoidShootLine(const TaskT& task){
	return MakeTask< CGoAvoidShootLine>(task);
}

CPlayerTask* CTaskFactoryV2::StopRobot(const TaskT& task) {
	return MakeTask< CStopRobotV2 >(task);
}

CPlayerTask	* CTaskFactoryV2::Speed(const TaskT& task) {
	return MakeTask< CSpeed >(task);
}

CPlayerTask	* CTaskFactoryV2::OpenSpeed(const TaskT& task) {
	return MakeTask< COpenSpeed >(task);
}

CPlayerTask * CTaskFactoryV2::OpenSpeedCircle(const TaskT &task) {
    return MakeTask< COpenSpeedCircle >(task);
}

CPlayerTask * CTaskFactoryV2::CircleMove(const TaskT &task){
    return MakeTask< CCircleMotion > (task);
}

CPlayerTask * CTaskFactoryV2::CircleMoveV2(const TaskT &task){
    return MakeTask< CCircleMotionV2 > (task);
}

CPlayerTask * CTaskFactoryV2::ChaseBall(const TaskT &task){
    return MakeTask< CChaseBall > (task);
}

CPlayerTask * CTaskFactoryV2::DubinsGoto(const TaskT &task){
    return MakeTask< CDubinsGoto > (task);
}

CPlayerTask * CTaskFactoryV2::SelfPass(const TaskT &task){
    return MakeTask< CSelfPass > (task);
}

CPlayerTask* CTaskFactoryV2::StaticGetBallNew(const TaskT& task) {
	return MakeTask< CStaticGetBallNew >(task);
}

CPlayerTask* CTaskFactoryV2::NoneTrajGetBall(const TaskT& task) {
    return MakeTask< CGetBallV3 >(task);
}

CPlayerTask* CTaskFactoryV2::GetBallV4(const TaskT& task) {
	return MakeTask< CGetBallV4 >(task);
}

CPlayerTask* CTaskFactoryV2::FreeKickoff(const TaskT& task) {
    return MakeTask< CFreeKickoff >(task);
}

CPlayerTask* CTaskFactoryV2::ZGoalie(const TaskT& task) {
    return MakeTask< CZGoalie >(task);
}

CPlayerTask* CTaskFactoryV2::ZHelper(const TaskT& task) {
    return MakeTask< CZHelper >(task);
}


CPlayerTask* CTaskFactoryV2::CCasillas(const TaskT &task){
    return MakeTask< Casillas> (task);
}

CPlayerTask* CTaskFactoryV2::ChaseKickV1(const TaskT& task) {
    return MakeTask< CZChaseKick >(task);
}

CPlayerTask* CTaskFactoryV2::ChaseKickV2(const TaskT& task){
	return MakeTask< CChaseKickV2>(task);
}

CPlayerTask* CTaskFactoryV2::ChaseKickV3(const TaskT& task){
	return MakeTask< CChaseKickV3>(task);
}

CPlayerTask* CTaskFactoryV2::ZChaseKick(const TaskT& task){
    return MakeTask< CZChaseKick>(task);
}

CPlayerTask* CTaskFactoryV2::TouchKick(const TaskT& task) {
	return MakeTask< CTouchKick >(task);
}

CPlayerTask* CTaskFactoryV2::InterceptBallV3(const TaskT& task) {
	return MakeTask< CInterceptBallV3>(task);
}

CPlayerTask* CTaskFactoryV2::MarkingFront(const TaskT& task) {
	return MakeTask< CMarkingFront >(task);
}

CPlayerTask* CTaskFactoryV2::CarzyPush(const TaskT& task){
	return MakeTask<CCrazyPush>(task);
}

CPlayerTask* CTaskFactoryV2::PenaltyDefV2(const TaskT& task) {
	return MakeTask< CPenaltyDefV2 >(task);
}

CPlayerTask* CTaskFactoryV2::GoAndTurnKickV3(const TaskT& task) {
	return MakeTask< CGoAndTurnKickV3 >(task);
}

CPlayerTask* CTaskFactoryV2::SlowGetBall(const TaskT& task) {
	return MakeTask< CSlowGetBall >(task);
}

CPlayerTask* CTaskFactoryV2::ZMarking(const TaskT& task) {
	return MakeTask< CZMarking >(task);
}


CPlayerTask* CTaskFactoryV2::ZBlocking(const TaskT& task) {
    return MakeTask< CZBlocking >(task);
}

CPlayerTask* CTaskFactoryV2::ReceivePass(const TaskT& task) {
	return MakeTask< CReceivePass >(task);
}

CPlayerTask* CTaskFactoryV2::InterceptBallV7(const TaskT& task)
{
	return MakeTask< CInterceptBallV7 >(task);
}

CPlayerTask* CTaskFactoryV2::PenaltyKick2017V1(const TaskT& task) {
	return MakeTask<CPenaltyKick2017V1>(task);
}

CPlayerTask* CTaskFactoryV2::PenaltyKick2017V2(const TaskT& task) {
	return MakeTask<CPenaltyKick2017V2>(task);
}

CPlayerTask* CTaskFactoryV2::DribbleTurn(const TaskT& task){
	return MakeTask<CDribbleTurn>(task);
}

CPlayerTask* CTaskFactoryV2::ZPass(const TaskT& task){
    return MakeTask<CZPass>(task);
}

CPlayerTask* CTaskFactoryV2::FetchBall(const TaskT& task){
    return MakeTask<CFetchBall>(task);
}

CPlayerTask* CTaskFactoryV2::ZSupport(const TaskT& task){
    return MakeTask<CZSupport>(task);
}

CPlayerTask* CTaskFactoryV2::ZBreak(const TaskT &task){
    return MakeTask<CZBreak>(task);
}

CPlayerTask* CTaskFactoryV2::ZAttack(const TaskT& task){
    return MakeTask<CZAttack>(task);
}

CPlayerTask* CTaskFactoryV2::ZAttackNew(const TaskT& task){
    return MakeTask<CZAttackNew>(task);
}
// CPlayerTask* CTaskFactoryV2::XBox(const TaskT& task){
//     return MakeTask<CXBox>(task);
// }

CPlayerTask* CTaskFactoryV2::ZCirclePass(const TaskT& task){
    return MakeTask<CZCirclePass>(task);
}

CPlayerTask* CTaskFactoryV2::DribbleTurnKick(const TaskT& task){
	return MakeTask<CDribbleTurnKick>(task);
}

CPlayerTask* CTaskFactoryV2::InterceptTouch(const TaskT& task) {
	return MakeTask<CInterceptTouch>(task);
}

CPlayerTask* CTaskFactoryV2::HoldBall(const TaskT &task){
    return MakeTask<CHoldBall>(task);
}

CPlayerTask* CTaskFactoryV2::GoAndTurnKickV4(const TaskT &task){
    return MakeTask<CGoAndTurnKickV4>(task);
}

CPlayerTask* CTaskFactoryV2::ZDrag(const TaskT &task){
    return MakeTask<CZDrag>(task);
}

CPlayerTask* CTaskFactoryV2::ZBack(const TaskT &task){
    return MakeTask<CZBack>(task);
}

CPlayerTask* CTaskFactoryV2::SiuuBack(const TaskT &task){
    return MakeTask<SiuuuBack>(task);
}

CPlayerTask* CTaskFactoryV2::GamepadControl(const TaskT &task){
    return MakeTask<CGamepadControl>(task);
}

CPlayerTask* CTaskFactoryV2::ZPenaltyKick(const TaskT& task){
    return MakeTask<CZPenaltyKick>(task);
}


CPlayerTask* CTaskFactoryV2::ZPenaltyDef(const TaskT& task) {
    return MakeTask< CZPenaltyDef >(task);
}

CPlayerTask* CTaskFactoryV2::NonzeroInter(const TaskT& task) {
    return MakeTask< CNonzeroInter >(task);
}

CPlayerTask* CTaskFactoryV2::FacingPass(const TaskT& task) {
    return MakeTask< CFacingPass >(task);
}

CPlayerTask* CTaskFactoryV2::ZPenaltyGet(const TaskT& task) {
	return MakeTask< CZPenaltyGet >(task);
}
//////////////////////////////////////////////////////////////////////////
// define the namespace used to provide interface for task calling
namespace PlayerRole {
	CPlayerTask* makeItStop(const int num, const int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->StopRobot(playerTask);
	}
	CPlayerTask* makeItGoto(const int num, const CGeoPoint& target, const double dir, const int flags, const int sender)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.pos = target;
        playerTask.player.vel = CVector(0.0,0.0);
		playerTask.player.rotvel = 0;
		playerTask.player.angle = dir;
		playerTask.player.flag = flags;
		playerTask.ball.Sender = sender;
		return TaskFactoryV2::Instance()->SmartGotoPosition(playerTask);
	}
    CPlayerTask* makeItSmooth(const int num){
        static TaskT playerTask;
        playerTask.executor = num;
        return TaskFactoryV2::Instance()->SmoothGoto(playerTask);
    }
	CPlayerTask* makeItGoto(const int num, const CGeoPoint& target, const double dir, const CVector& vel, const double rotvel, const int flags, const int sender)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.pos = target;
		playerTask.player.angle = dir;
		playerTask.player.vel = vel;
		playerTask.player.rotvel = rotvel;
		playerTask.player.flag = flags;
		playerTask.ball.Sender = sender;
		return TaskFactoryV2::Instance()->SmartGotoPosition(playerTask);
	}

    CPlayerTask* makeItGoto(const int num, const CGeoPoint& target, const double dir, const CVector& vel, const double rotVel, const double maxAcc, const double maxRotAcc, const double maxSpeed, const double maxRotSpeed, const int flags, const int sender) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.angle = dir;
        playerTask.player.vel = vel;
        playerTask.player.rotvel = rotVel;
        playerTask.player.max_acceleration = maxAcc;
        playerTask.player.max_rot_acceleration = maxRotAcc;
        playerTask.player.max_speed = maxSpeed;
        playerTask.player.max_rot_speed = maxRotSpeed;
        playerTask.player.flag = flags;
        playerTask.ball.Sender = sender;
        return TaskFactoryV2::Instance()->SmartGotoPosition(playerTask);
    }


	CPlayerTask* makeItSimpleGoto(const int num, const CGeoPoint& target, const double dir, const int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.pos = target;
		playerTask.player.vel = CVector(0.0,0.0);
		playerTask.player.rotvel = 0;
		playerTask.player.angle = dir;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->GotoPosition(playerTask);
	}


	CPlayerTask* makeItSimpleGoto(const int num, const CGeoPoint& target, const double dir, const CVector& vel, const double rotvel, const int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.pos = target;
		playerTask.player.angle = dir;
		playerTask.player.vel = vel;
		playerTask.player.rotvel = rotvel;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->GotoPosition(playerTask);
	}

    CPlayerTask* makeItSimpleGoto(const int num, const CGeoPoint& target, const double dir, const CVector& vel, const double rotVel, const double maxAcc, const double maxRotAcc, const double maxSpeed, const double maxRotSpeed, const int flags) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.angle = dir;
        playerTask.player.vel = vel;
        playerTask.player.rotvel = rotVel;
        playerTask.player.max_acceleration = maxAcc;
        playerTask.player.max_rot_acceleration = maxRotAcc;
        playerTask.player.max_speed = maxSpeed;
        playerTask.player.max_rot_speed = maxRotSpeed;
        playerTask.player.flag = flags;
        return TaskFactoryV2::Instance()->GotoPosition(playerTask);
    }

    CPlayerTask* makeItSmartGoto(const int num, const CGeoPoint& target, const double dir, const int flags)
    {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.vel = CVector(0.0,0.0);
        playerTask.player.rotvel = 0;
        playerTask.player.angle = dir;
        playerTask.player.flag = flags;
        return TaskFactoryV2::Instance()->SmartGotoPosition(playerTask);
    }

    CPlayerTask* makeItSmartGoto(const int num, const CGeoPoint& target, const double dir, const CVector& vel, const double rotvel, const int flags)
    {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.angle = dir;
        playerTask.player.vel = vel;
        playerTask.player.rotvel = rotvel;
        playerTask.player.flag = flags;
        return TaskFactoryV2::Instance()->SmartGotoPosition(playerTask);
    }

    CPlayerTask* makeItSmartGoto(const int num, const CGeoPoint& target, const double dir, const CVector& vel, const double rotVel, const double maxAcc, const double maxRotAcc, const double maxSpeed, const double maxRotSpeed, const int flags) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.angle = dir;
        playerTask.player.vel = vel;
        playerTask.player.rotvel = rotVel;
        playerTask.player.max_acceleration = maxAcc;
        playerTask.player.max_rot_acceleration = maxRotAcc;
        playerTask.player.max_speed = maxSpeed;
        playerTask.player.max_rot_speed = maxRotSpeed;
        playerTask.player.flag = flags;
        return TaskFactoryV2::Instance()->SmartGotoPosition(playerTask);
    }


	CPlayerTask* makeItCrazyPush(const int num, double faceDir)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = faceDir;
		return TaskFactoryV2::Instance()->CarzyPush(playerTask);
	}
	CPlayerTask* makeItRun(const int num, const double speedX, const double speedY, const double rotSpeed, int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.speed_x = speedX;
		playerTask.player.speed_y = speedY;
		playerTask.player.rotate_speed = rotSpeed;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->Speed(playerTask);
	}
    CPlayerTask* makeItOpenRun(const int num, const double speedX, const double speedY, const double rotSpeed, const double acc, int usedir, int flag, CGeoPoint targetPos, double power)
    {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.speed_x = speedX;
        playerTask.player.speed_y = speedY;
        playerTask.player.rotate_speed = rotSpeed;
        playerTask.player.max_acceleration = acc;
        playerTask.player.use_dir = usedir;
        playerTask.player.flag = flag;
        playerTask.player.pos = targetPos;
        playerTask.player.kickpower = power;
        return TaskFactoryV2::Instance()->OpenSpeed(playerTask);
    }

	CPlayerTask* makeItStaticGetBallNew(const int num, const double dir, CVector finalVel, int flags, double StopDist, CTRL_METHOD mode)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = dir;
		playerTask.player.vel = finalVel;
		playerTask.player.flag = flags;
		playerTask.player.rotvel = StopDist;
		playerTask.player.specified_ctrl_method = mode;
		return TaskFactoryV2::Instance()->StaticGetBallNew(playerTask);
	}

	CPlayerTask* makeItNoneTrajGetBall(const int num,const double dir,CVector finalVel,int flags,double StopDist,CTRL_METHOD mode)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = dir;
		playerTask.player.vel = finalVel;
		playerTask.player.flag = flags;
		playerTask.player.rotvel = StopDist;
		playerTask.player.specified_ctrl_method = mode;
		return TaskFactoryV2::Instance()->NoneTrajGetBall(playerTask);
	}

	CPlayerTask* makeItChaseKickV1(const int num, double faceDir, int flags,bool isChip)
	//重载 add by gty 17-3-26
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = faceDir;
		playerTask.player.flag = flags;
		playerTask.player.ischipkick = isChip;
		return TaskFactoryV2::Instance()->ChaseKickV1(playerTask);
	}
	CPlayerTask* makeItChaseKickV1(const int num,double faceDir,int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = faceDir;
		playerTask.player.flag = flags;
        return TaskFactoryV2::Instance()->ZChaseKick(playerTask);
	}

	CPlayerTask* makeItChaseKickV2(const int num,double faceDir,int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = faceDir;
		//playerTask.player.ischipkick = isChip;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->ChaseKickV2(playerTask);
	}

    CPlayerTask* makeItChaseKickV3(const int num, const int kick_flag, const CGeoPoint& pos, const CGeoPoint& waitPos, const double power, const double precision)
	{
		static TaskT playerTask;
		playerTask.executor = num;
        playerTask.player.kick_flag = kick_flag;
        //playerTask.player.angle = targetdir;
		playerTask.player.pos = pos;
		playerTask.player.kickpower = waitPos.x();
		playerTask.player.chipkickpower = waitPos.y();
        playerTask.player.rotdir =power;
        playerTask.player.kickprecision = precision;
		return TaskFactoryV2::Instance()->ChaseKickV3(playerTask);
	}

    CPlayerTask* makeItZChaseKick(const int num,double faceDir,int flags)
    {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.angle = faceDir;
        //playerTask.player.ischipkick = isChip;
        playerTask.player.flag = flags;
        return TaskFactoryV2::Instance()->ZChaseKick(playerTask);
    }

	CPlayerTask* makeItTouchKick(const int num,double kickDir, bool isPass, int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = kickDir;
		playerTask.player.ispass = isPass;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->TouchKick(playerTask);
	}

	CPlayerTask* makeItInterKickV3(const int num, const double dir, const int flags,const bool kickway)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = dir;
		playerTask.player.flag = flags;
		playerTask.player.ischipkick = kickway;

		//		playerTask.player.pos = target;
		return TaskFactoryV2::Instance()->InterceptBallV3(playerTask);
	}


	CPlayerTask* makeItMarkingFront(const int num,const int markNum,const double kickDir,const int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.ball.Sender=markNum;
		playerTask.player.angle = kickDir;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->MarkingFront(playerTask);
	}
    CPlayerTask* makeItGetBallV4(const int num, const int kick_flag, const CGeoPoint& pos, const CGeoPoint& waitPos, const double power, const double precision)
	{
		static TaskT playerTask;
		playerTask.executor = num;
        playerTask.player.kick_flag = kick_flag;
        //playerTask.player.angle = targetdir;
		playerTask.player.pos = pos;
		playerTask.player.kickpower = waitPos.x();
		playerTask.player.chipkickpower = waitPos.y();
        playerTask.player.rotdir =power;
        playerTask.player.kickprecision = precision;
		return TaskFactoryV2::Instance()->GetBallV4(playerTask);
	}

    CPlayerTask* makeItFreeKickoff(const int num, const CGeoPoint & passPos, const double power, const int flag, const double precision)
    {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = passPos;
        playerTask.player.kickpower = power;
        playerTask.player.flag = flag;
        playerTask.player.kickprecision = precision;
        return TaskFactoryV2::Instance()->FreeKickoff(playerTask);
    }

    CPlayerTask* makeItZGoalie(const int runner,const CGeoPoint& pos,const int power,const int kick_flag){
        static TaskT playerTask;
        playerTask.executor = runner;
        playerTask.player.kick_flag = kick_flag;
        playerTask.player.pos = pos;
        playerTask.player.kickpower = power;
        return TaskFactoryV2::Instance()->ZGoalie(playerTask);
    }

    CPlayerTask* makeItZHelper(const int runner, const int enemyNum){
        static TaskT playerTask;
        playerTask.executor = runner;
        playerTask.ball.Sender = enemyNum;
        return TaskFactoryV2::Instance()->ZHelper(playerTask);
    }

    CPlayerTask* makeItCasillas(const int runner,const CGeoPoint& pos,const int power,const int kick_flag){
        static TaskT playerTask;
        playerTask.executor = runner;
        playerTask.player.kick_flag = kick_flag;
        playerTask.player.pos = pos;
        playerTask.player.kickpower = power;
        return TaskFactoryV2::Instance()->CCasillas(playerTask);
    }

	CPlayerTask* makeItGoAndTurnKickV3(const int num ,const double targetdir,int circleNum,const double fixAngle,const double maxAcc,const int radius,const int numPerCir,const double gotoPre,const double gotoDist,const double adjustPre,const double kickprecision,const int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = targetdir;
		playerTask.player.flag = flags;
		playerTask.ball.angle = circleNum;
		playerTask.player.kickprecision = kickprecision;
		playerTask.player.rotate_speed = fixAngle;
		playerTask.player.max_acceleration = maxAcc;
		playerTask.player.rotvel = radius;
		playerTask.player.chipkickpower = numPerCir;
		playerTask.player.kickpower = gotoPre;
		playerTask.player.max_deceleration = gotoDist;
		playerTask.player.speed_x = adjustPre;
		return TaskFactoryV2::Instance()->GoAndTurnKickV3(playerTask);
	}

	CPlayerTask* makeItSlowGetBall(const int num, const double dir, const int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = dir;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->SlowGetBall(playerTask);
	}

    CPlayerTask* makeItZMarkEnemy(const int num, const int oppNum, const int priority, const int flag)
	{
		static TaskT playerTask;
		playerTask.executor = num;
        playerTask.ball.Sender = oppNum;
        playerTask.ball.receiver = priority;
        playerTask.player.flag = flag;
		return TaskFactoryV2::Instance()->ZMarking(playerTask);
	}

    CPlayerTask* makeItAMarkEnemy(const int num, const int enemyNum, const CGeoPoint pos)
    {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.ball.Sender = enemyNum;
        playerTask.player.pos = pos;
        return TaskFactoryV2::Instance()->ZBlocking(playerTask);
    }

	CPlayerTask* makeItReceivePass(const int num, const double dir, const int flags)
	{
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = dir;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->ReceivePass(playerTask);
	}

	CPlayerTask* makeItPenaltyGoalieV2(const int num, const int flags) {
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.flag = flags;
		return TaskFactoryV2::Instance()->PenaltyDefV2(playerTask);
	}

	CPlayerTask* makeItPenaltyKick2017V1(const int num, const int flag /* = 0 */) {
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.flag = flag;
		return TaskFactoryV2::Instance()->PenaltyKick2017V1(playerTask);
	}

	CPlayerTask* makeItPenaltyKick2017V2(const int num, const int flag /* = 0 */) {
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.flag = flag;
		return TaskFactoryV2::Instance()->PenaltyKick2017V2(playerTask);
	}

	CPlayerTask* makeItDribbleTurn(const int num, const double finalDir, const double pre) {
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.angle = finalDir;
		playerTask.player.speed_x = pre;
		return TaskFactoryV2::Instance()->DribbleTurn(playerTask);
	}

    CPlayerTask* makeItZPass(const int num,const CGeoPoint& target, const double power, const int kick_flag, const double precision) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.kickpower = power;
        playerTask.player.kick_flag = kick_flag;
        playerTask.player.kickprecision = precision;
        return TaskFactoryV2::Instance()->ZPass(playerTask);
    }

    CPlayerTask* makeItFetchBall(const int num,const CGeoPoint& target, const double power, const int flag) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.kickpower = power;
        playerTask.player.kick_flag = flag;
        return TaskFactoryV2::Instance()->FetchBall(playerTask);
    }

    CPlayerTask* makeItZSupport(const int num) {
        static TaskT playerTask;
        playerTask.executor = num;
        return TaskFactoryV2::Instance()->ZSupport(playerTask);
    }

    CPlayerTask* makeItZBreak(const int num,const CGeoPoint& target, const double power, const int kick_flag, const double precision, const bool is_penalty) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.kickpower = power;
        playerTask.player.kick_flag = kick_flag;
        playerTask.player.kickprecision = precision;
        playerTask.player.ispass = is_penalty;
        return TaskFactoryV2::Instance()->ZBreak(playerTask);
    }

    // CPlayerTask* makeItXBox(const int num, const CGeoPoint& target) {
    //     static TaskT playerTask;
    //     playerTask.executor = num;
    //     playerTask.player.pos = target;
    //     return TaskFactoryV2::Instance()->XBox(playerTask);
    // }

    CPlayerTask* makeItZAttack(const int num, const CGeoPoint& target, const CGeoPoint& waitPos, const double power, const int kick_flag, const double precision) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.kickpower = waitPos.x();
		playerTask.player.chipkickpower = waitPos.y();
        playerTask.player.rotdir = power;
        playerTask.player.kick_flag = kick_flag;
        playerTask.player.kickprecision = precision;
        return TaskFactoryV2::Instance()->ZAttack(playerTask);
    }

    CPlayerTask* makeItZAttackNew(const int num, const CGeoPoint& target, const CGeoPoint& waitPos, const double power, const int kick_flag, const double precision) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.kickpower = waitPos.x();
		playerTask.player.chipkickpower = waitPos.y();
        playerTask.player.rotdir = power;
        playerTask.player.kick_flag = kick_flag;
        playerTask.player.kickprecision = precision;
        return TaskFactoryV2::Instance()->ZAttackNew(playerTask);
    }

    CPlayerTask* makeItZCirclePass(const int num, CGeoPoint target, const double power, const int kick_flag) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.kickpower = power;
        playerTask.player.kick_flag = kick_flag;
        return TaskFactoryV2::Instance()->ZCirclePass(playerTask);
    }

	CPlayerTask* makeItDribbleTurnKick(const int num, const double finalDir, const double turnRotVel,const double kickPower) {
		static TaskT playerTask;
		playerTask.executor = num;
        playerTask.player.angle = finalDir;
        playerTask.player.rotvel=turnRotVel;
		playerTask.player.kickpower=kickPower;
		return TaskFactoryV2::Instance()->DribbleTurnKick(playerTask);
	}


    CPlayerTask* makeItInterceptTouch(const int num, const CGeoPoint& waitPos, const double touchDir, const double power, const double buffer, const bool useChip,const bool testMode, const CGeoPoint target) {
		static TaskT playerTask;
		playerTask.executor = num;
		playerTask.player.pos = waitPos;
		playerTask.player.angle = touchDir;
		playerTask.player.kickpower = power;
		playerTask.player.chipkickpower = buffer;  // 截球时后退的距离
		playerTask.player.ischipkick = useChip;
		playerTask.ball.front = testMode; // testMode use for testing compensation. !!!!!!!!!!
        playerTask.player.speed_x = target.x();
        playerTask.player.speed_y = target.y();
		return TaskFactoryV2::Instance()->InterceptTouch(playerTask);
	}

    CPlayerTask* makeItOpenSpeedCircle(const int num, const double dist2Center,
                                       const int rotateMethod,
                                       const double finalAngle,
                                       const int needDribble,
                                       const double dirDiff,
                                       const int openspeedversion) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.speed_x = dist2Center;
        playerTask.player.rotdir = rotateMethod;
        playerTask.player.angle = finalAngle;
        playerTask.player.speed_y = dirDiff;
        playerTask.player.needdribble = needDribble;
        playerTask.player.flag = openspeedversion;
        return TaskFactoryV2::Instance()->OpenSpeedCircle(playerTask);
    }

    CPlayerTask* makeItCircleMove(const int num, CGeoPoint center, double radius, bool use_dir){
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = center;
        playerTask.player.angle = radius;
        playerTask.player.ispass = use_dir;
        return TaskFactoryV2::Instance()->CircleMove(playerTask);
    }

    CPlayerTask* makeItCircleMoveV2(const int num, CGeoPoint center, double radius, double circle_out_angle, bool use_dir, int style){
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = center;
        playerTask.player.rotate_radius = radius;
        playerTask.player.angle = circle_out_angle;
        playerTask.player.use_dir = use_dir;
        playerTask.player.style = style;
        return TaskFactoryV2::Instance()->CircleMoveV2(playerTask);
    }

    CPlayerTask* makeItChaseBall(const int num, CGeoPoint pos, double angle, double power){
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = pos;
        playerTask.player.angle = angle;
        playerTask.player.kickpower = power;
        return TaskFactoryV2::Instance()->ChaseBall(playerTask);
    }

    CPlayerTask* makeItDubinsGoto(const int num, CGeoPoint pos, double angle){
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = pos;
        playerTask.player.angle = angle;
        return TaskFactoryV2::Instance()->DubinsGoto(playerTask);
    }

    CPlayerTask* makeItSelfPass(const int num, CGeoPoint pos, double angle, int preciseMode, double power){
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = pos;
        playerTask.player.angle = angle;
        playerTask.player.style = preciseMode;
        playerTask.player.kickpower = power;
        return TaskFactoryV2::Instance()->SelfPass(playerTask);
    }

    CPlayerTask* makeItHoldBall(const int num, const CGeoPoint& target){
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        return TaskFactoryV2::Instance()->HoldBall(playerTask);
    }

    CPlayerTask* makeItGoAndTurnKickV4(const int num, const CGeoPoint& pos,
                                       const int flag, const double power,
                                       const double angle){
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = pos;
        playerTask.player.flag = flag;
        playerTask.player.kickpower = power;
        playerTask.player.angle = angle;
        return TaskFactoryV2::Instance()->GoAndTurnKickV4(playerTask);
    }

    CPlayerTask* makeItZDrag(const int num,  const CGeoPoint& target, const CGeoPoint& waitPos) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.kickpower = waitPos.x();
        playerTask.player.chipkickpower = waitPos.y();
        return TaskFactoryV2::Instance()->ZDrag(playerTask);
    }

    CPlayerTask* makeItZBack(const int num, const int guardNum, const int index, const double power, const int flag, const int defendNum){
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.flag = flag;
        playerTask.player.rotdir = index;
        playerTask.player.kick_flag = guardNum;
        playerTask.player.chipkickpower = power;
        playerTask.ball.Sender = defendNum;
        return TaskFactoryV2::Instance()->ZBack(playerTask);
    }

    CPlayerTask* makeItSiuuuBack(const int num, const int guardNum){
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.kick_flag = guardNum;
        return TaskFactoryV2::Instance()->SiuuBack(playerTask);
    }

    CPlayerTask* makeItZPenaltyKick(const int num, const CGeoPoint& target, const CGeoPoint& waitPos, const double power, const int kick_flag, const double precision) {
        static TaskT playerTask;
        playerTask.executor = num;
        playerTask.player.pos = target;
        playerTask.player.kickpower = waitPos.x();
		playerTask.player.chipkickpower = waitPos.y();
        playerTask.player.rotdir = power;
        playerTask.player.kick_flag = kick_flag;
        playerTask.player.kickprecision = precision;
        return TaskFactoryV2::Instance()->ZPenaltyKick(playerTask);
    }

    CPlayerTask* makeItZPenaltyDef(const int runner,const CGeoPoint& pos,const int power,const int kick_flag){
        static TaskT playerTask;
        playerTask.executor = runner;
        playerTask.player.kick_flag = kick_flag;
        playerTask.player.pos = pos;
        playerTask.player.kickpower = power;
        return TaskFactoryV2::Instance()->ZPenaltyDef(playerTask);
    }

    CPlayerTask* makeItNonzeroInter(const int runner,const CGeoPoint& pos,const int power,const int kick_flag){
        static TaskT playerTask;
        playerTask.executor = runner;
        playerTask.player.kick_flag = kick_flag;
        playerTask.player.pos = pos;
        playerTask.player.kickpower = power;
        return TaskFactoryV2::Instance()->NonzeroInter(playerTask);
    }

    CPlayerTask* makeItFacingPass(const int runner,const int player_a,const int player_b){
        static TaskT playerTask;
        playerTask.executor = runner;
        playerTask.player.player_a = player_a;
        playerTask.player.player_b = player_b;
        return TaskFactoryV2::Instance()->FacingPass(playerTask);
    }

    CPlayerTask* makeItZPenaltyGet(const int num, const int kick_flag, const CGeoPoint& pos, const CGeoPoint& waitPos, const double power, const double precision)
	{
		static TaskT playerTask;
		playerTask.executor = num;
        playerTask.player.kick_flag = kick_flag;
        //playerTask.player.angle = targetdir;
		playerTask.player.pos = pos;
		playerTask.player.kickpower = waitPos.x();
		playerTask.player.chipkickpower = waitPos.y();
        playerTask.player.rotdir =power;
        playerTask.player.kickprecision = precision;
		return TaskFactoryV2::Instance()->ZPenaltyGet(playerTask);
	}
}
