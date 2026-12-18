#include "EvolveParameters.h"
#include "CUDAModule/CUDAModule.h"
#include "messidecision.h"
#include "WorldModel/WorldModel.h"
#include "VisionModule.h"
#include "staticparams.h"
#include "Semaphore.h"
#include "SkillUtils.h"
#include "GDebugEngine.h"

extern Semaphore cuda_to_data;

CDataModule::CDataModule() :
    ball_out(false),
    Shooted(false),
    Goaliehasit(false),
    passed(false),
    testmode(false),
    showstatus(false),
    leaderchanged(false),
    passer(-1),
    leader(-1){
    PassTimeParameters = new float[11];
    UpdatedParameters  = new float[10];
    receiver.bind(QHostAddress::AnyIPv4, 9924, QUdpSocket::ShareAddress|QUdpSocket::ReuseAddressHint);
    ZSS::ZParamManager::instance()->loadParam(testmode,"FreeKick/EvolveTestMode",false);
    ZSS::ZParamManager::instance()->loadParam(showstatus,"FreeKick/ShowFreeKickStatus",false);
}

void CDataModule::run() {
    while(true) {
        cuda_to_data.Wait();

        collectData(VisionModule::Instance());
        std::this_thread::sleep_for(std::chrono::microseconds(20));


    }
}
void CDataModule::showfreekickstatus()
{
    string ballstatus = ZSkillUtils::instance()->getBallStatus();
    QString ballstatusq = QString::fromStdString(ballstatus);

    if(showstatus)
    {
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2000, -PARAM::Field::PITCH_WIDTH/2+1200),QString("Passed:%1").arg(passed).toLatin1());
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2000, -PARAM::Field::PITCH_WIDTH/2+1000),QString("Shooted:%1").arg(Shooted).toLatin1());
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2000, -PARAM::Field::PITCH_WIDTH/2+800),QString("Ballout:%1").arg(ball_out).toLatin1());
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2000, -PARAM::Field::PITCH_WIDTH/2+600),QString("Goal:%1").arg(PassTimeParameters[10]).toLatin1());
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2000, -PARAM::Field::PITCH_WIDTH/2+400),QString("ballstatus: ").append(ballstatusq).toLatin1());
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2000, -PARAM::Field::PITCH_WIDTH/2+200),QString("leader:%1").arg(MessiDecision::Instance()->GetLuaLeader()).toLatin1());
    }
}

void CDataModule::collectData(const CVisionModule *pVision)
{
    // pass information
//    qDebug()<<"LuaLeader:"<<MessiDecision::Instance()->GetLuaLeader();
//    qDebug()<<"LuaReceiver:"<<MessiDecision::Instance()->GetLuaReceiver();


    showfreekickstatus();

//    int leader = 14;


    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2000, -PARAM::Field::PITCH_WIDTH/2-200),QString("leader2:%1").arg(leader).toLatin1());
//    int receiver = 14;
    if(leader>0 && leader != MessiDecision::Instance()->GetLuaLeader() && passed)
        leaderchanged = true;
    if((leaderchanged && Shooted) ||(leaderchanged && !passed))
        leaderchanged = false;
    leader = MessiDecision::Instance()->GetLuaLeader();
    int receiver = MessiDecision::Instance()->GetLuaReceiver();
    if(leader < 0)
        leader = 12;
//    if(receiver < 0)
//        receiver = 13;
//    leader = 12;
//    receiver = 13;
    std::vector<float> passparameters = ZCUDAModule::instance()->getPassParameters();
    float shootAngle = passparameters[0];
    float closestEnemyDist = passparameters[1];
    float refracAngle = passparameters[2];
    float defDist = passparameters[3];
    float Angle2Goal4FreeKick = passparameters[4];
    float guardMinTime = passparameters[5];
    float sectorScore = passparameters[6];
    float passLineDist = passparameters[7];
    float shoot_dir_sin = passparameters[8];
    float shootLineDist = passparameters[9];
    float parameters[10] = {shootAngle,
                            closestEnemyDist,
                            refracAngle,
                            defDist,
                            Angle2Goal4FreeKick,
                            guardMinTime,
                            sectorScore,
                            passLineDist,
                            shoot_dir_sin,
                            shootLineDist};
//    qDebug()<<"initialized";
    if (WorldModel::Instance()->IsBallKicked(leader) && !passed && (WorldModel::Instance()->CurrentRefereeMsg()=="OurIndirectKick"||testmode)){
        qDebug()<<"leaderkick";
        for(int i=0;i<9;i++)
        {
//              qDebug()<<"i:"<<parameters[i];
//              qDebug()<<"defDist"<<defDist;
//              PassTimeParameters[i] = parameters[i];
//              PassTimeParameters_vec.assign(passparameters.begin(),passparameters.end());
        }
        PassTimeParameters[0] = parameters[0];
        PassTimeParameters[1] = parameters[1];
        PassTimeParameters[2] = parameters[2];
        PassTimeParameters[3] = parameters[3];
        PassTimeParameters[4] = parameters[4];
        PassTimeParameters[5] = parameters[5];
        PassTimeParameters[6] = parameters[6];
        PassTimeParameters[7] = parameters[7];
        PassTimeParameters[8] = parameters[8];
        PassTimeParameters[9] = parameters[9];
        PassTimeParameters[10] = 0;
        ball_out = false;
        Shooted = false;
        Goaliehasit = false;
//        leaderchanged = false;
        passed = true;
        showfreekickstatus();
//        qDebug()<<"here";

    }

//    receiver = MessiDecision::Instance()->GetLuaReceiver();
    if(testmode){
        if(WorldModel::Instance()->IsBallKicked(receiver) && passed){
            Shooted = true;
            passed = false;
            showfreekickstatus();
            qDebug()<<"SHOOTED1";
        }
    }
    else {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2000, -PARAM::Field::PITCH_WIDTH/2),QString("leaderchanged:%1").arg(leaderchanged).toLatin1());
        auto ball = pVision->ball();
        if(leaderchanged ){
            leader = MessiDecision::Instance()->GetLuaLeader();
            if((WorldModel::Instance()->IsBallKicked(leader) && passed)){
                Shooted = true;
//                passed = false;
                showfreekickstatus();
                qDebug()<<"SHOOTED2";

            }

        }

    }


        auto ball = pVision->ball();
//        int Goalie = 14;


        ball = pVision->ball();
//        qDebug()<<"receiverkick"<<ball.Pos().x();
//        for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
//            CGeoPoint targetPos = pVision->theirPlayer(Goalie).Pos();
//            if(targetPos.dist(ball.Pos())<30 && ball.VelX()<-100)
//                ball_out = true;

//        }
        string ballstatus = ZSkillUtils::instance()->getBallStatus();

//        if((Goaliehasit || ball.Pos().x()>PARAM::Field::PITCH_LENGTH/2 || (ball.Pos().dist(pVision->ourPlayer(leader).Pos())>1000 && ball.Vel().mod()<200)) && Shooted)
        if((ball.Pos().x()>PARAM::Field::PITCH_LENGTH/2 || (ballstatus == "Their" || ballstatus == "TheirHolding")) || Shooted)
        {
            if(ball.Pos().x()>PARAM::Field::PITCH_LENGTH/2)
                qDebug()<<"condition1";
            if((ballstatus == "Their" || ballstatus == "TheirHolding"))
                qDebug()<<"condition2";
            if(Shooted)
                qDebug()<<"condition3";
            if(passed)
            {
                qDebug()<<"ball_out!!!";
                ball_out = true;
            }

//            leaderchanged = false;
            showfreekickstatus();
        }

//        qDebug()<<"ball_out "<<ball_out;
        if(ball_out)
        {
            showfreekickstatus();
            string ballstatus = ZSkillUtils::instance()->getBallStatus();
            if((ball.Pos().y()<PARAM::Field::GOAL_WIDTH/2 && ball.Pos().y()>-PARAM::Field::GOAL_WIDTH/2 && ball.Pos().x()>PARAM::Field::PITCH_LENGTH/2) ||((ballstatus=="OurHolding" or ballstatus=="Our")&& Shooted))
            {
                PassTimeParameters[10] = 1;
                qDebug()<<"Goal!!!";
            }
            else
            {
                PassTimeParameters[10] = 0;
                qDebug()<<"NotGoal!!!";
            }
//            if(ZSkillUtils::instance()->getBallStatus()=="OurHolding")
//                PassTimeParameters[10] = 1;
            _data = _data.fromRawData(reinterpret_cast<char*>(PassTimeParameters), sizeof(float) * 11);
//            qDebug()<<"SEND";
            send();
            receive();
            showfreekickstatus();
            ball_out = false;
            passed = false;
//            Shooted = false;
//            leaderchanged = false;
//            Shooted = false;
//            PassTimeParameters[10] = 0;
//            PassTimeParameters_vec.push_back(PassTimeParameters[9]);

            //while(true) {

        //        qDebug()<<"send: " << B.toHex();
//            std::this_thread::sleep_for(std::chrono::microseconds(20));
        }
//        qDebug()<<"here1";
}

void CDataModule::send() {
    qDebug()<<"sending!!!!";
    sender.writeDatagram(_data.data(),_data.size(),QHostAddress("127.0.0.1"),9923);
}

void CDataModule::receive(){
    static QByteArray datagram;

//    qDebug()<<"start receive";
    while (receiver.hasPendingDatagrams()) {
        datagram.resize(receiver.pendingDatagramSize());
        receiver.readDatagram(datagram.data(), datagram.size() );
//        parse((void*)datagram.data(), datagram.size());
        msg_qstring = datagram;
//        string msg_string = msg_qstring.toStdString();

    }
    QStringList msg_strlist = msg_qstring.split(",");
//    qDebug()<<"List:"<<msg_strlist;
    for(int i=0;i<msg_strlist.size();i++)
    {
        UpdatedParameters[i] = msg_strlist[i].toFloat();
//        qDebug()<<"data:"<<UpdatedParameters[i];
    }
//    qDebug()<<"received:"<<msg_qstring;
}

