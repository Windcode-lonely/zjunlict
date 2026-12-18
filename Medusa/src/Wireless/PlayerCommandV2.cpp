#include "PlayerCommandV2.h"
#include <utils.h>
#include <sstream>
//#include "CommandSender.h"
#include <CommandInterface.h>
#include <robot_power.h>
#include <RobotCapability.h>
#include "PlayInterface.h"
#include "TaskMediator.h"

namespace{
const bool SPEED_MODE = true;
inline int merge_command_type(int type, unsigned char dribble)
{
    if( dribble > DRIBBLE_DISABLED){
        type |= 0x08;
    }
    return type;
}
const double RSPEED_DRIBBLEHIGH = 1;	// 当旋转速度大于此值使用

const double ACTION_ERROR = 1.0; // 执行误差
bool use_pidtest = false;
}

/************************************************************************/
/*                      CPlayerSpeed                                    */
/************************************************************************/
//CPlayerSpeedV2::CPlayerSpeedV2(int number, double xspeed, double yspeed, double rspeed, unsigned char dribble, int flag)
//	: CPlayerCommand(number,dribble)
//	,_rspeed(rspeed)
CPlayerSpeedV2::CPlayerSpeedV2(int number, double xspeed, double yspeed, double rspeed, bool useImu, unsigned char dribble, int flag, double* Kp, double* Ki, double* Kd, bool testPID, double xaccel, double yaccel)
    : CPlayerCommand(number,dribble)
    ,_rspeed(rspeed),_use_imu(useImu),_xaccel(xaccel),_yaccel(yaccel),_Kp(Kp),_Ki(Ki),_Kd(Kd)
{
    use_pidtest = testPID;
    const CRobotCapability* robotCap = RobotCapFactory::Instance()->getRobotCap(1, 1);
    CVector velocity(xspeed, yspeed);

    // 把输出指令限制在小车的运动能力之内 added by qxz 08.06.07
    if (flag == 0) {
        if (number == TaskMediator::Instance()->goalie()) {
            if (velocity.mod() > robotCap->maxSpeedGoalie(0))
                velocity = Utils::Polar2Vector(robotCap->maxSpeedGoalie(0), velocity.dir());
        } else if (TaskMediator::Instance()->isBack(number)) {
            if (velocity.mod() > robotCap->maxSpeedBack(0))
                velocity = Utils::Polar2Vector(robotCap->maxSpeedBack(0), velocity.dir());
        } else {
            if (velocity.mod() > robotCap->maxSpeed(0))
                velocity = Utils::Polar2Vector(robotCap->maxSpeed(0), velocity.dir());
        }
    }
    else {
        if (velocity.mod() > robotCap->maxRushTranslationSpeed())
            velocity = Utils::Polar2Vector(robotCap->maxRushTranslationSpeed(), velocity.dir());
    }

    _xspeed = velocity.x();
    _yspeed = velocity.y();
}

//CPlayerSpeedV2::CPlayerSpeedV2(int number, double xspeed, double yspeed, double rspeed, double (&Kp)[4], double (&Ki)[4], double (&Kd)[4], bool useImu, unsigned char dribble, int flag)
//    : CPlayerCommand(number,dribble)
//    ,_rspeed(rspeed),_use_imu(useImu),_Kp(Kp),_Ki(Ki),_Kd(Kd)
//{
//    use_pidtest = true;
//    const CRobotCapability* robotCap = RobotCapFactory::Instance()->getRobotCap(1, 1);
//    CVector velocity(xspeed, yspeed);

//    // 把输出指令限制在小车的运动能力之内 added by qxz 08.06.07
//    if (flag == 0) {
//        if (number == TaskMediator::Instance()->goalie()) {
//            if (velocity.mod() > robotCap->maxSpeedGoalie(0))
//                velocity = Utils::Polar2Vector(robotCap->maxSpeedGoalie(0), velocity.dir());
//        } else if (TaskMediator::Instance()->isBack(number)) {
//            if (velocity.mod() > robotCap->maxSpeedBack(0))
//                velocity = Utils::Polar2Vector(robotCap->maxSpeedBack(0), velocity.dir());
//        } else {
//            if (velocity.mod() > robotCap->maxSpeed(0))
//                velocity = Utils::Polar2Vector(robotCap->maxSpeed(0), velocity.dir());
//        }
//    }
//    else {
//        if (velocity.mod() > robotCap->maxRushTranslationSpeed())
//            velocity = Utils::Polar2Vector(robotCap->maxRushTranslationSpeed(), velocity.dir());
//    }

//    _xspeed = velocity.x();
//    _yspeed = velocity.y();
//}

void CPlayerSpeedV2::execute(int realNum){
//    CCommandInterface::instance()->setSpeed(realNum, dribble(), xspeed(), yspeed(), rspeed());
    if (!use_pidtest) {
        CCommandInterface::instance()->setSpeed(realNum, dribble(), xspeed(), yspeed(), rspeed(), use_imu(), xaccel(), yaccel());
    }else { //调试车轮控制PID参数用
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100, 100), QString("Test PID").toLatin1(), 4);
        CCommandInterface::instance()->setPIDSpeed(realNum, dribble(), xspeed(), yspeed(), rspeed(), Kp(), Ki(), Kd(), use_imu());
    }

}
void CPlayerSpeedV2::toStream(std::ostream& os) const
{
    os << xspeed() << "\t" << yspeed() << "\t" << rspeed();
}
CVector CPlayerSpeedV2::getAffectedVel() const
{
    return CVector(xspeed(), yspeed());
}
double CPlayerSpeedV2::getAffectedRotateSpeed() const
{
    return rspeed();
}

bool CPlayerSpeedV2::getAffectedUseImu() const
{
    return use_imu();
}

/************************************************************************/
/*                          Kick                                        */
/************************************************************************/
void CPlayerKickV2::execute(int realNum){
    CCommandInterface::instance()->setKick(realNum, _normal, _chip);
}
void CPlayerKickV2::toStream(std::ostream& os) const
{
    os << number();
    if( _normal ){
        if( _pass ){
            os << " pass " << _pass;
        }else{
            os << " kick " << _normal;
        }
    }else{
        os << " chip kick " << _chip;
    }
}

/************************************************************************/
/*                         Gyro(陀螺仪)                                 */
/************************************************************************/
void CPlayerGyroV2::execute()
{
    cout << "Unknown execute in CPlayerGyroV2" << endl;
}
void CPlayerGyroV2::toStream(std::ostream& os) const
{
    os << "rotNum "<< number()<<"radius "<<_radius<<"angle "<<_angle;
}
