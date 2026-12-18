#include <QtDebug>
#include <QElapsedTimer>
#include "refereebox.h"
#include "parammanager.h"
#include "staticparams.h"
#include "globalsettings.h"
#include "globaldata.h"
#include "networkinterfaces.h"

RefereeBox::RefereeBox(QObject *parent) :
    QObject(parent),
    _test_mode(false),
    _currentCommand(GameState::HALTED),
    _nextCommand(GameState::HALTED),
    receiveSocket(nullptr),
    sendSocket(nullptr){

    sendSocket = new QUdpSocket();
    receiveSocket = new QUdpSocket();

//    sendSocket->setSocketOption(QAbstractSocket::MulticastTtlOption, 1);
    commandCounter = 1;
    fillCommands();
}
RefereeBox::~RefereeBox(){
    delete receiveSocket;
    delete sendSocket;

}
void RefereeBox::controlUDP(const bool sw){
    if(sw){
        ZSS::ZParamManager::instance()->loadParam(_ssl_port,"AlertPorts/SSL_RefereePort",10003);
        ZSS::ZParamManager::instance()->loadParam(_zss_port,"AlertPorts/ZSS_RefereePort",39991);
        receiveSocket->bind(QHostAddress::AnyIPv4,_ssl_port, QUdpSocket::ShareAddress);
        receiveSocket->joinMulticastGroup(QHostAddress(ZSS::REF_ADDRESS),ZNetworkInterfaces::instance()->getFromIndex(_network_interface_index));
        connect(receiveSocket, SIGNAL(readyRead()), this, SLOT(receiveCommands()), Qt::DirectConnection);
    }else{  
        disconnect(receiveSocket);
        receiveSocket->abort();
        sendSocket->abort();
    }
}
void RefereeBox::fillCommands(){
    _ssl_referee.set_packet_timestamp(0);//todo
    _ssl_referee.set_stage(Referee_Stage_NORMAL_FIRST_HALF);//todo
    _ssl_referee.set_stage_time_left(0);//todo

    _ssl_referee.set_command(Referee_Command(_currentCommand));
    _ssl_referee.set_command_counter(commandCounter);//todo
    // add test for next_command
    _ssl_referee.set_next_command(Referee_Command(_nextCommand));

    _ssl_referee.set_command_timestamp(0);//todo
    Referee_TeamInfo *yellow = _ssl_referee.mutable_yellow();
    yellow->set_name("ZJUNlict");//todo
    yellow->set_score(0);//todo
    yellow->set_red_cards(0);//todo
    //yellow->set_yellow_card_times(0,0); //todo
    yellow->set_yellow_cards(0);//todo
    yellow->set_timeouts(0.0);//todo
    yellow->set_timeout_time(0.0);//todo
    yellow->set_goalkeeper(0); //todo
    Referee_TeamInfo *blue = _ssl_referee.mutable_blue();
    blue->set_name("ZJUNlict");
    blue->set_score(0);//todo
    blue->set_red_cards(0);//todo
    //blue->set_yellow_card_times(0,0); //todo
    blue->set_yellow_cards(0);//todo
    blue->set_timeouts(0.0);//todo
    blue->set_timeout_time(0.0);//todo
    blue->set_goalkeeper(0); //todo
    Referee_Point *point = _ssl_referee.mutable_designated_position();
    point->set_x(GlobalSettings::instance()->ballPlacementX);
    point->set_y(GlobalSettings::instance()->ballPlacementY);
}

void RefereeBox::receiveCommands() {    // may cause athena lagging here
    static QByteArray datagram;
    while (receiveSocket->state() == QUdpSocket::BoundState && receiveSocket->hasPendingDatagrams()) {
        datagram.resize(receiveSocket->pendingDatagramSize());
        receiveSocket->readDatagram(datagram.data(), datagram.size());
//         qDebug() << "Athena:refereebox.cpp - referee box parse error";
        if(!_test_mode){
            bool res = _ssl_referee.ParseFromArray((void*)datagram.data(), datagram.size());
            if(!res){
                qDebug() << "Athena:refereebox.cpp - referee box parse error";
            }else{
//                qDebug() << "referee got command : " << QString::fromStdString(_ssl_referee.DebugString()) << _test_mode;
                sendCommands();
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
    }
}

void RefereeBox::sendCommands() {
    QMutexLocker locker(&commandMutex);
    long size = _ssl_referee.ByteSizeLong();
    if(size <= 0) {
        qDebug() << "Athena:refereebox.cpp - wrong size of ssl_referee";
        return;
    }
    QByteArray buffer(size,0);
    if (!_ssl_referee.SerializeToArray(buffer.data(), buffer.size())) {
        qDebug() << "Athena:refereebox.cpp - serialize error";
        return;
    }
    if(!sendSocket) {
        qDebug() << "Athena:refereebox.cpp - sendSocket is null";
        return;
    }
    const static QHostAddress address(ZSS::LOCAL_ADDRESS);  // may cause segmentation fault here!!
    sendSocket->writeDatagram(buffer.data(), buffer.size(),
                                 address, _zss_port);
    sendSocket->writeDatagram(buffer.data(), buffer.size(),
                                 address, _zss_port+1);
}
