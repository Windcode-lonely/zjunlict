#ifndef _REFEREE_BOX_IF_H_
#define _REFEREE_BOX_IF_H_
#include <QUdpSocket>
#include <MultiThread.h>
#include <singleton.h>
#include <QMutex>
#include "geometry.h"
#include "ssl_gc_referee_message.pb.h"
#include "ssl_gc_rcon_team.pb.h"
/*
 *	CRefereeBoxInterface.
 *  和RefereeBox的接口
 */
class CRefereeBoxInterface{
public:
	CRefereeBoxInterface();
	~CRefereeBoxInterface();
	void start();
	void stop();
    inline int getPlayMode(){refereeMutex.lock(); int result = _playMode;refereeMutex.unlock();return result;}
    inline int getNextCommand(){refereeMutex.lock(); int result = _next_command;refereeMutex.unlock();return result;}
    inline int getBlueGoalNum(){refereeMutex.lock(); int result = _blueGoalNum;refereeMutex.unlock();return result;}
    inline int getYellowGoalNum(){refereeMutex.lock(); int result = _yellowGoalNum;refereeMutex.unlock();return result;}
    inline int getRemainTime(){refereeMutex.lock(); int result = _remainTime;refereeMutex.unlock();return result;}
    inline int getBlueGoalie(){refereeMutex.lock(); int result = _blueGoalie;refereeMutex.unlock();return result;}
    inline int getYellowGoalie(){refereeMutex.lock(); int result = _yellowGoalie;refereeMutex.unlock();return result;}
    inline double getBallPlacementPosX(){ refereeMutex.lock();double result = _ballPlacementX;refereeMutex.unlock();return result;}
    inline double getBallPlacementPosY(){ refereeMutex.lock();double result = _ballPlacementY;refereeMutex.unlock();return result;}
	inline int getMaxPlayer(){refereeMutex.lock(); int result = _maxPlayer;refereeMutex.unlock();return result;}
	bool setAdvantage(const bool& continueGame);
	bool setKeeper(const int& keeperNum);
	void showDebug();
protected:
	void receivingLoop();
	bool sendMsg(const TeamToController& msg);
private:
	QUdpSocket receiveSocket;
	QUdpSocket sendSocket;
	bool _alive;
	// 现在的裁判盒指令
	int _playMode;
    // next referee command
    unsigned int _next_command;
	// 蓝方的进球数
	int _blueGoalNum;
	// 黄方的进球数
	int _yellowGoalNum;
	// 这个半场所剩的时间(sec)
	int _remainTime;
	// 蓝方守门员车号
	int _blueGoalie;
	// 黄方守门员车号
	int _yellowGoalie;
	// 我方允许最大车数
	int _maxPlayer;
    // Ball Placement Position
    double _ballPlacementX, _ballPlacementY;
    QMutex refereeMutex;
	// for debug display
	Referee lastMessage;
	int triggeredTeam = 0;
	int triggeredBot = -1;
	int victimBot = -1;
	std::string explanation;
	int eventNumber = 0;
	int score = 0;
	int opponentScore = 0;
	int red_cards = 0;
	int yellow_cards = 0;
	int fouls = 0;
	int max_allowed_bots = 11;
	std::vector<int> yellow_card_times;
	bool _advantage = false;
	int _keeperNum = -1;
};
typedef NormalSingleton<CRefereeBoxInterface> RefereeBoxInterface;
#endif
