#ifndef CASILLAS_H
#define CASILLAS_H
#include <skill/PlayerTask.h>
#include <vector>
#include <complex>
#include <CommandFactory.h>

class Casillas : public CStatedTask{
public:
    Casillas();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
protected:
    virtual void toStream(std::ostream& os) const { os << "Casillas 2021"; }
private:
    void checkState(const CVisionModule* pVision);
    void showBallLine(CGeoPoint ballPos);
    bool compute_1d(double distance, double V0, double acc, double dec, double maxSpeed, double& nextspeed, double& expectedTime,  double delta_T, bool is_X);
    bool Ferrari(double a, double b, double c, double d, double e, std::vector<double>& solution);
    bool generateSavePoint(CGeoPoint ballPos, CVector ballVel);
    bool checkavailable(const CVisionModule *pVision, CVector& nextSpeed);
    int _lastCycle;
    int _flag;
    CGeoPoint _savePos;
    CVector _nextCommand;
    enum STATE{
        NOTHING = 0,
        NOZEROSAVE,
        ZEROSAVE
    };
    STATE _state;
};

#endif // CASILLAS_H

