#include "GDebugEngine.h"
#include "staticparams.h"
#include <cstring>
#include <WorldModel.h>
#include <mutex>
#include "zss_debug.pb.h"
#include "parammanager.h"
namespace{
    ZSS::Protocol::Debug_Msgs guiDebugMsgs;
}
CGDebugEngine::CGDebugEngine(){
    ZSS::ZParamManager::instance()->loadParam(remote_debugger,"Alert/z_remoteADebugger",false);
    ZSS::ZParamManager::instance()->loadParam(remote_address,"Alert/z_remoteDAddr","127.0.0.1");
    ZSS::ZParamManager::instance()->loadParam(remote_port,"Alert/z_remotePort",22001);
}
CGDebugEngine::~CGDebugEngine(){
}

void CGDebugEngine::gui_debug_x(const CGeoPoint& p, int debug_color,int RGB_value){
	CGeoPoint basePos = p;
    static const int x_line_length = 30;
    const CGeoPoint p1 = basePos + CVector( x_line_length, x_line_length);
    const CGeoPoint p2 = basePos + CVector(-x_line_length,-x_line_length);
    gui_debug_line(p1, p2, debug_color,RGB_value);

    const CGeoPoint p3 = basePos + CVector( x_line_length,-x_line_length);
    const CGeoPoint p4 = basePos + CVector(-x_line_length, x_line_length);
    gui_debug_line(p3,p4, debug_color,RGB_value);
}
void CGDebugEngine::gui_debug_points(const std::vector<CGeoPoint> points, int debug_color,int RGB_value){
    std::scoped_lock<std::mutex> lock(debugMutex);
    ZSS::Protocol::Debug_Msg* msg = guiDebugMsgs.add_msgs();
    msg->set_type(ZSS::Protocol::Debug_Msg::Debug_Type::Debug_Msg_Debug_Type_POINTS);
    msg->set_color(ZSS::Protocol::Debug_Msg_Color(debug_color));
    if(debug_color==COLOR_USE_RGB)  msg->set_rgb_value(RGB_value);
    ZSS::Protocol::Debug_Points* debugPoints = msg->mutable_points();
    for (int i=0; i < points.size(); i++) {
        ZSS::Protocol::Point* point = debugPoints->add_point();
        if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT ){
            point->set_x(-points[i].x());
            point->set_y(-points[i].y());
        }else{
            point->set_x(points[i].x());
            point->set_y(points[i].y());
        }
    }
//    qDebug() << "point size: " << points.size();
}
void CGDebugEngine::gui_debug_line(const CGeoPoint& p1, const CGeoPoint& p2, int debug_color,int RGB_value){
    std::scoped_lock<std::mutex> lock(debugMutex);
    ZSS::Protocol::Debug_Msg* msg = guiDebugMsgs.add_msgs();
    msg->set_type(ZSS::Protocol::Debug_Msg::Debug_Type::Debug_Msg_Debug_Type_LINE);
    msg->set_color(ZSS::Protocol::Debug_Msg_Color(debug_color));
    if(debug_color==COLOR_USE_RGB)  msg->set_rgb_value(RGB_value);
    ZSS::Protocol::Debug_Line* line = msg->mutable_line();
    ZSS::Protocol::Point
		*pos1 = line->mutable_start(),
		*pos2 = line->mutable_end();
	if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT ){
		pos1->set_x(-p1.x());
        pos1->set_y(-p1.y());
		pos2->set_x(-p2.x());
        pos2->set_y(-p2.y());
	}else{
		pos1->set_x(p1.x());
        pos1->set_y(p1.y());
		pos2->set_x(p2.x());
        pos2->set_y(p2.y());
	}
	line->set_back(false);
    line->set_forward(false);
}
void CGDebugEngine::gui_debug_arc(const CGeoPoint& p, double r, double start_angle, double span_angle, int debug_color,int RGB_value){
    std::scoped_lock<std::mutex> lock(debugMutex);
    ZSS::Protocol::Debug_Msg* msg = guiDebugMsgs.add_msgs();
    msg->set_type(ZSS::Protocol::Debug_Msg::Debug_Type::Debug_Msg_Debug_Type_ARC);
    msg->set_color(ZSS::Protocol::Debug_Msg_Color(debug_color));
    if(debug_color == COLOR_USE_RGB) {
           msg->set_rgb_value(RGB_value);
       }
    ZSS::Protocol::Debug_Arc* arc = msg->mutable_arc();
    if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT ) {
        start_angle = Utils::Normalize(start_angle / 180.0 * PARAM::Math::PI + PARAM::Math::PI) / PARAM::Math::PI * 180.0;
    }
	arc->set_start(start_angle);
    arc->set_span(span_angle);
    ZSS::Protocol::Rectangle* rec = arc->mutable_rect();
    ZSS::Protocol::Point
		*p1 = rec->mutable_point1(),
		*p2 = rec->mutable_point2();
	PosT center;
	if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT ){
		center.x = -p.x();
        center.y = -p.y();
	}
	else{
		center.x = p.x();
        center.y = p.y();
	}
	p1->set_x(center.x - r);
    p1->set_y((center.y - r));
	p2->set_x(center.x + r);
    p2->set_y((center.y + r));
}
void CGDebugEngine::gui_debug_arc(const CGeoPoint& p1, const CGeoPoint& p2, double start_angle, double span_angle, int debug_color, int RGB_value){
    std::scoped_lock<std::mutex> lock(debugMutex);
    ZSS::Protocol::Debug_Msg* msg = guiDebugMsgs.add_msgs();
    msg->set_type(ZSS::Protocol::Debug_Msg::Debug_Type::Debug_Msg_Debug_Type_ARC);
    msg->set_color(ZSS::Protocol::Debug_Msg_Color(debug_color));
    if(debug_color == COLOR_USE_RGB) {
           msg->set_rgb_value(RGB_value);
       }
    ZSS::Protocol::Debug_Arc* arc = msg->mutable_arc();
    if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT ) {
        start_angle = Utils::Normalize(start_angle / 180.0 * PARAM::Math::PI + PARAM::Math::PI) / PARAM::Math::PI * 180.0;
    }
    arc->set_start(start_angle);
    arc->set_span(span_angle);
    ZSS::Protocol::Rectangle* rec = arc->mutable_rect();
    ZSS::Protocol::Point
        *p1_ = rec->mutable_point1(),
        *p2_ = rec->mutable_point2();
    CGeoPoint p1_G(p1.x(), p1.y());
    CGeoPoint p2_G(p2.x(), p2.y());
    if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT ){
        p1_G.setX(-p1.x());
        p1_G.setY(-p1.y());
        p2_G.setX(-p2.x());
        p2_G.setY(-p2.y());
    }
    p1_->set_x(p1_G.x());
    p1_->set_y(p1_G.y());
    p2_->set_x(p2_G.x());
    p2_->set_y(p2_G.y());
}
void CGDebugEngine::gui_debug_triangle(const CGeoPoint& p1, const CGeoPoint& p2, const CGeoPoint& p3, int debug_color,int RGB_value){
    std::scoped_lock<std::mutex> lock(debugMutex);
    ZSS::Protocol::Debug_Msg* msg = guiDebugMsgs.add_msgs();
    msg->set_type(ZSS::Protocol::Debug_Msg::Debug_Type::Debug_Msg_Debug_Type_POLYGON);
    msg->set_color(ZSS::Protocol::Debug_Msg_Color(debug_color));
    if(debug_color == COLOR_USE_RGB) {
           msg->set_rgb_value(RGB_value);
       }
    ZSS::Protocol::Debug_Polygon* tri = msg->mutable_polygon();
    ZSS::Protocol::Point* pos1 = tri->add_vertex();
    ZSS::Protocol::Point* pos2 = tri->add_vertex();
    ZSS::Protocol::Point* pos3 = tri->add_vertex();
	if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT ){
		pos1->set_x(-p1.x());
        pos1->set_y(-p1.y());
		pos2->set_x(-p2.x());
        pos2->set_y(-p2.y());
		pos3->set_x(-p3.x());
        pos3->set_y(-p3.y());
	}
	else{
		pos1->set_x(p1.x());
        pos1->set_y(p1.y());
		pos2->set_x(p2.x());
        pos2->set_y(p2.y());
		pos3->set_x(p3.x());
        pos3->set_y(p3.y());
    }
}
void CGDebugEngine::gui_debug_robot(const CGeoPoint& p, double robot_dir, int debug_color,int RGB_value){
    std::scoped_lock<std::mutex> lock(debugMutex);
    ZSS::Protocol::Debug_Msg* msg = guiDebugMsgs.add_msgs();
    msg->set_type(ZSS::Protocol::Debug_Msg::Debug_Type::Debug_Msg_Debug_Type_ROBOT);
    msg->set_color(ZSS::Protocol::Debug_Msg_Color(debug_color));
    if(debug_color == COLOR_USE_RGB) {
           msg->set_rgb_value(RGB_value);
       }
    ZSS::Protocol::Debug_Robot* robot = msg->mutable_robot();

	float rdir;
	if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT ){
		robot_dir = Utils::Normalize(robot_dir + PARAM::Math::PI);
	}
    rdir = robot_dir*180/PARAM::Math::PI; // 转成角度
	robot->set_dir(rdir);

    ZSS::Protocol::Point* robot_pos = robot->mutable_pos();

	if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT ){
		robot_pos->set_x(-p.x());
        robot_pos->set_y(-p.y());
	}
	else{
		robot_pos->set_x(p.x());
        robot_pos->set_y(p.y());
    }
}
void CGDebugEngine::gui_debug_msg(const CGeoPoint& p, const char* msgstr, int debug_color,int RGB_value, const double size, const int weight)
{
    std::scoped_lock<std::mutex> lock(debugMutex);
    ZSS::Protocol::Debug_Msg* msg = guiDebugMsgs.add_msgs();
    msg->set_type(ZSS::Protocol::Debug_Msg::Debug_Type::Debug_Msg_Debug_Type_TEXT);
    msg->set_color(ZSS::Protocol::Debug_Msg_Color(debug_color));
    if(debug_color == COLOR_USE_RGB) {
           msg->set_rgb_value(RGB_value);
       }
    ZSS::Protocol::Debug_Text* text = msg->mutable_text();
    text->set_size(size);
    text->set_weight(weight);
    ZSS::Protocol::Point* center = text->mutable_pos();
    if ( WorldModel::Instance()->option()->MySide() == PARAM::Field::POS_SIDE_RIGHT){
		center->set_x(-p.x());
        center->set_y(-p.y());
	}
	else{
		center->set_x(p.x());
        center->set_y(p.y());
	}
    text->set_text(msgstr);
}

void CGDebugEngine::gui_debug_curve(const CGeoPoint &start, const CGeoPoint &p1, const CGeoPoint &p2, const CGeoPoint &end, int debug_color, int RGB_value){
    std::scoped_lock<std::mutex> lock(debugMutex);
    ZSS::Protocol::Debug_Msg* msg = guiDebugMsgs.add_msgs();
    msg->set_type(ZSS::Protocol::Debug_Msg::Debug_Type::Debug_Msg_Debug_Type_BEZIER);
    msg->set_color(ZSS::Protocol::Debug_Msg_Color(debug_color));
    if(debug_color == COLOR_USE_RGB) {
           msg->set_rgb_value(RGB_value);
       }
    ZSS::Protocol::Debug_CubicBezier* curve = msg->mutable_bezier();
    ZSS::Protocol::Point
        *pos1 = curve->mutable_start(),
        *pos2 = curve->mutable_c1(),
        *pos3 = curve->mutable_c2(),
        *pos4 = curve->mutable_end();
    pos1->set_x(start.x());
    pos1->set_y(start.y());
    pos2->set_x(p1.x());
    pos2->set_y(p1.y());
    pos3->set_x(p2.x());
    pos3->set_y(p2.y());
    pos4->set_x(end.x());
    pos4->set_y(end.y());
}
void CGDebugEngine::gui_debug_lines(const std::vector<CGeoPoint>& p, int type, int debug_color,int RGB_value){
    std::scoped_lock<std::mutex> lock(debugMutex);
    ZSS::Protocol::Debug_Msg* msg = guiDebugMsgs.add_msgs();
    msg->set_type(ZSS::Protocol::Debug_Msg::Debug_Type::Debug_Msg_Debug_Type_LINES);
    msg->set_color(ZSS::Protocol::Debug_Msg_Color(debug_color));
    if(debug_color == COLOR_USE_RGB) {
        msg->set_rgb_value(RGB_value);
    }
    ZSS::Protocol::Debug_Lines* lines = msg->mutable_lines();
    lines->set_type(ZSS::Protocol::Debug_Lines::Type(type));
    for(auto& point : p){
        ZSS::Protocol::Point* pos = lines->add_vertex();
        pos->set_x(point.x());
        pos->set_y(point.y());
    }
}
void CGDebugEngine::send(bool teamIsBlue){
    static QByteArray data;
    std::scoped_lock<std::mutex> lock(debugMutex);
    int size = guiDebugMsgs.ByteSize();
    data.resize(size);
    guiDebugMsgs.SerializeToArray(data.data(),size);
    int sent_size = 0;
    int port = ZSS::Medusa::DEBUG_MSG_SEND[teamIsBlue?0:1];
    sent_size = sendSocket.writeDatagram(data,data.size(),QHostAddress(ZSS::LOCAL_ADDRESS),port);
    if(remote_debugger){
        sendSocket.writeDatagram(data,data.size(),QHostAddress(remote_address),teamIsBlue?remote_port:remote_port+1);
    }
//    std::cout << "size: " << data.size() << ' ' << sent_size << std::endl;
    guiDebugMsgs.clear_msgs();
}
