#ifndef MPC_H
#define MPC_H
#include <eigen3/Eigen/Core>
#include <eigen3/Eigen/Dense>
#include <vector>

const double FRAMERATE = 25.0;
const double W_errorx = 10.0;
const double W_errory = 20.0;
const double W_cte = 500.0;
const double W_omega = 10.0;
const double W_vx = 1.0;
const double W_vy = 1.0;
const double W_ax = 0.1;
const double W_ay = 0.1;
const double W_omegadot = 0.5;

class MPC
{
public:
    MPC(int timestep, Eigen::Vector3d dynamic);
    Eigen::VectorXd coff;
    std::vector<Eigen::VectorXd> prePos;
    void solve(Eigen::VectorXd state);
private:
    Eigen::VectorXd _dynamic;
    Eigen::MatrixXd _A;
    Eigen::MatrixXd _B;
    Eigen::MatrixXd _C;
    Eigen::MatrixXd _Q;
    Eigen::MatrixXd _R;
    int _N;
};

#endif // MPC_H
