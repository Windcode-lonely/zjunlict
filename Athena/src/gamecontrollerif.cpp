#include "gamecontrollerif.h"
#include "globaldata.h"
#include <QHostAddress>
#include <thread>
#include "google/protobuf/util/delimited_message_util.h"

namespace {
auto zpm = ZSS::ZParamManager::instance();
QString refereeIP("10.12.225.205");
int refereePort = 10008;
int COMM_PORT = 1660;
}

CGameControllerInterface::CGameControllerInterface() {
    connected = false;
    client = new QTcpSocket();
    lastReceiveTime = std::chrono::system_clock::now();
    zpm->loadParam(refereeIP, "Alert/GameControllerIP", "10.12.225.205");
}

CGameControllerInterface::~CGameControllerInterface() {
    delete client;
    client = nullptr;
    disconnectTCP();
}

void CGameControllerInterface::connectToGC() {
    cmdMutex.lock();
    udpSocket.bind(QHostAddress::AnyIPv4, COMM_PORT, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    connected = connectTcp(QHostAddress(refereeIP), refereePort);
    connected = registerTeam();
    // requestKeeper(10);
    // advantageChoice(true);
    connect(&udpSocket, SIGNAL(readyRead()), this, SLOT(run()));
    cmdMutex.unlock();
}

void CGameControllerInterface::disconnectFromGC() {
    cmdMutex.lock();
    connected = false;
    disconnectTCP();
    disconnect(&udpSocket);
    cmdMutex.unlock();
}

bool CGameControllerInterface::connectTcp(QHostAddress address, quint16 port) {
    client->bind(45000);
    client->connectToHost(address, port, QTcpSocket::ReadWrite);
    qDebug() << "Try to connect to game controller";
    bool connected = client->waitForConnected(100);
    qDebug() << client->localPort();
    if (!connected) {
        qDebug() << "ERROR : Establish TCP to game controller fail.";
    } else {
        qDebug() << "Establish TCP to game controller success, wait for first receive.";
    }
    return connected;
}

bool CGameControllerInterface::disconnectTCP() {
    client->abort();
    if(client->state() != QAbstractSocket::UnconnectedState) {
        qDebug() << "ERROR: fail to disconnect" << client->state();
        return false;
    } else {
        qDebug() << "TCP successfully disconnect!";
        return true;
    }
}

bool CGameControllerInterface::receiveControllerReply() {
    QByteArray buffer;
    //wait for message
    if(client->waitForReadyRead()) {
//        qDebug() << "Receive Message from GameController";
    } else {
        qDebug() << "ERROR: fail to receive message from GameController";
        return false;
    }
    buffer.resize(client->bytesAvailable());
    buffer = client->readAll();
    google::protobuf::io::CodedInputStream* input =
            new google::protobuf::io::CodedInputStream((google::protobuf::uint8*)buffer.data(), buffer.size()) ;
    bool eof = false;
    if(!google::protobuf::util::ParseDelimitedFromCodedStream(&lastMessage, input, &eof)) {
        qDebug() << "Unable to parse Controller Reply";
        delete input;
        return false;
    }
//    qDebug() << "ReceiveReply: " << QString(lastMessage.ShortDebugString().c_str());
    delete input;
    return true;
}

bool CGameControllerInterface::registerTeam() {
    QByteArray buffer;
    //Receive VERY first Reply
    if(receiveControllerReply()) {
        qDebug() << "Receive first reply!";
    } else {
        qDebug() << "Didn't receive first reply!";
        return false;
    }

    //Send Register Packet
    TeamRegistration teamRegistration;
    teamRegistration.set_team_name("ZJUNlict");

    buffer.clear();
    buffer.resize(teamRegistration.ByteSizeLong() + 2);
    google::protobuf::io::ArrayOutputStream arrout(buffer.data(), buffer.size());
    google::protobuf::io::CodedOutputStream output(&arrout) ;
    google::protobuf::util::SerializeDelimitedToCodedStream(teamRegistration, &output);
    if(client->write(buffer.data(), buffer.size()) > 0) {
//        qDebug() << "Register Packet Send ";
    } else {
        qDebug() << "ERROR: fail to Register Packet Send";
        return false;
    }

    //Receive Result
    if(receiveControllerReply()) {
        if (lastMessage.controller_reply().status_code() == ControllerReply_StatusCode_OK) {
            qDebug() << "Register ZJUNlict success.";
            return true;
        } else {
            qDebug() << "ERROR: fail to register team:"
                     << QString::fromStdString(lastMessage.controller_reply().ShortDebugString());
            return false;
        }
    } else {
        qDebug() << "Didn't receive reply of registration!";
        return false;
    }
}

bool CGameControllerInterface::pingSuccess() {
    QByteArray buffer(10, 0);
    TeamToController teamToController;
    teamToController.set_ping(true);
    buffer.clear();
    buffer.resize(teamToController.ByteSizeLong() + 2);
    google::protobuf::io::ArrayOutputStream arrout(buffer.data(), buffer.size());
    google::protobuf::io::CodedOutputStream output(&arrout);
    google::protobuf::util::SerializeDelimitedToCodedStream(teamToController, &output);
    if(client->write(buffer.data(), buffer.size()) > 0) {
//        qDebug() << "Ping packet sent";
    } else {
        qDebug() << "ERROR: fail to send ping packet";
        return false;
    }
    if(receiveControllerReply()) {
//        qDebug() << "Receive ping reply";
    } else {
        qDebug() << "ERROR: Didn't receive reply of ping package";
        return false;
    }
    return true;
}

void CGameControllerInterface::run() {
    static QHostAddress address;
    // transmit received UDP packet to game controller
    while(udpSocket.state() == QUdpSocket::BoundState && udpSocket.hasPendingDatagrams()) {
        QByteArray buffer;
        buffer.resize(udpSocket.pendingDatagramSize());
        udpSocket.readDatagram(buffer.data(), buffer.size(), &address);
        TeamToController teamToController;
        teamToController.ParseFromArray(buffer.data(), buffer.size());
//            qDebug() << "UDP Packet Receive " << QString::fromStdString(teamToController.ShortDebugString());
        buffer.clear();
        buffer.resize(teamToController.ByteSizeLong() + 2);
        google::protobuf::io::ArrayOutputStream arrout(buffer.data(), buffer.size());
        google::protobuf::io::CodedOutputStream output(&arrout);
        google::protobuf::util::SerializeDelimitedToCodedStream(teamToController, &output);
        if(client->write(buffer.data(), buffer.size()) > 0) {
//                qDebug() << "Transfer Packet Send";
        } else {
            qDebug() << "ERROR: fail to send packet";
        }
        if(receiveControllerReply()) {
//                qDebug() << QString(lastMessage.ShortDebugString().c_str());
        } else {
            qDebug() << "ERROR: Didn't receive reply of previous package";
        }
    }
    // get present time
    auto now = std::chrono::system_clock::now();
    // if 1000ms passed, send ping
    if(std::chrono::duration_cast<std::chrono::milliseconds>(now - lastReceiveTime).count() > 1000) {
        if(pingSuccess())
            lastReceiveTime = now;
        else {
            qDebug() << "Fail to ping game controller, reconnecting...";
            disconnectTCP();
            connected = connectTcp(QHostAddress(refereeIP), refereePort);
            connected = registerTeam();
            if(connected)
                lastReceiveTime = now;
        }
    }
}

// for tests
bool CGameControllerInterface::requestKeeper(int keeper_num) {
    QByteArray buffer;
    TeamToController teamToController;
    teamToController.set_desired_keeper(keeper_num);
    buffer.clear();
    buffer.resize(teamToController.ByteSizeLong() + 2);
    google::protobuf::io::ArrayOutputStream arrout(buffer.data(), buffer.size());
    google::protobuf::io::CodedOutputStream output(&arrout) ;
    google::protobuf::util::SerializeDelimitedToCodedStream(teamToController, &output);
    if(client->write(buffer.data(), buffer.size()) > 0) {
        qDebug() << "Register Packet Send " << QString::fromStdString(teamToController.ShortDebugString());
    } else {
        qDebug() << "ERROR: fail to Register Packet Send";
        return false;
    }

    receiveControllerReply();
    qDebug() << QString::fromStdString(lastMessage.controller_reply().ShortDebugString());
    if(lastMessage.controller_reply().status_code() == ControllerReply_StatusCode_OK) {
        qDebug() << " success Verified Status"
                 << lastMessage.controller_reply().verification();
        return true;
    } else {
        qDebug() << "ERROR : fail to Send Message:"
                 << QString::fromStdString(lastMessage.controller_reply().ShortDebugString());
        return false;
    }
}

bool CGameControllerInterface::advantageChoice(bool _notstop) {
    QByteArray buffer(10, 0);
    TeamToController teamToController;
    teamToController.set_advantage_choice(_notstop ? CONTINUE : STOP);
    buffer.clear();
    buffer.resize(teamToController.ByteSizeLong() + 2);
    google::protobuf::io::ArrayOutputStream arrout(buffer.data(), buffer.size());
    google::protobuf::io::CodedOutputStream output(&arrout);
    google::protobuf::util::SerializeDelimitedToCodedStream(teamToController, &output);
    if(client->write(buffer.data(), buffer.size()) > 0) {
        qDebug() << "Advantage Packet Send " << QString::fromStdString(teamToController.ShortDebugString());
    } else {
        qDebug() << "ERROR: fail to Advantage Packet Send";
        return false;
    }

    receiveControllerReply();
    qDebug() << QString::fromStdString(lastMessage.controller_reply().ShortDebugString());
    if (lastMessage.controller_reply().status_code() == ControllerReply_StatusCode_OK ) {
        qDebug() << " success Verified Status"
                 << lastMessage.controller_reply().verification();
        return true;
    } else {
        qDebug() << "ERROR : fail to Send Message:"
                 << QString::fromStdString(lastMessage.controller_reply().ShortDebugString());
        return false;
    }
}

