#include "DubinsCurve.h"
#include <math.h>
#include "utils.h"
#include "GDebugEngine.h"
#include <VisionModule.h>

double mod2pi(double theta)
{
    return theta - 2.0*PARAM::Math::PI*floor(theta/2.0/PARAM::Math::PI);
}

double DubinsCurve::dist_point2cir(const CGeoPoint center, const CGeoPoint pin, const CGeoPoint pout, const int isAntiCircle, const CGeoPoint p)
{
    bool InSector;
    int isAnti;
    CGeoSegment pseg(pin,pout);
    CVector center_to_middle = (pseg.center()-center).unit()*_radius;
    CVector center_to_pin = pin-center;
    if (center_to_middle.theta(center_to_pin) >0) isAnti = 1;
    else isAnti = -1;
    if (isAnti != isAntiCircle) center_to_middle = -center_to_middle;
    CGeoPoint middlePoint(center.x()+center_to_middle.x(), center.y()+center_to_middle.y());

    CGeoLine seperateline1(center,pin);
    CGeoLine seperateline2(center,pout);
    double flag_p_line1 = p.x()*seperateline1.a()+p.y()*seperateline1.b()+ seperateline1.c();
    double flag_p_line2 = p.x()*seperateline2.a()+p.y()*seperateline2.b()+ seperateline2.c();
    double flag_middle_line1 = middlePoint.x()*seperateline1.a()+middlePoint.y()*seperateline1.b()+ seperateline1.c();
    double flag_middle_line2 = middlePoint.x()*seperateline2.a()+middlePoint.y()*seperateline2.b()+ seperateline2.c();
    if (flag_p_line1*flag_middle_line1>0 && flag_p_line2*flag_middle_line2>0) InSector = true;
    else InSector = false;

    if (InSector)
    {
        CVector center2p = (p-center).unit()*_radius;
        CGeoPoint intersectPoint(center.x()+center2p.x(), center.y()+center2p.y());
        return intersectPoint.dist(p);
    }
    else
    {
        double dist_in = _startPos.dist(p);
        double dist_out = _finalPos.dist(p);
        return fmin(dist_in, dist_out);
    }
}


void DubinsCurve::LSL(const double alpha, const double beta, const double d, double& t, double& p, double& q)
{
    double sa = sin(alpha);
    double sb = sin(beta);
    double ca = cos(alpha);
    double cb = cos(beta);
    double c_ab = cos(alpha-beta);

    double tmp0 = d + sa - sb;
    double p_squared = 2 + pow(d,2) - 2*c_ab + 2*d*(sa-sb);
    if (p_squared<0)
    {
        t = 0;
        p = 0;
        q = 0;
    }
    double tmp1 = atan2(cb-ca, tmp0);
    t = mod2pi(-alpha + tmp1);
    p = sqrt(p_squared);
    q = mod2pi(beta - tmp1);
}

void DubinsCurve::RSR(const double alpha, const double beta, const double d, double& t, double& p, double& q)
{
    double sa = sin(alpha);
    double sb = sin(beta);
    double ca = cos(alpha);
    double cb = cos(beta);
    double c_ab = cos(alpha-beta);

    double tmp0 = d - sa + sb;
    double p_squared = 2 + pow(d,2) - 2*c_ab + 2*d*(sb-sa);
    if (p_squared<0)
    {
        t = 0;
        p = 0;
        q = 0;
    }
    double tmp1 = atan2(ca-cb, tmp0);
    t = mod2pi(alpha - tmp1);
    p = sqrt(p_squared);
    q = mod2pi(-beta + tmp1);
}

void DubinsCurve::LSR(const double alpha, const double beta, const double d, double& t, double& p, double& q)
{
    double sa = sin(alpha);
    double sb = sin(beta);
    double ca = cos(alpha);
    double cb = cos(beta);
    double c_ab = cos(alpha-beta);

    double p_squared = -2 + pow(d,2) + 2*c_ab + 2*d*(sa+sb);
    if (p_squared<0)
    {
        t = 0;
        p = 0;
        q = 0;
    }
    p = sqrt(p_squared);
    double tmp2 = atan2(-(ca+cb), d+sa+sb) - atan2(-2.0,p);
    t = mod2pi(-alpha + tmp2);
    q = mod2pi(-mod2pi(beta) + tmp2);
}

void DubinsCurve::RSL(const double alpha, const double beta, const double d, double& t, double& p, double& q)
{
    double sa = sin(alpha);
    double sb = sin(beta);
    double ca = cos(alpha);
    double cb = cos(beta);
    double c_ab = cos(alpha-beta);

    double p_squared = -2 + pow(d,2) + 2*c_ab - 2*d*(sa+sb);
    if (p_squared<0)
    {
        t = 0;
        p = 0;
        q = 0;
    }
    p = sqrt(p_squared);
    double tmp2 = atan2(ca+cb, d-sa-sb) - atan2(2.0,p);
    t = mod2pi(alpha - tmp2);
    q = mod2pi(beta - tmp2);
}

void DubinsCurve::RLR(const double alpha, const double beta, const double d, double& t, double& p, double& q)
{
    double sa = sin(alpha);
    double sb = sin(beta);
    double ca = cos(alpha);
    double cb = cos(beta);
    double c_ab = cos(alpha-beta);

    double tmp_rlr = (6.0 - pow(d,2) + 2.0*c_ab + 2.0*d*(sa-sb))/8.0;
    if (fabs(tmp_rlr) > 1.0)
    {
        t = 0;
        p = 0;
        q = 0;
    }
    p = mod2pi(2*PARAM::Math::PI - acos(tmp_rlr));
    t = mod2pi(alpha - atan2(ca-cb, d-sa+sb) + mod2pi(p/2.0));
    q = mod2pi(alpha - beta - t + mod2pi(p));
}

void DubinsCurve::LRL(const double alpha, const double beta, const double d, double& t, double& p, double& q)
{
    double sa = sin(alpha);
    double sb = sin(beta);
    double ca = cos(alpha);
    double cb = cos(beta);
    double c_ab = cos(alpha-beta);

    double tmp_lrl = (6.0 - pow(d,2) + 2.0*c_ab + 2.0*d*(-sa+sb))/8.0;
    if (fabs(tmp_lrl) > 1.0)
    {
        t = 0;
        p = 0;
        q = 0;
    }
    p = mod2pi(2*PARAM::Math::PI - acos(tmp_lrl));
    t = mod2pi(-alpha - atan2(ca-cb, d+sa-sb) + p/2.0);
    q = mod2pi(mod2pi(beta) - alpha - t + mod2pi(p));
}

void DubinsCurve::choosePath(const double alpha, const double beta, const double d, double& t, double& p, double& q, QString path_mode)
{
    if (path_mode=="LSL") DubinsCurve::LSL(alpha, beta, d, t, p, q);
    else if (path_mode=="RSR") DubinsCurve::RSR(alpha, beta, d, t, p, q);
    else if (path_mode=="LSR") DubinsCurve::LSR(alpha, beta, d, t, p, q);
    else if (path_mode=="RSL") DubinsCurve::RSL(alpha, beta, d, t, p, q);
    else if (path_mode=="RLR") DubinsCurve::RLR(alpha, beta, d, t, p, q);
    else if (path_mode=="LRL") DubinsCurve::LRL(alpha, beta, d, t, p, q);
}

void DubinsCurve::messageCal(CGeoPoint& pcenter1, CGeoPoint& p1, int& isAntiCircle1, CGeoPoint& pcenter2, CGeoPoint& p2, int& isAntiCircle2, double t, double p, double q, QString path_mode)
{
    if (path_mode=="LSL") isAntiCircle1 = 1, isAntiCircle2 = 1;
    else if (path_mode=="RSR") isAntiCircle1 = -1, isAntiCircle2 = -1;
    else if (path_mode=="LSR") isAntiCircle1 = 1, isAntiCircle2 = -1;
    else if (path_mode=="RSL") isAntiCircle1 = -1, isAntiCircle2 = 1;

    CVector start_to_pcenter1 = Utils::Polar2Vector(_radius, _start_dir+isAntiCircle1*PARAM::Math::PI/2);
    pcenter1.fill(_startPos.x()+start_to_pcenter1.x(), _startPos.y()+start_to_pcenter1.y());
    CVector pcenter1_to_p1 = -start_to_pcenter1.rotate(isAntiCircle1*t);
    p1.fill(pcenter1.x()+pcenter1_to_p1.x(), pcenter1.y()+pcenter1_to_p1.y());

    CVector final_to_pcenter2 = Utils::Polar2Vector(_radius, _final_dir+isAntiCircle2*PARAM::Math::PI/2);
    pcenter2.fill(_finalPos.x()+final_to_pcenter2.x(), _finalPos.y()+final_to_pcenter2.y());
    CVector pcenter2_to_p2 = -final_to_pcenter2.rotate(-isAntiCircle2*q);
    p2.fill(pcenter2.x()+pcenter2_to_p2.x(), pcenter2.y()+pcenter2_to_p2.y());
}

void DubinsCurve::plotPath(CGeoPoint& pcenter1, CGeoPoint& p1, int& isAntiCircle1, CGeoPoint& pcenter2, CGeoPoint& p2, int& isAntiCircle2)
{
    GDebugEngine::Instance()->gui_debug_arc(pcenter1, _radius, 0,360,1);
    GDebugEngine::Instance()->gui_debug_arc(pcenter2, _radius, 0,360,1);
    GDebugEngine::Instance()->gui_debug_line(p1,p2);
    GDebugEngine::Instance()->gui_debug_x(p1);
    GDebugEngine::Instance()->gui_debug_x(p2);
    GDebugEngine::Instance()->gui_debug_line(_startPos, CGeoPoint(_startPos.x()+500*cos(_start_dir), _startPos.y()+500*sin(_start_dir)));
    GDebugEngine::Instance()->gui_debug_line(_finalPos, CGeoPoint(_finalPos.x()+500*cos(_final_dir), _finalPos.y()+500*sin(_final_dir)));
}

DubinsCurve::DubinsCurve(const CGeoPoint startPos, const double start_dir, const CGeoPoint finalPos, const double final_dir, const double radius, const CVisionModule* pVision, const double obs_radius, CGeoPoint& pcenter1, CGeoPoint& p1, int& isAntiCircle1, CGeoPoint& pcenter2, CGeoPoint& p2, int& isAntiCircle2)
{
    // initial
    _startPos = startPos;
    _start_dir = start_dir;
    _finalPos = finalPos;
    _final_dir = final_dir;
    _radius = radius;

    // coordinate system transformation
    double endPos_x = (finalPos.x()-startPos.x())*cos(start_dir) + (finalPos.y()-startPos.y())*sin(start_dir);
    double endPos_y = -(finalPos.x()-startPos.x())*sin(start_dir) + (finalPos.y()-startPos.y())*cos(start_dir);
    CGeoPoint endPos(endPos_x, endPos_y);
    double endDir = final_dir-start_dir;

    double D = CGeoPoint(0,0).dist(endPos);
    double d = D/radius;
    double theta = mod2pi(atan2(endPos.y(),endPos.x()));
    double alpha = mod2pi(-theta);
    double beta = mod2pi(endDir-theta);

//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3500),QString("endPos.x: %1, endPos.y: %2").arg(endPos.x()).arg(endPos.y()).toLatin1());
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3700),QString("theta: %1, alpha: %2, beta: %3, d: %4").arg(theta).arg(alpha).arg(beta).arg(d).toLatin1());

    QString path_list[4] = {"LSL","RSR","LSR","RSL"};
    QString best_path;
    double best_cost=qInf(), cost=0, bt=0, bp=0, bq=0, t=0, p=0, q=0, obs_cost;

    for (int i = 0; i<=3; i++)
    {
        obs_cost = 0;
        choosePath(alpha, beta, d, t, p, q, path_list[i]);
        messageCal(pcenter1, p1, isAntiCircle1, pcenter2, p2, isAntiCircle2, t, p, q, path_list[i]);

        //circle collide with obs
        CGeoPoint obsPos(9999,9999);
        CGeoSegment p1_to_p2(p1,p2);
        double dist_obs_to_line = 9999;
        for (int j=0; j <= 15; j++)
        {
            if (pVision->ourPlayer(j).Valid()) obsPos = pVision->ourPlayer(j).Pos(); //ourcar
            if (startPos.dist(obsPos)<10) obsPos.fill(9999,9999);
            dist_obs_to_line = p1_to_p2.dist2Point(obsPos);
            if (dist_point2cir(pcenter1, _startPos, p1, isAntiCircle1, obsPos) < obs_radius || dist_point2cir(pcenter2, p2, _finalPos, isAntiCircle2, obsPos) < obs_radius || dist_obs_to_line < obs_radius)
            {
                obs_cost = 9999;
                break;
            }

            if (pVision->theirPlayer(j).Valid()) obsPos = pVision->theirPlayer(j).Pos(); //theircar
            dist_obs_to_line = p1_to_p2.dist2Point(obsPos);
            if (dist_point2cir(pcenter1, _startPos, p1, isAntiCircle1, obsPos) < obs_radius || dist_point2cir(pcenter2, p2, _finalPos, isAntiCircle2, obsPos) < obs_radius || dist_obs_to_line < obs_radius)
            {
                obs_cost = 9999;
                break;
            }
        }

        if (t==0 && p==0 && q==0) continue;
        cost = fabs(t) + fabs(p) + fabs(q) + obs_cost;
        if (best_cost > cost)
        {
            bt = t;
            bp = p;
            bq = q;
            best_cost = cost;
            best_path = path_list[i];
        }
    }
    if (best_cost > 9999) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500,3000),"fuck!!!");
    messageCal(pcenter1, p1, isAntiCircle1, pcenter2, p2, isAntiCircle2, bt, bp, bq, best_path);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,1500),best_path.toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,1300),QString("bt: %1, bp: %2, bq: %3").arg(bt).arg(bp).arg(bq).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,1100),QString("pcenter1.x: %1").arg(pcenter1.x()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,900),QString("pcenter1.y: %1").arg(pcenter1.y()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,700),QString("pcenter2.x: %1").arg(pcenter2.x()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,500),QString("pcenter2.y: %1").arg(pcenter2.y()).toLatin1());
    plotPath(pcenter1, p1, isAntiCircle1, pcenter2, p2, isAntiCircle2);
}
