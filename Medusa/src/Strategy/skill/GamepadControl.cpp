#include "GamepadControl.h"
#include "messidecisionnew.h"
#include "messidecision.h"
#include "skill/Factory.h"
#include "RobotSensor.h"
#include "DribbleStatus.h"
#include "parammanager.h"
#include "GDebugEngine.h"
#include "ballmodel.h"
#include "SkillUtils.h"

// TODO: add debug; add inerfaces to determine leader and receiver

CGamepadControl::CGamepadControl()
    : robotNum(0)
    , kick_flag(0)
    , passTarget(CGeoPoint(-9999, -9999))
    , waitPos(CGeoPoint(-9999, -9999))
    , power(0)
    , precision(-1)
    , gamepadNum(0)
    , moveCmd(std::pair< gamepadInput, std::pair< double, double > >(Nothing, std::pair< double, double >(0, 0)))
    , kickCmd(std::pair< gamepadInput, double >(Nothing, 0))
    , playState(0)
    , controlState(0)
    , maxInputTime(0.5)
    , maxMovingDist(3000)
    , debug(false)
    , debugMsg("")
{
    ZSS::ZParamManager::instance()->loadParam(debug, "Debug/GamepadControl", false);
    ZSS::ZParamManager::instance()->loadParam(maxInputTime, "GamepadControl/maxInputTime", 0.5);
    ZSS::ZParamManager::instance()->loadParam(maxMovingDist, "GamepadControl/maxMovingDist", 3000);
    // TODO: add params for control and change button binding
}

CGamepadControl::~CGamepadControl()
{
    
}

void CGamepadControl::plan(const CVisionModule *pVision)
{
    robotNum = task().executor;
    gamepadNum = task().ball.Sender;
    const double me2ballDir = (pVision->ball().Pos() - pVision->ourPlayer(robotNum).Pos()).dir();
    kickCmd = GamepadMonitor::Instance()->getKickInput(gamepadNum).value_or(std::pair< gamepadInput, double >(Nothing, 0));
    moveCmd = GamepadMonitor::Instance()->getMoveInput(gamepadNum).value_or(std::pair< gamepadInput, std::pair< double, double > >(Nothing, std::pair< double, double >(0, 0)));
    const double x = moveCmd.second.first;
    const double y = moveCmd.second.second;
    // transform to distance and direction
    moveCmd.second.first = sqrt(x * x + y * y);
    moveCmd.second.second = -Utils::Normalize(atan2(y, x));
    PlayStateMachine();
    ControlStateMachine(pVision);
    kick_flag |= PlayerStatus::SAFE;
    switch (controlState) {
        case Move: {
            setSubTask(PlayerRole::makeItGoto(robotNum, passTarget, me2ballDir, PlayerStatus::ALLOW_DSS));
            debugMsg = "Move";
            break;
        }
        case Dribble: {
            setSubTask(PlayerRole::makeItChaseBall(robotNum, passTarget, 0, 0));
            debugMsg = "Dribble";
            break;
        }
        case Break: {
            if(RobotSensor::Instance()->IsInfraredOn(robotNum)) { // Hold ball, directly control
                DribbleStatus::Instance()->setDribbleCommand(robotNum, 3);
                setSubTask(PlayerRole::makeItSimpleGoto(robotNum, passTarget, 0, 0));
            } else { // Not hold ball yet, get ball first
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, passTarget, waitPos, power, precision));
            }
            debugMsg = "Break";
            break;
        }
        case Kick: {
            setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, passTarget, waitPos, power, precision));
            debugMsg = "Kick";
            break;
        }
        case Getball: {
            setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, passTarget, waitPos, power, precision));
            debugMsg = "Getball";
            break;
        }
        case Marking: {
            setSubTask(PlayerRole::makeItZMarkEnemy(robotNum, ZSkillUtils::instance()->getTheirBestPlayer()));
            debugMsg = "Marking";
            break;
        }
        default: {
            assert(0);
        }
    } // end of switch

    if (debug) {
        GDebugEngine::Instance()->gui_debug_msg(pVision->ourPlayer(robotNum).Pos() + CVector(0, 500), debugMsg.c_str(), COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(passTarget, "passTarget", COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_line(pVision->ourPlayer(robotNum).Pos(), passTarget, COLOR_CYAN);
    }

    return CStatedTask::plan(pVision);
}

CPlayerCommand* CGamepadControl::execute(const CVisionModule *pVision)
{
    if (subTask()) {
        return subTask()->execute(pVision);
    }
    return NULL;
}

void CGamepadControl::PlayStateMachine()
{
    playState = ControlTeam;
    // TODO: adding other state and switch
}

void CGamepadControl::ControlStateMachine(const CVisionModule *pVision)
{
    switch (controlState)
    {
        case Move: {
            if (robotNum == MessiDecisionNew::Instance()->getLeaderNum()) {
                controlState = Getball;
            } else if (kickCmd.first != gamepadInput::Nothing) {
                switch (kickCmd.first) {
                    case gamepadInput::Pass: {
                        controlState = controlState::Marking;
                        break;
                    }
                    case gamepadInput::Shoot: {
                        controlState = controlState::Getball;
                        break;
                    }
                    default: {
                        controlState = controlState::Move;
                    }
                }
            } else {
                controlState = controlState::Move;
                if (playState == ControlPlayer) {
                    // TODO: add option to ask for pass
                } else {
                    passTarget = pVision->ourPlayer(robotNum).Pos() + Utils::Polar2Vector(moveCmd.second.first * maxMovingDist, moveCmd.second.second);
                }
            }
            break;
        }
        case Dribble: {
            if (moveCmd.first == gamepadInput::TechnicalMove) {
                controlState = controlState::Break;
            } else if (MessiDecisionNew::Instance()->getMessiState() == 2) {
                controlState = controlState::Getball;
            } else {
                switch (kickCmd.first) {
                    case gamepadInput::Nothing: {
                        controlState = controlState::Dribble;
                        passTarget = pVision->ourPlayer(robotNum).Pos() + Utils::Polar2Vector(moveCmd.second.first * maxMovingDist * 0.4, moveCmd.second.second);
                        break;
                    }
                    default: {
                        controlState = controlState::Kick;
                        DealShoot(pVision);
                    }
                } // end of switch
            } // end of if
            break;
        }
        case Break: {
            if (MessiDecisionNew::Instance()->getMessiState() == 2 && !RobotSensor::Instance()->IsInfraredOn(robotNum)) {
                controlState = controlState::Getball;
            } else if (moveCmd.first != gamepadInput::TechnicalMove) {
                controlState = controlState::Dribble;
            } else {
                switch (kickCmd.first) {
                    case gamepadInput::Nothing: {
                        controlState = controlState::Break;
                        passTarget = RobotSensor::Instance()->dribblePoint(robotNum) + Utils::Polar2Vector(moveCmd.second.first * 1000, moveCmd.second.second);
                        break;
                    }
                    default: {
                        controlState = controlState::Kick;
                        DealShoot(pVision);
                    }
                } // end of switch
            } // end of if
            break;
        }
        case Kick: {
            if (RobotSensor::Instance()->IsKickerOn(robotNum)) {
                controlState = controlState::Getball;
                GamepadMonitor::Instance()->switchLeader();
                kick_flag = 0;
            } else if (ZSkillUtils::instance()->getTheirHoldingPlayer() != -1) {
                controlState = controlState::Getball;
                kick_flag = 0;
            } else {
                controlState = controlState::Kick;
                if (kickCmd.second) {
                    kick_flag |= PlayerStatus::KICK;
                    DealShoot(pVision);
                }
            }
            break;
        }
        case Getball: {
            if (RobotSensor::Instance()->IsInfraredOn(robotNum)) {
                controlState = controlState::Dribble;
            } else if (kickCmd.first != gamepadInput::Nothing) {
                controlState = controlState::Kick;
                DealShoot(pVision);
            } else {
                passTarget = pVision->ourPlayer(robotNum).Pos() + Utils::Polar2Vector(moveCmd.second.first * maxMovingDist, moveCmd.second.second);
                controlState = controlState::Getball;
            }
            break;
        } // TODO: add marking
        default: {
            assert(0);
        }
    }
}

void CGamepadControl::DealShoot(const CVisionModule *pVision)
{
    CGeoPoint InputTarget;
    switch (kickCmd.first) {
        case gamepadInput::Pass: {
            double dist = kickCmd.second > maxInputTime ? 6000 : kickCmd.second / maxInputTime * 6000;
            InputTarget = pVision->ourPlayer(robotNum).Pos() + Utils::Polar2Vector(dist, moveCmd.second.second);
            int receiver = FindReceiver(pVision, InputTarget);
            passTarget = pVision->ourPlayer(receiver).Pos();
            power = BallModel::instance()->flatPassVel(pVision, passTarget, receiver);
            GamepadMonitor::Instance()->setReceiver(receiver);
            break;
        }
        case gamepadInput::QuickPass: {
            double dist = kickCmd.second > maxInputTime ? 6000 : kickCmd.second / maxInputTime * 6000;
            InputTarget = pVision->ourPlayer(robotNum).Pos() + Utils::Polar2Vector(dist, moveCmd.second.second);
            int receiver = FindReceiver(pVision, InputTarget);
            passTarget = pVision->ourPlayer(receiver).Pos();
            power = BallModel::instance()->flatPassVel(pVision, passTarget, receiver) * 1.5;
            power = std::min(power, 6300.0);
            GamepadMonitor::Instance()->setReceiver(receiver);
            break;
        }
        case gamepadInput::Chip: {
            double dist = kickCmd.second > maxInputTime ? 6000 : kickCmd.second / maxInputTime * 6000;
            InputTarget = pVision->ourPlayer(robotNum).Pos() + Utils::Polar2Vector(dist, moveCmd.second.second);
            int receiver = FindReceiver(pVision, InputTarget);
            passTarget = pVision->ourPlayer(receiver).Pos();
            power = BallModel::instance()->chipPassVel(pVision, passTarget);
            kick_flag |= PlayerStatus::CHIP;
            GamepadMonitor::Instance()->setReceiver(receiver);
            break;
        }
        case gamepadInput::Shoot: {
            CGeoLine shootLine(pVision->ourPlayer(robotNum).Pos(), moveCmd.second.second);
            CGeoLine baseLine(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2));
            CGeoLineLineIntersection intersect(shootLine, baseLine);
            if (intersect.Intersectant()) {
                InputTarget = intersect.IntersectPoint();
            } else {
                InputTarget = moveCmd.second.second > 0 ? CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2) : CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2);
            }
            passTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, std::clamp(InputTarget.y(), -PARAM::Field::GOAL_WIDTH / 2, PARAM::Field::GOAL_WIDTH / 2));
            power = kickCmd.second > maxInputTime ? 6300 : kickCmd.second / maxInputTime * 6300;
            break;
        }
        case gamepadInput::Through: {
            double dist = kickCmd.second > maxInputTime ? 6000 : kickCmd.second / maxInputTime * 6000;
            passTarget = pVision->ourPlayer(robotNum).Pos() + Utils::Polar2Vector(dist, moveCmd.second.second);
            int receiver = FindReceiver(pVision, passTarget);
            power = BallModel::instance()->flatPassVel(pVision, passTarget, receiver);
            GamepadMonitor::Instance()->setReceiver(receiver);
            break;
        }
        case gamepadInput::ChipThrough: {
            double dist = kickCmd.second > maxInputTime ? 6000 : kickCmd.second / maxInputTime * 6000;
            passTarget = pVision->ourPlayer(robotNum).Pos() + Utils::Polar2Vector(dist, moveCmd.second.second);
            int receiver = FindReceiver(pVision, passTarget);
            power = BallModel::instance()->chipPassVel(pVision, passTarget);
            kick_flag |= PlayerStatus::CHIP;
            GamepadMonitor::Instance()->setReceiver(receiver);
            break;
        }
        default: {
            assert(0);
        }
    }
}

int CGamepadControl::FindReceiver(const CVisionModule *pVision, const CGeoPoint& target)
{
    double dist = 9999;
    int receiver = -1;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
    {
        if(pVision->ourPlayer(i).Valid() && i != robotNum)
        {
            if((pVision->ourPlayer(i).Pos() - target).mod() < dist)
            {
                dist = (pVision->ourPlayer(i).Pos() - target).mod();
                receiver = i;
            }
        }
    }
    return receiver;
}
