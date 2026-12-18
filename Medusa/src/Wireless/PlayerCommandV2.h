#ifndef _PLAYER_COMMAND_V2_H_
#define _PLAYER_COMMAND_V2_H_
#include <PlayerCommand.h>
/************************************************************************/
/*                         Speed                                        */
/************************************************************************/
/// added immortalRush flag by gjy 2018.6.7
class CPlayerSpeedV2 : public CPlayerCommand{
public:
//    CPlayerSpeedV2(int number, double xspeed, double yspeed, double rspeed, unsigned char dribble, int flag = 0);
    CPlayerSpeedV2():_xspeed(0), _yspeed(0), _rspeed(0), _use_imu(1), _xaccel(0), _yaccel(0){};
//    CPlayerSpeedV2(int number, double xspeed, double yspeed, double rspeed, bool useImu, unsigned char dribble, int flag = 0);
    CPlayerSpeedV2(int number, double xspeed, double yspeed, double rspeed, bool useImu, unsigned char dribble, int flag = 0, double* Kp = NULL, double* Ki = NULL, double* Kd = NULL, bool testPID = false, double xaccel = 0, double yaccel = 0);
    virtual void execute(int realNum);	// 2015/7/11 add by bykang
	virtual CVector getAffectedVel() const;
	virtual double getAffectedRotateSpeed() const;
    virtual bool getAffectedUseImu() const;
	virtual void toStream(std::ostream& os) const;
protected:
	double xspeed() const{ return _xspeed; }
	double yspeed() const{ return _yspeed; }
	double rspeed() const{ return _rspeed; }
    double xaccel() const{ return _xaccel; }
    double yaccel() const{ return _yaccel; }
    double* Kp() const{ return _Kp;}
    double* Ki() const{ return _Ki;}
    double* Kd() const{ return _Kd;}
    bool use_imu() const{ return _use_imu; }
	int commandType() const;
private:
	double _xspeed;
	double _yspeed;
	double _rspeed;
    double _xaccel;
    double _yaccel;
    double* _Kp;
    double* _Ki;
    double* _Kd;
    bool _use_imu;
};

/************************************************************************/
/*                         Kick                                         */
/************************************************************************/
class CPlayerKickV2 : public CPlayerCommand{
public:
	CPlayerKickV2(int number, double normal, double chip, double pass, unsigned char dribble)
		: CPlayerCommand(number, dribble), _normal(normal), _chip(chip), _pass(pass){ }
    virtual void execute(int);
	virtual void toStream(std::ostream& os) const;
private:
	double _normal; // 普通击球的力度
	double _chip; // 挑球的距离
	double _pass; // 传球的距离
};
/************************************************************************/
/*                         Gyro(陀螺仪)                                 */
/************************************************************************/
class CPlayerGyroV2 : public CPlayerCommand{
public:
	CPlayerGyroV2(int number, unsigned char dribble, unsigned int radius, double angle,  double rspeed)
		: CPlayerCommand(number, dribble), _radius(radius), _angle(angle), _rspeed(rspeed){ }
    virtual void execute();
	virtual void toStream(std::ostream& os) const;
protected:
	double radius() const { return _radius; }
	double angle() const { return _angle; }
	double rspeed() const { return _rspeed; }
private:
	unsigned int _radius;	// 旋转半径
	double _angle;			// 旋转角度
	double _rspeed;			// 旋转速度
};
#endif
