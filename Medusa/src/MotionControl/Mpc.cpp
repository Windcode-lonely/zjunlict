#include "Mpc.h"
#include <iostream>

MPC::MPC(int timestep, Eigen::Vector3d dynamic){
    _A = Eigen::MatrixXd(6,6);
    _A << Eigen::Matrix3d::Identity(), Eigen::Matrix3d::Identity()/FRAMERATE,
            Eigen::Matrix3d::Zero(), Eigen::Matrix3d::Identity();
    _B = Eigen::MatrixXd(6,3);
    _B.block<3,3>(0,0) = Eigen::Matrix3d::Identity()/FRAMERATE/FRAMERATE/2.0;
    _B.block<3,3>(3,0) = Eigen::Matrix3d::Identity()/FRAMERATE;
    _C = Eigen::MatrixXd(6,6);
    _C << Eigen::Matrix3d::Identity(), Eigen::Matrix3d::Zero(),
            Eigen::Matrix3d::Zero(), Eigen::Matrix3d::Identity();
    _Q = Eigen::MatrixXd(6,6);
    _Q(0,0) = W_errorx;
    _Q(1,1) = W_errory;
    _Q(2,2) = W_cte;
    _Q(3,3) = W_vx;
    _Q(4,4) = W_vy;
    _Q(5,5) = W_omega;
    _R = Eigen::MatrixXd(3,3);
    _R(0,0) = W_ax;
    _R(1,1) = W_ay;
    _R(2,2) = W_omegadot;
//    std::cout << _A << std::endl;
//    std::cout << _B << std::endl;
//    std::cout << _C << std::endl;
//    std::cout << _Q << std::endl;
//    std::cout << _R << std::endl;
    _N = timestep;
    _dynamic = Eigen::Vector3d(3);
    _dynamic = dynamic;
}

void MPC::solve(Eigen::VectorXd state){
    Eigen::MatrixXd Q(6*_N, 6*_N);
    Eigen::MatrixXd R(3*_N, 3*_N);
    Eigen::MatrixXd temp(6,6);
    for(int i=0;i<_N;i++){
        Q.block<6,6>(i*6, i*6) = _Q;
        R.block<3,3>(i*3, i*3) = _R;
    }
    Eigen::MatrixXd S(6*_N, 3*_N);
    Eigen::MatrixXd T(6*_N, 6);
    temp = _A;
    for(int i=0;i<_N;i++){
        T.block<6,6>(i*6, 0) = temp;
        temp = temp*_A;
    }
//    std::cout<<T<<std::endl;
    for(int i=0;i<_N;i++){
        S.block<6,3>(i*6,i*3) = _B;
        for(int j=0;j<i;j++){
            S.block<6,3>(i*6,j*3) = T.block<6,6>((i-j-1)*6,0)*_B;
        }
    }
//    std::cout<<S<<std::endl;
    Eigen::VectorXd U(3*_N);
//    std::cout<<(2*R+S.transpose()*Q*S)<<std::endl;
//    std::cout<<-(2*R+S.transpose()*Q*S).inverse()<<std::endl;
    U = -(2*R+S.transpose()*Q*S).inverse()*((2*T.transpose()*Q*S).transpose())*state;
//    std::cout<<Q<<std::endl;
//    std::cout<<R<<std::endl;
//    std::cout<<T<<std::endl;
//    std::cout<<S<<std::endl;
    prePos.clear();
    prePos.push_back(state);
    for(int i=0;i<_N;i++){
        for(int j=0;j<3;j++){
            if(U(3*i+j) > _dynamic(j)) U(3*i+j) = _dynamic(j);
            else if(U(3*i+j) < -_dynamic(j)) U(3*i+j) = -_dynamic(j);
        }
        state = _A*state + _B*U.segment(3*i,3);
        std::cout <<"U"<< state<<std::endl;
        prePos.push_back(state);
    }
    std::cout<<U<<std::endl;
}


