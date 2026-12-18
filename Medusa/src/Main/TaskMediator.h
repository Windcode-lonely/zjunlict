#ifndef _TASK_MEDIATOR_H_
#define _TASK_MEDIATOR_H_

#include <string>
#include <singleton.h>
#include <geometry.h>
#include "staticparams.h"
#include <skill/PlayerTask.h>
#include "utils.h"
#include "Global.h"
#include <PlayInterface.h>
#include "parammanager.h"
#include <QString>
#include <QTextStream>
#include <QVector>
/**
* task协调类.
* 这个类处理拿球冲突以及传接球等需要多个机器人协调的事情
*/

struct SpecialRole{
    enum RoleName{
        NOTHING,GOALIE,BACK,LEADER,STOP,MARKING,DRAG,GET,GETBALLV4,PASS,SHOOT,FETCHBALL,BLOCKING
    };
    const std::string ROLE_SYMBOL = "NGBLSMDGGPSF";
    const QVector<QString> ROLE_SYMBOL_LONG = {
        "null",
        "goalie",
        "back",
        "leader",
        "stop",
        "marking",
        "drag",
        "get",
        "getBallV4",
        "pass",
        "shoot",
        "fetchBall",
        "blocking"
    };
    RoleName _role = RoleName::NOTHING;
    int _cycle = 0;
};
struct RoleNum{
    SpecialRole::RoleName _type = SpecialRole::RoleName::NOTHING;
    int _num = -1;
    int _cycle = 0;
};

class CTaskMediator{
private:
    bool verBose;
    bool verBose_long;
public:
    CTaskMediator()
    {
        ZSS::ZParamManager::instance()->loadParam(verBose,"Debug/RoleOutput",false);
        ZSS::ZParamManager::instance()->loadParam(verBose_long, "Debug/RoleOutput_long", false);
        _goalie._type = SpecialRole::RoleName::GOALIE;
        for(int i=0; i<PARAM::Field::MAX_PLAYER; ++i ){
            _playerTask[i] = 0; // NOTHING
		}
	}
	// 拿球队员
//	void setBallHandler(int num){ _ballHandler = num; }
//	int ballHandler() const { return _ballHandler; }

    // old API
    int goalie(){
        return _goalie._num;
	}
    int advancer(){
        return _advancer._num;
    }
    // new API
    bool isBack(int num){
        return _role[num]._role == SpecialRole::RoleName::BACK;
    }
    bool isGoalie(int num){
        return _role[num]._role == SpecialRole::RoleName::GOALIE;
    }
    bool isLeader(int num){
        return _role[num]._role == SpecialRole::RoleName::LEADER;
    }
    bool isStop(int num){
        return _role[num]._role == SpecialRole::RoleName::STOP;
    }
    bool isMarking(int num){
        return _role[num]._role == SpecialRole::RoleName::MARKING;
    }
    bool isDrag(int num){
        return _role[num]._role == SpecialRole::RoleName::DRAG;
    }
    bool isGet(int num) {
        return _role[num]._role == SpecialRole::RoleName::GET;
    }
    bool isGetBallV4(int num){
        return _role[num]._role == SpecialRole::RoleName::GETBALLV4;
    }
    bool isPass(int num){
        return _role[num]._role == SpecialRole::RoleName::PASS;
    }
    bool isShoot(int num){
        return _role[num]._role == SpecialRole::RoleName::SHOOT;
    }
    bool isFetchBall(int num){
        return _role[num]._role == SpecialRole::RoleName::FETCHBALL;
    }
    bool isBlocking(int num) {
        return _role[num]._role == SpecialRole::RoleName::BLOCKING;
    }
	// 任务
	void setPlayerTask(const int num, CPlayerTask* pTask, const int priority)
	{
		if (Utils::PlayerNumValid(num)){
			_playerTaskPriority[num] = priority;
			_playerTask[num] = pTask;
		}
	}

	CPlayerTask* getPlayerTask(const int num) const 
	{ 
		if (Utils::PlayerNumValid(num)){
			return _playerTask[num]; 
		}else{
			return NULL;
		}
	}

	int getPlayerTaskPriority(const int num) const 
	{ 
		if (Utils::PlayerNumValid(num)){
			return _playerTaskPriority[num]; 
		}else{
			return -1;
		}
	}

	void cleanOldTasks()
	{
		// 执行完该函数后,标志数组都为false, 任务数组则设定了任务的队员位置保留, 其他队员位置清零.
        for(int num=0; num<PARAM::Field::MAX_PLAYER; ++num ){
			_playerTask[num] = 0;
		}
        maintainSpecialRole();
	}

	void setRoleInLua(int num, string role)
	{
		if("goalie" == role){
            _role[num]._role = SpecialRole::RoleName::GOALIE;
            _goalie._num = num;
            _goalie._cycle = VisionModule::Instance()->getCycle();
            // cout << "Set Goalie: " << num << endl;
        } else if("leader" == role){
            _role[num]._role = SpecialRole::RoleName::LEADER;
            _advancer._num = num;
            _advancer._cycle = VisionModule::Instance()->getCycle();
        } else if ("back" == role){
            _role[num]._role = SpecialRole::RoleName::BACK;
        } else if ("stop" == role){
            _role[num]._role = SpecialRole::RoleName::STOP;
        }else if ("marking" == role){
            _role[num]._role = SpecialRole::RoleName::MARKING;
        }else if ("drag" == role){
            _role[num]._role = SpecialRole::RoleName::DRAG;
            // cout << "Set Drag: " << num << endl;
        }else if("get" == role){
            _role[num]._role = SpecialRole::RoleName::GET;
        }else if("getBallV4" == role){
            _role[num]._role = SpecialRole::RoleName::GETBALLV4;
        }else if("pass" == role){
            _role[num]._role = SpecialRole::RoleName::PASS;
        }else if("shoot" == role){
            _role[num]._role = SpecialRole::RoleName::SHOOT;
        }else if("fetchBall" == role) {
            _role[num]._role = SpecialRole::RoleName::FETCHBALL;
        }else if("blocking" == role) {
            _role[num]._role = SpecialRole::RoleName::BLOCKING;
        }
        else{
			cout<<"Error In setRoleInLua!!!  "<<role<<endl;
            return;
		}
        _role[num]._cycle = VisionModule::Instance()->getCycle();
	}
    void maintainSpecialRole(){
        // RoleNum maintain
        // TODO
        // SpecialRole maintain
        for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
            if(_role[i]._role != SpecialRole::RoleName::GETBALLV4){
                if(VisionModule::Instance()->getCycle() - _role[i]._cycle > 1){
                    _role[i]._role = SpecialRole::RoleName::NOTHING;
                }
            }
            else if(VisionModule::Instance()->getCycle() - _role[i]._cycle > 60){ // getBallV4角色保持60帧
                _role[i]._role = SpecialRole::RoleName::NOTHING;
            }
        }
        int scaleDelta = 0;
        if(verBose){
            QString roleStr = "Role: ";
            QString roleNum = "Num : ";
            QTextStream stream(&roleStr);
            QTextStream streamNum(&roleNum);
            for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
                if(i < 10) stream << _role[i].ROLE_SYMBOL[_role[i]._role] << " ";
                else stream << _role[i].ROLE_SYMBOL[_role[i]._role] << "  ";
                streamNum << i << " ";
                if(verBose_long) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + scaleDelta * 80, -(PARAM::Field::PITCH_WIDTH/2+400)), _role[i].ROLE_SYMBOL_LONG.at(_role[i]._role).toLatin1());
                scaleDelta += _role[i].ROLE_SYMBOL_LONG.at(_role[i]._role).length() + 1;
            }
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2,-(PARAM::Field::PITCH_WIDTH/2+100)),roleStr.toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2,-(PARAM::Field::PITCH_WIDTH/2+300)),roleNum.toLatin1());
        }
        if(verBose_long) {
            for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + scaleDelta * 80, -(PARAM::Field::PITCH_WIDTH/2+200)), _role[i].ROLE_SYMBOL_LONG.at(_role[i]._role).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + scaleDelta * 80, -(PARAM::Field::PITCH_WIDTH/2+400)), QString("%1").arg(i).toLatin1());
                scaleDelta += _role[i].ROLE_SYMBOL_LONG.at(_role[i]._role).length() + 1;
            }
        }
    }
private:
    RoleNum _goalie;
    RoleNum _advancer;
    SpecialRole _role[PARAM::Field::MAX_PLAYER];
	CPlayerTask* _playerTask[PARAM::Field::MAX_PLAYER]; // 队员的任务
	int _playerTaskPriority[PARAM::Field::MAX_PLAYER]; // 队员任务的优先级
};
typedef NormalSingleton< CTaskMediator > TaskMediator;

#endif // _TASK_MEDIATOR_H_
