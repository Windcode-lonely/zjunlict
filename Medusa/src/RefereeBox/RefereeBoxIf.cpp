#include <QUdpSocket>
#include "staticparams.h"
#include "RefereeBoxIf.h"
#include <iostream>
#include "playmode.h"
#include "ssl_gc_game_event.pb.h"
#include "parammanager.h"
#include "GDebugEngine.h"
#include <thread>
namespace {
    int REFEREE_PORT = 10003;
    int COMM_PORT = 1660;

    struct sCMD_TYPE {
        char cmd;
        unsigned int step;
    };

    struct stGamePacket {
        char cmd;
        unsigned char cmd_counter;
        unsigned char goals_blue;
        unsigned char goals_yellow;
        unsigned short time_remaining;
    };
    int VECTOR = 1;
    bool showRefMsg = false;
    bool isYellow;
    bool isRight;
}

CRefereeBoxInterface::~CRefereeBoxInterface() {
    stop();
}

CRefereeBoxInterface::CRefereeBoxInterface():_playMode(PMNone) {
//    ZSS::ZParamManager::instance()->loadParam(REFEREE_PORT,"AlertPorts/RefereePort",10003);
    ZSS::ZParamManager::instance()->loadParam(REFEREE_PORT,"AlertPorts/ZSS_RefereePort",39991);
    bool isSimulation;

    ZSS::ZParamManager::instance()->loadParam(isSimulation,"Alert/IsSimulation",false);
    ZSS::ZParamManager::instance()->loadParam(isYellow,"ZAlert/IsYellow",false);
    ZSS::ZParamManager::instance()->loadParam(isRight,"ZAlert/IsRight",false);
    ZSS::ZParamManager::instance()->loadParam(showRefMsg,"Alert/ShowRefMsg",false);
    VECTOR = isRight ? -1 : 1;

    if(isYellow)
        REFEREE_PORT += 1; // use to fight against in simulation mode

    receiveSocket.bind(QHostAddress::AnyIPv4,REFEREE_PORT, QUdpSocket::ShareAddress);
    _maxPlayer = 11;
//    receiveSocket.joinMulticastGroup(QHostAddress(ZSS::REF_ADDRESS)); // receive Athena ref, need to change ZSS_ADDRESS
}

ZSS_THREAD_FUNCTION void CRefereeBoxInterface::start() {
    _alive = true;
    try {
            auto threadCreator = std::thread([=]{receivingLoop();});
            threadCreator.detach();
    }
    catch(std::exception e) {
        std::cout << "Error: Can't start RefereeBox Interface thread" << std::endl;
    }
}

void CRefereeBoxInterface::stop() {
    _alive = false;
}

void CRefereeBoxInterface::receivingLoop() {
    while( _alive ) {
        while (receiveSocket.state() == QUdpSocket::BoundState && receiveSocket.hasPendingDatagrams()) {
            Referee ssl_referee;
            QByteArray datagram;
            datagram.resize(receiveSocket.pendingDatagramSize());
            receiveSocket.readDatagram(datagram.data(), datagram.size());
            auto res = ssl_referee.ParseFromArray((void*)datagram.data(), datagram.size());
//            qDebug() << "got ref command but parse failed11111";
            if(!res){
                qDebug() << "got ref command but parse failed";
                continue;
            }
//            unsigned long long packet_timestamp = ssl_referee.packet_timestamp();
//            const auto& stage = ssl_referee.stage();
            const auto& command = ssl_referee.command();
            unsigned long command_counter = ssl_referee.command_counter();
//            unsigned long long command_timestamp = ssl_referee.command_timestamp();
            const auto& yellow = ssl_referee.yellow();
            const auto& blue = ssl_referee.blue();
            if(ssl_referee.has_next_command()){
                _next_command = ssl_referee.next_command();
            }else{
                _next_command = 0;
            }
            long long stage_time_left = 0;
            if (ssl_referee.has_stage_time_left())
            {
                stage_time_left = ssl_referee.stage_time_left();
            }
            PlayMode cmd;
            unsigned char cmd_index = 0;
            //command 对应
            switch(command) {
            case 0: cmd = PMHalt; break; // Halt
            case 1: cmd = PMStop; break; // Stop
            case 2: cmd = PMReady; break; // Normal start (Ready)
            case 3: cmd = PMStart; break; // Force start (Start)
            case 4: cmd = PMKickoffYellow; break; // Kickoff Yellow
            case 5: cmd = PMKickoffBlue; break; // Kickoff Blue
            case 6: cmd = PMPenaltyYellow; break; // Penalty Yellow
            case 7: cmd = PMPenaltyBlue; break; // Penalty Blue
            case 8: cmd = PMDirectYellow; break; // Direct Yellow
            case 9: cmd = PMDirectBlue; break; // Direct Blue
            case 10: cmd = PMIndirectYellow; break; // Indirect Yellow
            case 11: cmd = PMIndirectBlue; break; // Indirect Blue
            case 12: cmd = PMTimeoutYellow; break; // Timeout Yellow
            case 13: cmd = PMTimeoutBlue; break; // Timeout Blue
            case 14: cmd = PMGoalYellow; break; // Goal Yellow
            case 15: cmd = PMGoalBlue; break; // Goal Blue
            case 16: cmd = PMBallPlacementYellow; break; // Ball Placement Yellow
            case 17: cmd = PMBallPlacementBlue; break; // Ball Placement Blue
            default:
                std::cout << "refereebox is fucked !!!!! command : " << command << std::endl;
                cmd = PMHalt;break;
            }
            // Get Ball Placement Position
            if(cmd == PMBallPlacementYellow || cmd == PMBallPlacementBlue){
            //change ssl_vision_xy to zjunlict_vision_xy
                refereeMutex.lock();
                _ballPlacementX = VECTOR * ssl_referee.designated_position().x();
                _ballPlacementY = VECTOR * ssl_referee.designated_position().y();
                CGeoPoint point(_ballPlacementX,_ballPlacementY);
                refereeMutex.unlock();
                GDebugEngine::Instance()->gui_debug_x(point,COLOR_WHITE);
                GDebugEngine::Instance()->gui_debug_msg(point,"BP_Point",COLOR_WHITE);
                GDebugEngine::Instance()->gui_debug_arc(point,15,0,360,COLOR_WHITE);
            }
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100),QString("%1 %2").arg(command).arg(playModePair[cmd].ch).toLatin1());

            static unsigned char former_cmd_index = 0;
            cmd_index = command_counter;
            refereeMutex.lock();
            if (cmd_index != former_cmd_index) {
                former_cmd_index = cmd_index;    // 更新上一次指令得标志值
                std::cout << " cmd : " << playModePair[cmd].ch << std::endl;
                if( cmd != PMNone ) {
                    
                    _playMode = cmd;
                    _blueGoalNum = (int)blue.score();
                    _yellowGoalNum = (int)yellow.score();
                    _blueGoalie = (int)blue.goalkeeper();
                    _yellowGoalie = (int)yellow.goalkeeper();
                    _remainTime =(unsigned short)(stage_time_left / 1000000);
                    
                    std::cout << "Protobuf Protocol: RefereeBox Command : " << cmd << " what : " << playModePair[cmd].what << std::endl;
                    std::cout << "Stage_time_left : "<< _remainTime << " Goals for blue : "<<_blueGoalNum
                    << " Goals for yellow : "<< _yellowGoalNum << std::endl;
                }
            }
            lastMessage = ssl_referee;
            refereeMutex.unlock();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

bool CRefereeBoxInterface::setAdvantage(const bool& continueGame)
{
    if(continueGame == _advantage)
        return true;
    TeamToController teamToController;
    teamToController.set_advantage_choice(continueGame ? CONTINUE : STOP);
    return sendMsg(teamToController);
}

bool CRefereeBoxInterface::setKeeper(const int& keeperNum)
{
    TeamToController teamToController;
    teamToController.set_desired_keeper(keeperNum);
    return sendMsg(teamToController);
}

bool CRefereeBoxInterface::sendMsg(const TeamToController& msg)
{
    QByteArray buffer;
    buffer.clear();
    buffer.resize(msg.ByteSizeLong());
    msg.SerializeToArray(buffer.data(), buffer.size());
    if(buffer.size() != 0){
        sendSocket.writeDatagram(buffer.data(), buffer.size(), QHostAddress("127.0.0.1"), COMM_PORT);
        return true;
    }
    return false;
}

void CRefereeBoxInterface::showDebug()
{
    refereeMutex.lock();
    PlayMode nextCmd;
    //command 对应
    switch(_next_command) {
    case 0: nextCmd = PMHalt; break; // Halt
    case 1: nextCmd = PMStop; break; // Stop
    case 2: nextCmd = PMReady; break; // Normal start (Ready)
    case 3: nextCmd = PMStart; break; // Force start (Start)
    case 4: nextCmd = PMKickoffYellow; break; // Kickoff Yellow
    case 5: nextCmd = PMKickoffBlue; break; // Kickoff Blue
    case 6: nextCmd = PMPenaltyYellow; break; // Penalty Yellow
    case 7: nextCmd = PMPenaltyBlue; break; // Penalty Blue
    case 8: nextCmd = PMDirectYellow; break; // Direct Yellow
    case 9: nextCmd = PMDirectBlue; break; // Direct Blue
    case 10: nextCmd = PMIndirectYellow; break; // Indirect Yellow
    case 11: nextCmd = PMIndirectBlue; break; // Indirect Blue
    case 12: nextCmd = PMTimeoutYellow; break; // Timeout Yellow
    case 13: nextCmd = PMTimeoutBlue; break; // Timeout Blue
    case 14: nextCmd = PMGoalYellow; break; // Goal Yellow
    case 15: nextCmd = PMGoalBlue; break; // Goal Blue
    case 16: nextCmd = PMBallPlacementYellow; break; // Ball Placement Yellow
    case 17: nextCmd = PMBallPlacementBlue; break; // Ball Placement Blue
    default:
        std::cout << "refereebox is fucked !!!!! command : " << _next_command << std::endl;
        nextCmd = PMHalt;break;
    }

    // for(int i = 0;i< lastMessage.game_events_size();i++) {
    //     // iterate and print last message
    //     GameEvent event = lastMessage.game_events(i);
    //     int event_type = event.type();
    //     int origin_size = event.origin_size();
    //     long timestamp = event.created_timestamp();
    //     qDebug() << "------- id:" << i << " -------";
    //     qDebug() << "event type:" << event_type << ", orign_size:" << origin_size << ", timestamp:" << timestamp;
    //     for(int j = 0;j < origin_size;j++) {
    //         std::string origin = event.origin(j);
    //         qDebug() << origin.c_str();
    //     }
    // }

    // qDebug() << "refereebox debug checkpoint";

    if(lastMessage.game_events_size() >= 1){
        GameEvent lastEvent = lastMessage.game_events(lastMessage.game_events_size() - 1);  // segmentation fault!! 
        eventNumber = lastEvent.type();
        triggeredBot = -1;
        victimBot = -1;
        triggeredTeam = 0;
        explanation.clear();
        // get relevant information using event case
        // from ssl_gc_game_event.proto, discard deprecated fields
        switch(lastEvent.event_case()){
            case GameEvent::EventCase::kBallLeftFieldGoalLine:
                triggeredTeam = lastEvent.ball_left_field_goal_line().by_team();
                triggeredBot = lastEvent.ball_left_field_goal_line().by_bot();
                break;
            case GameEvent::EventCase::kBallLeftFieldTouchLine:
                triggeredTeam = lastEvent.ball_left_field_touch_line().by_team();
                triggeredBot = lastEvent.ball_left_field_touch_line().by_bot();
                break;
            case GameEvent::EventCase::kAimlessKick:
                triggeredTeam = lastEvent.aimless_kick().by_team();
                triggeredBot = lastEvent.aimless_kick().by_bot();
                break;
            case GameEvent::EventCase::kAttackerTooCloseToDefenseArea:
                triggeredTeam = lastEvent.attacker_too_close_to_defense_area().by_team();
                triggeredBot = lastEvent.attacker_too_close_to_defense_area().by_bot();
                break;
            case GameEvent::EventCase::kDefenderInDefenseArea:
                triggeredTeam = lastEvent.defender_in_defense_area().by_team();
                triggeredBot = lastEvent.defender_in_defense_area().by_bot();
                break;
            case GameEvent::EventCase::kBoundaryCrossing:
                triggeredTeam = lastEvent.boundary_crossing().by_team();
                break;
            case GameEvent::EventCase::kKeeperHeldBall:
                triggeredTeam = lastEvent.keeper_held_ball().by_team();
                break;
            case GameEvent::EventCase::kBotDribbledBallTooFar:
                triggeredTeam = lastEvent.bot_dribbled_ball_too_far().by_team();
                triggeredBot = lastEvent.bot_dribbled_ball_too_far().by_bot();
                break;
            case GameEvent::EventCase::kBotPushedBot:
                triggeredTeam = lastEvent.bot_pushed_bot().by_team();
                triggeredBot = lastEvent.bot_pushed_bot().violator();
                victimBot = lastEvent.bot_pushed_bot().victim();
                break;
            case GameEvent::EventCase::kBotHeldBallDeliberately:
                triggeredTeam = lastEvent.bot_held_ball_deliberately().by_team();
                triggeredBot = lastEvent.bot_held_ball_deliberately().by_bot();
                break;
            case GameEvent::EventCase::kBotTippedOver:
                triggeredTeam = lastEvent.bot_tipped_over().by_team();
                triggeredBot = lastEvent.bot_tipped_over().by_bot();
                break;
            case GameEvent::EventCase::kAttackerTouchedBallInDefenseArea:
                triggeredTeam = lastEvent.attacker_touched_ball_in_defense_area().by_team();
                triggeredBot = lastEvent.attacker_touched_ball_in_defense_area().by_bot();
                break;
            case GameEvent::EventCase::kBotKickedBallTooFast:
                triggeredTeam = lastEvent.bot_kicked_ball_too_fast().by_team();
                triggeredBot = lastEvent.bot_kicked_ball_too_fast().by_bot();
                break;
            case GameEvent::EventCase::kBotCrashUnique:
                triggeredTeam = lastEvent.bot_crash_unique().by_team();
                triggeredBot = lastEvent.bot_crash_unique().violator();
                victimBot = lastEvent.bot_crash_unique().victim();
                break;
            case GameEvent::EventCase::kBotCrashDrawn:
                triggeredBot = lastEvent.bot_crash_drawn().bot_blue();
                victimBot = lastEvent.bot_crash_drawn().bot_yellow();
                break;
            case GameEvent::EventCase::kDefenderTooCloseToKickPoint:
                triggeredTeam = lastEvent.defender_too_close_to_kick_point().by_team();
                triggeredBot = lastEvent.defender_too_close_to_kick_point().by_bot();
                break;
            case GameEvent::EventCase::kBotTooFastInStop:
                triggeredTeam = lastEvent.bot_too_fast_in_stop().by_team();
                triggeredBot = lastEvent.bot_too_fast_in_stop().by_bot();
                break;
            case GameEvent::EventCase::kBotInterferedPlacement:
                triggeredTeam = lastEvent.bot_interfered_placement().by_team();
                triggeredBot = lastEvent.bot_interfered_placement().by_bot();
                break;
            case GameEvent::EventCase::kPossibleGoal:
                triggeredTeam = lastEvent.possible_goal().by_team();
                triggeredBot = lastEvent.possible_goal().kicking_bot();
                break;
            case GameEvent::EventCase::kInvalidGoal:
                triggeredTeam = lastEvent.invalid_goal().by_team();
                triggeredBot = lastEvent.invalid_goal().kicking_bot();
                explanation = lastEvent.invalid_goal().message();
                break;
            case GameEvent::EventCase::kAttackerDoubleTouchedBall:
                triggeredTeam = lastEvent.attacker_double_touched_ball().by_team();
                triggeredBot = lastEvent.attacker_double_touched_ball().by_bot();
                break;
            case GameEvent::EventCase::kPlacementSucceeded:
                triggeredTeam = lastEvent.placement_succeeded().by_team();
                break;
            case GameEvent::EventCase::kPenaltyKickFailed:
                triggeredTeam = lastEvent.penalty_kick_failed().by_team();
                explanation = lastEvent.penalty_kick_failed().reason();
                break;
            case GameEvent::EventCase::kNoProgressInGame:
                break;
            case GameEvent::EventCase::kPlacementFailed:
                triggeredTeam = lastEvent.placement_failed().by_team();
                break;
            case GameEvent::EventCase::kMultipleCards:
                triggeredTeam = lastEvent.multiple_cards().by_team();
                break;
            case GameEvent::EventCase::kMultipleFouls:
                triggeredTeam = lastEvent.multiple_fouls().by_team();
                break;
            case GameEvent::EventCase::kBotSubstitution:
                triggeredTeam = lastEvent.bot_substitution().by_team();
                break;
            case GameEvent::EventCase::kTooManyRobots:
                triggeredTeam = lastEvent.too_many_robots().by_team();
                break;
            case GameEvent::EventCase::kChallengeFlag:
                triggeredTeam = lastEvent.challenge_flag().by_team();
                break;
            case GameEvent::EventCase::kChallengeFlagHandled:
                triggeredTeam = lastEvent.challenge_flag_handled().by_team();
                break;
            case GameEvent::EventCase::kEmergencyStop:
                triggeredTeam = lastEvent.emergency_stop().by_team();
                break;
            case GameEvent::EventCase::kUnsportingBehaviorMinor:
                triggeredTeam = lastEvent.unsporting_behavior_minor().by_team();
                break;
            case GameEvent::EventCase::kUnsportingBehaviorMajor:
                triggeredTeam = lastEvent.unsporting_behavior_major().by_team();
                break;
            case GameEvent::EventCase::kPrepared:
                break;
            case GameEvent::EventCase::EVENT_NOT_SET:
                break;
            default:
                break;
        }
    }

    // std::cout << ssl_referee.DebugString() << std::endl;
    // for(int i = 0; i < lastMessage.game_events_size(); i++){
    //     GameEvent lastEvent = lastMessage.game_events(lastMessage.game_events_size() - 1);  // segmentation fault!!
    //     eventNumber = lastEvent.type();
    //     triggeredBot = -1;
    //     victimBot = -1;
    //     triggeredTeam = 0;
    //     explanation.clear();
    //     // get relevant information using event case
    //     // from ssl_gc_game_event.proto, discard deprecated fields
    //     switch(lastEvent.event_case()){
    //         case GameEvent::EventCase::kBallLeftFieldGoalLine:
    //             triggeredTeam = lastEvent.ball_left_field_goal_line().by_team();
    //             triggeredBot = lastEvent.ball_left_field_goal_line().by_bot();
    //             break;
    //         case GameEvent::EventCase::kBallLeftFieldTouchLine:
    //             triggeredTeam = lastEvent.ball_left_field_touch_line().by_team();
    //             triggeredBot = lastEvent.ball_left_field_touch_line().by_bot();
    //             break;
    //         case GameEvent::EventCase::kAimlessKick:
    //             triggeredTeam = lastEvent.aimless_kick().by_team();
    //             triggeredBot = lastEvent.aimless_kick().by_bot();
    //             break;
    //         case GameEvent::EventCase::kAttackerTooCloseToDefenseArea:
    //             triggeredTeam = lastEvent.attacker_too_close_to_defense_area().by_team();
    //             triggeredBot = lastEvent.attacker_too_close_to_defense_area().by_bot();
    //             break;
    //         case GameEvent::EventCase::kDefenderInDefenseArea:
    //             triggeredTeam = lastEvent.defender_in_defense_area().by_team();
    //             triggeredBot = lastEvent.defender_in_defense_area().by_bot();
    //             break;
    //         case GameEvent::EventCase::kBoundaryCrossing:
    //             triggeredTeam = lastEvent.boundary_crossing().by_team();
    //             break;
    //         case GameEvent::EventCase::kKeeperHeldBall:
    //             triggeredTeam = lastEvent.keeper_held_ball().by_team();
    //             break;
    //         case GameEvent::EventCase::kBotDribbledBallTooFar:
    //             triggeredTeam = lastEvent.bot_dribbled_ball_too_far().by_team();
    //             triggeredBot = lastEvent.bot_dribbled_ball_too_far().by_bot();
    //             break;
    //         case GameEvent::EventCase::kBotPushedBot:
    //             triggeredTeam = lastEvent.bot_pushed_bot().by_team();
    //             triggeredBot = lastEvent.bot_pushed_bot().violator();
    //             victimBot = lastEvent.bot_pushed_bot().victim();
    //             break;
    //         case GameEvent::EventCase::kBotHeldBallDeliberately:
    //             triggeredTeam = lastEvent.bot_held_ball_deliberately().by_team();
    //             triggeredBot = lastEvent.bot_held_ball_deliberately().by_bot();
    //             break;
    //         case GameEvent::EventCase::kBotTippedOver:
    //             triggeredTeam = lastEvent.bot_tipped_over().by_team();
    //             triggeredBot = lastEvent.bot_tipped_over().by_bot();
    //             break;
    //         case GameEvent::EventCase::kAttackerTouchedBallInDefenseArea:
    //             triggeredTeam = lastEvent.attacker_touched_ball_in_defense_area().by_team();
    //             triggeredBot = lastEvent.attacker_touched_ball_in_defense_area().by_bot();
    //             break;
    //         case GameEvent::EventCase::kBotKickedBallTooFast:
    //             triggeredTeam = lastEvent.bot_kicked_ball_too_fast().by_team();
    //             triggeredBot = lastEvent.bot_kicked_ball_too_fast().by_bot();
    //             break;
    //         case GameEvent::EventCase::kBotCrashUnique:
    //             triggeredTeam = lastEvent.bot_crash_unique().by_team();
    //             triggeredBot = lastEvent.bot_crash_unique().violator();
    //             victimBot = lastEvent.bot_crash_unique().victim();
    //             break;
    //         case GameEvent::EventCase::kBotCrashDrawn:
    //             triggeredBot = lastEvent.bot_crash_drawn().bot_blue();
    //             victimBot = lastEvent.bot_crash_drawn().bot_yellow();
    //             break;
    //         case GameEvent::EventCase::kDefenderTooCloseToKickPoint:
    //             triggeredTeam = lastEvent.defender_too_close_to_kick_point().by_team();
    //             triggeredBot = lastEvent.defender_too_close_to_kick_point().by_bot();
    //             break;
    //         case GameEvent::EventCase::kBotTooFastInStop:
    //             triggeredTeam = lastEvent.bot_too_fast_in_stop().by_team();
    //             triggeredBot = lastEvent.bot_too_fast_in_stop().by_bot();
    //             break;
    //         case GameEvent::EventCase::kBotInterferedPlacement:
    //             triggeredTeam = lastEvent.bot_interfered_placement().by_team();
    //             triggeredBot = lastEvent.bot_interfered_placement().by_bot();
    //             break;
    //         case GameEvent::EventCase::kPossibleGoal:
    //             triggeredTeam = lastEvent.possible_goal().by_team();
    //             triggeredBot = lastEvent.possible_goal().kicking_bot();
    //             break;
    //         case GameEvent::EventCase::kInvalidGoal:
    //             triggeredTeam = lastEvent.invalid_goal().by_team();
    //             triggeredBot = lastEvent.invalid_goal().kicking_bot();
    //             explanation = lastEvent.invalid_goal().message();
    //             break;
    //         case GameEvent::EventCase::kAttackerDoubleTouchedBall:
    //             triggeredTeam = lastEvent.attacker_double_touched_ball().by_team();
    //             triggeredBot = lastEvent.attacker_double_touched_ball().by_bot();
    //             break;
    //         case GameEvent::EventCase::kPlacementSucceeded:
    //             triggeredTeam = lastEvent.placement_succeeded().by_team();
    //             break;
    //         case GameEvent::EventCase::kPenaltyKickFailed:
    //             triggeredTeam = lastEvent.penalty_kick_failed().by_team();
    //             explanation = lastEvent.penalty_kick_failed().reason();
    //             break;
    //         case GameEvent::EventCase::kNoProgressInGame:
    //             break;
    //         case GameEvent::EventCase::kPlacementFailed:
    //             triggeredTeam = lastEvent.placement_failed().by_team();
    //             break;
    //         case GameEvent::EventCase::kMultipleCards:
    //             triggeredTeam = lastEvent.multiple_cards().by_team();
    //             break;
    //         case GameEvent::EventCase::kMultipleFouls:
    //             triggeredTeam = lastEvent.multiple_fouls().by_team();
    //             break;
    //         case GameEvent::EventCase::kBotSubstitution:
    //             triggeredTeam = lastEvent.bot_substitution().by_team();
    //             break;
    //         case GameEvent::EventCase::kTooManyRobots:
    //             triggeredTeam = lastEvent.too_many_robots().by_team();
    //             break;
    //         case GameEvent::EventCase::kChallengeFlag:
    //             triggeredTeam = lastEvent.challenge_flag().by_team();
    //             break;
    //         case GameEvent::EventCase::kChallengeFlagHandled:
    //             triggeredTeam = lastEvent.challenge_flag_handled().by_team();
    //             break;
    //         case GameEvent::EventCase::kEmergencyStop:
    //             triggeredTeam = lastEvent.emergency_stop().by_team();
    //             break;
    //         case GameEvent::EventCase::kUnsportingBehaviorMinor:
    //             triggeredTeam = lastEvent.unsporting_behavior_minor().by_team();
    //             break;
    //         case GameEvent::EventCase::kUnsportingBehaviorMajor:
    //             triggeredTeam = lastEvent.unsporting_behavior_major().by_team();
    //             break;
    //         case GameEvent::EventCase::kPrepared:
    //             break;
    //         case GameEvent::EventCase::EVENT_NOT_SET:
    //             break;
    //         default:
    //             break;
    //     }
    // }
    
    if(isYellow && lastMessage.has_yellow()){
        score = lastMessage.yellow().score();
        if(lastMessage.has_blue())
            opponentScore = lastMessage.blue().score();
        red_cards = lastMessage.yellow().red_cards();
        yellow_cards = lastMessage.yellow().yellow_cards();
        fouls = lastMessage.yellow().foul_counter();
        max_allowed_bots = lastMessage.yellow().max_allowed_bots();
        yellow_card_times.clear();
        for(int i = 0; i < lastMessage.yellow().yellow_card_times_size(); i++){
            yellow_card_times.push_back(lastMessage.yellow().yellow_card_times(i)/1000000);
        }
    }
    if(!isYellow && lastMessage.has_blue()){
        score = lastMessage.blue().score();
        if(lastMessage.has_yellow())
            opponentScore = lastMessage.yellow().score();
        red_cards = lastMessage.blue().red_cards();
        yellow_cards = lastMessage.blue().yellow_cards();
        fouls = lastMessage.blue().foul_counter();
        max_allowed_bots = lastMessage.blue().max_allowed_bots();
        yellow_card_times.clear();
        for(int i = 0; i < lastMessage.blue().yellow_card_times_size(); i++){
            yellow_card_times.push_back(lastMessage.blue().yellow_card_times(i)/1000000);
        }
    }
    _maxPlayer = max_allowed_bots;
    std::string event = eventType[eventNumber];
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 1000)*VECTOR), QString("Score:   :").toLatin1(), COLOR_ORANGE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 1000)*VECTOR), QString("       %1").arg(score).toLatin1(), isYellow ? COLOR_YELLOW : COLOR_CYAN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 1000)*VECTOR), QString("           %2").arg(opponentScore).toLatin1(), !isYellow ? COLOR_YELLOW : COLOR_CYAN);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 800)*VECTOR), QString("Command: %1").arg(playModePair[_playMode].what).toLatin1(), COLOR_ORANGE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 600)*VECTOR), QString("Next_Command: %1").arg(playModePair[nextCmd].what).toLatin1(), COLOR_ORANGE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 400)*VECTOR), QString("Event:").toLatin1(), COLOR_ORANGE);
    if(triggeredBot != -1){
        if(!triggeredTeam) //bot crash drawn
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 400)*VECTOR), QString("       %1 blue bot %2 and yellow bot %3").arg(event.c_str()).arg(triggeredBot).arg(victimBot).toLatin1(), COLOR_ORANGE);
        else if(victimBot != -1)
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 400)*VECTOR), QString("       %1 bot %2 to opponent %3").arg(event.c_str()).arg(triggeredBot).arg(victimBot).toLatin1(), triggeredTeam == 1 ? COLOR_YELLOW : COLOR_BLUE);
        else
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 400)*VECTOR), QString("       %1 by bot %2").arg(event.c_str()).arg(triggeredBot).toLatin1(), triggeredTeam == 1 ? COLOR_YELLOW : COLOR_BLUE);
    }
    else
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 400)*VECTOR), QString("       %1").arg(event.c_str()).toLatin1(), triggeredTeam ? (triggeredTeam == 1 ? COLOR_YELLOW : COLOR_BLUE) : COLOR_ORANGE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 200)*VECTOR), QString("Red_Cards: %1").arg(red_cards).toLatin1(), COLOR_RED);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint((-PARAM::Field::PITCH_LENGTH/2 + 1000)*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 200)*VECTOR), QString("Yellow_Cards: %1").arg(yellow_cards).toLatin1(), COLOR_YELLOW);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint((-PARAM::Field::PITCH_LENGTH/2 + 2200)*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 + 200)*VECTOR), QString("Fouls: %1 Bots: %2").arg(fouls).arg(max_allowed_bots).toLatin1(), COLOR_GRAY);
    for(int i = 0; i < yellow_card_times.size(); i++){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint((-PARAM::Field::PITCH_LENGTH/2 + i*500)*VECTOR, (-PARAM::Field::PITCH_WIDTH/2)*VECTOR), QString("%1").arg(yellow_card_times[i]).toLatin1(), COLOR_YELLOW);
    }
    if(explanation != "")
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2*VECTOR, (-PARAM::Field::PITCH_WIDTH/2 - 200)*VECTOR), QString("Explanation: %1").arg(explanation.c_str()).toLatin1(), COLOR_ORANGE);
    refereeMutex.unlock();
}
