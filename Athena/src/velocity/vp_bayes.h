// =============================================================================
// vp_bayes.h — 本体速度感知的贝叶斯滤波升级层（UKF + VB + IMM）
//
// 与 accel_velocity_estimator_ekf.h（v3 EKF）是并列实现，接口尽量对齐，便于 A/B。
//
// 为什么要换掉 EKF，逐条对应实测痛点：
//
//  (1) UKF（无迹变换代替数值雅可比）
//      EKF 的 F 是 eps=1e-6 的中心差分（实际是前向差分），误差 O(eps)。
//      更关键的是速度更新链：v_world = R(yaw)·a_body，yaw 进 cos/sin 后是
//      强非线性；欧拉角速率方程还带 tan(pitch) 奇异性。线性化在 |yaw 误差|
//      大或 dt 大（掉帧、串口抖）时失真。
//      UKF 用 2n+1 个 sigma 点直接传播（平面 7 维下为 15 个），二阶精度，且不需要解析/数值雅可比。
//
//  (2) VB 自适应量测噪声（变分贝叶斯）
//      现状痛点：R_vision / R_wheel 必须手填且实测标定，填错就崩
//      （集成自测：延迟参数填 0，RMS 从 4.78 涨到 26.0 cm/s）。
//      视觉噪声随距离/光照/遮挡变化，轮速噪声随地面变化——一个常数 R 不可能对。
//      VB-AKF 把 R 看成随机变量（逆 Gamma 先验），每帧用量测残差更新 (alpha,beta)，
//      R 自动跟着变，且带遗忘因子（rho=0.95）跟踪非平稳。
//
//  (3) 鲁棒软门控（Gaussian + Uniform 混合后验）
//      现状是硬拒绝（NIS 超限整帧丢弃）。问题是硬门控是个二值开关：单帧偶发
//      误识别被当成"整帧垃圾"，而连续偏差时又会死锁。
//      贝叶斯做法：把量测建模成 "inlier 高斯 + outlier 均匀" 的混合，
//      后验 inlier 概率 w = p_in/(p_in+p_out)，用 w 缩放卡尔曼增益。
//      w=1 退化为标准 KF，w→0 等价软拒绝，且连续离群时自动平滑过渡，不跳变。
//
//  (4) IMM（交互多模型）
//      "静止"和"运动"是两个物理模型，不是一个模型的两种参数。原 EKF 用
//      confirmed_still 硬切换（ZUPT 只在确认静止时开），切换瞬间状态有跳变，
//      且静止判据本身容易误判（匀速直行≈静止）。
//      IMM 并行跑两个滤波器（速度保持模型 / 加速度积分模型），用似然更新
//      模型概率，输出是加权混合。停车、起步都是平滑过渡，不需要阈值。
//
// ---------------------------------------------------------------------------
// 数学约定
// ---------------------------------------------------------------------------
//  状态 x[7] = [vx, vy, yaw, bax, bay, baz, bgz]
//  平面运动假设：车在地面运动，只绕 z 轴转（roll/pitch 恒 0，gx/gy 不参与）。
//  加速度计水平分量直接按 yaw 旋到世界系积分；az 只用于静止判据，重力固定抵消。
//  UT 参数  alpha=0.5, beta=2, kappa=0（见 reset）：n+lambda = alpha^2*(n+kappa) = 1.75
//           W0m = lambda/(n+lambda) = -3,  W0c = W0m + 1 - alpha^2 + beta = -0.25,
//           Wi = 1/(2*(n+lambda)) = 0.2857。注意负权重较大，alpha 不宜再小。
//
//  VB 递推（Särkkä & Nummenmaa 2009，标量各向同性版）：
//    alpha_k^- = rho(alpha_{k-1}-1)+1,  beta_k^- = rho*beta_{k-1}
//    迭代 N 次:  R = beta/(alpha-1) * R_nom
//                K = P H' S^-1,  m = m + K y,  P = P - K S K'
//                beta += 0.5 * E[(y-Hm)'(y-Hm)] / R_nom,  alpha += 0.5
//
// 鲁棒权重（log 域，避免溢出）：
//    log w = log p_in(y) - logaddexp( log p_in(y), log pi0 - log V_out )
//
// ---------------------------------------------------------------------------
// 用法（与 EKF 版一致，可直接替换）
// ---------------------------------------------------------------------------
//   UkfEstimator est;
//   est.predict(ax,ay,az, gx,gy,gz, dt);    // 内部含开机标定
//   est.update_att(ax,ay,az);               // M1 姿态
//   est.update_wheel(vx_w, vy_w);           // M2 轮速（含 VB + 软门控）
//   est.update_vision_delayed(vx,vy,delay); // M4 视觉速度（OOSM）
//   est.update_yaw_delayed(yaw,delay);      // M5 视觉 yaw
//   ImmEstimator imm;  imm.xxx(...)         // 两模型版本，接口相同
// =============================================================================
#ifndef VP_BAYES_H
#define VP_BAYES_H

#include <algorithm>
#include <cmath>

namespace vp {

static const double B_G  = 9.81;
static const double B_PI = 3.14159265358979323846;

inline double bWrapPi(double a) {
    while (a >  B_PI) a -= 2.0 * B_PI;
    while (a < -B_PI) a += 2.0 * B_PI;
    return a;
}

// 下三角 Cholesky：P = L L^T。失败返回 false（P 非正定）
inline bool bChol(const double* P, double* L, int n) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j <= i; j++) {
            double s = P[i * n + j];
            for (int k = 0; k < j; k++) s -= L[i * n + k] * L[j * n + k];
            if (i == j) {
                if (s <= 1e-18) return false;
                L[i * n + i] = std::sqrt(s);
            } else {
                L[i * n + j] = s / L[j * n + j];
            }
        }
        for (int j = i + 1; j < n; j++) L[i * n + j] = 0.0;
    }
    return true;
}

inline bool bInv2(const double* M, double* Minv) {
    double det = M[0] * M[3] - M[1] * M[2];
    if (std::fabs(det) < 1e-18) return false;
    double inv = 1.0 / det;
    Minv[0] =  M[3] * inv; Minv[1] = -M[1] * inv;
    Minv[2] = -M[2] * inv; Minv[3] =  M[0] * inv;
    return true;
}

inline bool bInv3(const double* M, double* Minv) {
    double a = M[0], b = M[1], c = M[2];
    double d = M[3], e = M[4], f = M[5];
    double g = M[6], h = M[7], i = M[8];
    double det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    if (std::fabs(det) < 1e-18) return false;
    double inv = 1.0 / det;
    Minv[0] = (e * i - f * h) * inv;  Minv[1] = (c * h - b * i) * inv;  Minv[2] = (b * f - c * e) * inv;
    Minv[3] = (f * g - d * i) * inv;  Minv[4] = (a * i - c * g) * inv;  Minv[5] = (c * d - a * f) * inv;
    Minv[6] = (d * h - e * g) * inv;  Minv[7] = (b * g - a * h) * inv;  Minv[8] = (a * e - b * d) * inv;
    return true;
}

// log(exp(a)+exp(b))，数值稳定
inline double bLogAddExp(double a, double b) {
    double m = std::max(a, b);
    if (m < -1e300) return m;
    return m + std::log(std::exp(a - m) + std::exp(b - m));
}

// =============================================================================
// UkfEstimator — 单模型 UKF（含 VB 自适应 R + 鲁棒软门控 + OOSM 延迟补偿）
// =============================================================================
class UkfEstimator {
public:
    static const int NX = 7;
    static const int NS = 2 * NX + 1;      // 15 个 sigma 点

    enum { IVX = 0, IVY, IYAW, IBX, IBY, IBZ, IBGZ };

    // 过程模型：0 = 加速度积分（运动模型），1 = 速度保持（静止模型，IMM 用）
    int motion_model = 0;
    int att_mode = 5;                      // 与 EKF 版语义相同：5=仅静止时校姿态

    UkfEstimator() { reset(); }

    void reset() {
        for (int i = 0; i < NX; i++) {
            x_[i] = 0.0;
            for (int j = 0; j < NX; j++) P_[i * NX + j] = 0.0;
        }
        double p0[NX];
        p0[IVX] = p0[IVY] = 0.25;
        p0[IYAW] = 0.01;
        p0[IBX] = p0[IBY] = p0[IBZ] = 0.0025;
        p0[IBGZ] = 4e-4;
        for (int i = 0; i < NX; i++) P_[i * NX + i] = p0[i];

        q_psd_[IVX] = q_psd_[IVY] = 0.02;
        q_psd_[IYAW] = 2e-4;
        q_psd_[IBX] = q_psd_[IBY] = q_psd_[IBZ] = 2e-7;
        q_psd_[IBGZ] = 2e-9;

        // 机动自适应 Q（0 = 关闭，等价旧版固定 Q）
        q_vel_adapt_ = 0.0;
        q_vel_mul_max_ = 25.0;

        // --- UT 权重 ---
        alpha_ut = 0.5; beta_ut = 2.0; kappa_ut = 0.0;
        _updateWeights();

        // --- 姿态 / 零偏 ---
        r0 = 0.05; k_mot = 1.0;
        att_max_rate = 0.02;
        last_dt_ = 0.005;
        a_motion = 0.0;

        // --- 量测噪声标称值（VB 会把它们当"基准尺度"自适应缩放）---
        R_wheel_nom  = 0.05 * 0.05;
        R_vision_nom = 0.04 * 0.04;
        R_yaw_nom    = 0.02 * 0.02;
        zupt_sigma   = 0.02;

        // --- VB 状态（alpha>1 才有意义；初值给"信标称值"的弱先验）---
        vb_on_ = true;
        vb_rho = 0.95;
        vb_iter = 2;
        vb_a_wheel = 3.0; vb_b_wheel = 2.0;    // E[R] = b/(a-1) * R_nom = 1×R_nom
        vb_a_vis   = 3.0; vb_b_vis   = 2.0;
        vb_a_yaw   = 3.0; vb_b_yaw   = 2.0;
        vb_min_scale = 0.05;
        vb_max_scale = 2.0;

        // --- 鲁棒门控（0=无, 1=硬拒绝【默认】, 2=软权重, 3=纯贝叶斯 inlier 概率）---
        // 默认 1 而非 2：实测"偏差型离群"（轮速打滑）下软门控会被 P 膨胀反噬，
        // 见 _vel2 里 gate_mode==2 分支的说明。软/纯贝叶斯版本保留作对照与备用。
        gate_mode_ = 1;
        pi_out_   = 0.05;                      // 离群先验概率
        V_out_    = 8.0 * 8.0;                 // 离群均匀分布支撑体积（速度空间 (m/s)^2）
        soft_reject_count_ = 0;
        gate_chi2_ = 9.21;
        gate_floor_ = 0.05;
        reanchor_after_ = 20;
        consec_soft_ = 0;
        reanchor_Rmul_ = 20.0;
        last_w_ = 1.0;
        outlier_ema_ = 0.02;                   // 离群率的滑动估计（初值 ≈ 写死 0.05 时的力度）

        // --- 静止判据（与 EKF 版同参数）---
        still_lpf_hz = 5.0; still_dv = 0.08; still_dw = 0.15; still_hold = 0.20;
        still_t_ = 0.0; fn_lp_ = B_G; wn_lp_ = 0.0;
        stationary_ = false; confirmed_still_ = false;
        wheel_v_ = 0.0; wheel_valid_ = false; zupt_wheel_v = 0.15;
        vision_slow_ = false; vision_still_v = 0.06; vision_t_last_ = -1e9;
        vision_t_meas_ = -1e9; vision_v_lp_ = 1e9;

        // --- 原地急转检测 ---
        // 为什么需要单独一套判据：静止判据要求 |ω| 小，而"原地转 180°"是
        // v≈0 且 ω 峰值 5 rad/s，两边都不落。不识别出来的话，这一段既不
        // 做 ZUPT、也不做任何速度约束，纯靠加计积分——而加计测到的是
        // IMU 杆臂的向心/切向加速度，1 秒能积出 0.6 m/s 虚假速度。
        spin_on = true;
        spin_w_min = 1.5;      // rad/s，约 86 deg/s
        spin_dv = 0.8;         // m/s^2，水平比力上限（排除急加速/急刹）
        spin_v_max = 0.35;     // m/s，速度上限（排除弧线行驶）
        spin_hold = 0.04;      // s，连续确认时间
        spin_alpha_min = 6.0;  // rad/s^2，角加速度触发阈值（抓旋转启动/停止）
        spin_alpha_lpf_hz = 8.0;
        wn_prev_ = 0.0; alpha_lp_ = 0.0;
        spin_sigma = 0.15;     // m/s，零速软约束的 sigma
        spin_q_mul = 0.15;     // 旋转期间速度 Q 缩放
        spinning_ = false; spin_t_ = 0.0; spin_used_ = 0;
        vb_a_spin = 1.0; vb_b_spin = 1.0;

        // --- 标定 ---
        calib_time = 1.5; calibrating = true; calib_t = 0.0;
        sx = sy = sz = sN = sgx = sgy = sgz = 0.0;

        // --- 历史缓冲（OOSM）---
        t_now_ = 0.0; hist_n_ = 0; hist_head_ = 0;
        max_delay_ = 0.5;
        enable_vision_ = false;

        chol_fail_ = 0;
        upd_ok_ = 0; upd_soft_ = 0; upd_hard_ = 0;
        yaw_used_ = 0; yaw_reject_ = 0;
        vision_used_ = 0; zupt_count_ = 0;
        last_vision_loglike_ = 0.0; last_vel_loglike_ = 0.0;
        _cur_delay = 0.0;

        // --- 在线延迟估计 ---
        auto_delay_ = false;
        for (int i = 0; i < NDL; i++) {
            dl_grid_[i] = 0.015 * i;          // 0 / 15 / ... / 195 ms
            dl_ll_[i] = 0.0;
            dl_p_[i] = 1.0 / NDL;
        }
        dl_est_ = 0.070;                      // 先验均值 ≈ 新版 TOTAL_LATED_FRAME 理论值
        dl_pmax_ = 1.0 / NDL;
        dl_pmap_ = 0.0;
        dl_frames_ = 0;
        delay_ll_gamma_ = 0.995;
        delay_ll_clip_ = 3.0;
        delay_shadow_max_dev_ = 0.35;

        // --- 在线轮速尺度估计（v_true = s · v_wheel）---
        // 动机（实测）：轮速恒定偏 15%（轮径磨损、地毯压缩、胎面滑移的常值分量）
        // 时，硬门控根本"看不见"它——偏差不够大到被判离群，却一直往一个方向拉，
        // 连续拒绝几十帧后又触发斜坡重锚，把偏差整个灌进状态：RMS 从 1.6 涨到
        // 16.6 cm/s（10 倍），比没有轮速还差。
        // 做法：把 s 当成离散随机变量（0.80~1.20，步长 0.01）在线做贝叶斯，
        // 用"视觉速度 / 该时刻轮速"构造似然。关键点是用 **视觉** 而不是状态做参考：
        // 状态已经被轮速污染过，拿它做参考是自证。似然用 inlier/outlier 混合
        // （outlier 分量对 s 是平的），所以成段打滑（1.6x）只会"不投票"，不会拉偏。
        wheel_scale_on_ = true;
        for (int i = 0; i < NSW; i++) {
            sw_grid_[i] = 0.80 + 0.01 * i;
            // 先验：1.0 ± 0.10 的高斯（宁可先不信轮速，也不要先信错）
            double d = (sw_grid_[i] - 1.0) / 0.10;
            sw_p_[i] = std::exp(-0.5 * d * d);
        }
        {
            double sum = 0.0;
            for (int i = 0; i < NSW; i++) sum += sw_p_[i];
            for (int i = 0; i < NSW; i++) sw_p_[i] /= sum;
        }
        sw_ = 1.0; sw_var_ = 0.10 * 0.10; sw_n_ = 0; sw_skip_ = 0;
        sw_sig_ = 0.06;          // 单帧残差 sigma（m/s）：视觉 4 + 轮速 2 + 建模余量
        sw_pi_ = 0.25;           // 离群（打滑）先验
        sw_vout_ = 1.2;          // 离群均匀支撑（m/s）
        sw_vmin_ = 0.40;         // m/s，低于此速度不学（比值不可辨）
        sw_eps_ = 0.004;         // 每帧向均匀混合的比例（70Hz 下记忆 ≈ 3.6 s）
    }

    // -------------------------------------------------------------------------
    // 预测：UT 传播
    // -------------------------------------------------------------------------
    void predict(double ax, double ay, double az, double gx, double gy, double gz, double dt) {
        if (dt <= 0) return;
        if (calibrating) { _calib(ax, ay, az, gx, gy, gz, dt); return; }
        last_dt_ = dt;
        _detectStill(ax, ay, az, gx, gy, gz, dt);

        // 原地急转期间改用"速度保持"过程模型（model=2）：
        // 此时加计水平分量是杆臂项而非平移加速度，积分它必然得到虚假速度。
        int mm = motion_model;
        if (spinning_) mm = 2;

        // sigma 点
        double L[NX * NX];
        if (!bChol(P_, L, NX)) {
            // P 非正定：加抖动重试（数值保护，实测很少触发）
            double Pj[NX * NX];
            bool ok = false;
            for (int tries = 0; tries < 3 && !ok; tries++) {
                double jit = std::pow(10.0, -12.0 + 2.0 * tries);
                for (int i = 0; i < NX * NX; i++) Pj[i] = P_[i];
                for (int i = 0; i < NX; i++) Pj[i * NX + i] += jit;
                ok = bChol(Pj, L, NX);
            }
            if (!ok) {                       // 兜底：不传播协方差，只动名义状态
                chol_fail_++;
                fNominal(x_, ax, ay, az, gx, gy, gz, dt, mm, x_);
                t_now_ += dt; _pushHist();
                return;
            }
        }

        const double c = std::sqrt((double)NX + lambda_);
        double chi[NS][NX], chip[NS][NX];
        for (int i = 0; i < NX; i++) chi[0][i] = x_[i];
        for (int k = 0; k < NX; k++) {
            for (int s = 0; s < 2; s++) {
                int idx = 1 + 2 * k + s;
                double sign = (s == 0) ? 1.0 : -1.0;
                for (int i = 0; i < NX; i++) chi[idx][i] = x_[i] + sign * c * L[i * NX + k];
            }
        }
        double ab0[3] = {0, 0, 0};
        for (int j = 0; j < NS; j++) {
            double ab[3];
            fNominal(chi[j], ax, ay, az, gx, gy, gz, dt, mm, chip[j], ab);
            if (j == 0) { ab0[0] = ab[0]; ab0[1] = ab[1]; ab0[2] = ab[2]; }
        }

        // 加权均值（yaw 角度平均，避免跨 ±pi 时被平均到 0）
        double xm[NX];
        for (int i = 0; i < NX; i++) xm[i] = 0.0;
        for (int j = 0; j < NS; j++)
            for (int i = 0; i < NX; i++) xm[i] += wm_[j] * chip[j][i];
        {
            double ref = chip[0][IYAW], s = 0.0;
            for (int j = 0; j < NS; j++) s += wm_[j] * bWrapPi(chip[j][IYAW] - ref);
            xm[IYAW] = ref + s;
        }
        // 协方差
        double Pn[NX * NX];
        for (int i = 0; i < NX * NX; i++) Pn[i] = 0.0;
        for (int j = 0; j < NS; j++) {
            double d[NX];
            for (int i = 0; i < NX; i++) {
                d[i] = chip[j][i] - xm[i];
                if (i == IYAW) d[i] = bWrapPi(d[i]);
            }
            for (int a = 0; a < NX; a++)
                for (int b = 0; b < NX; b++) Pn[a * NX + b] += wc_[j] * d[a] * d[b];
        }
        // 机动自适应 Q：速度过程噪声按本帧机体比力幅值放大。
        // 依据：固定 Q 只有两种取法——取小则机动段（|a|>2 m/s^2）滞后，
        // 取大则静止/匀速段抖动。而"到底会怎么机动"由本帧比力直接给出，
        // 不需要靠 IMM 去猜（IMM 实测无收益，因为两模型共享同一过程结构）。
        // 理论形式：速度随机游走 Q = (sigma_a * dt)，sigma_a 与 |a_b| 成正比，
        // 折算成 PSD 增量即 q_v * (1 + k * |a_b|^2)。
        const double am2 = ab0[0] * ab0[0] + ab0[1] * ab0[1];
        double qv_mul = 1.0 + q_vel_adapt_ * am2;
        if (qv_mul > q_vel_mul_max_) qv_mul = q_vel_mul_max_;
        for (int i = 0; i < NX; i++) {
            for (int j = 0; j < NX; j++) {
                P_[i * NX + j] = 0.5 * (Pn[i * NX + j] + Pn[j * NX + i]);
            }
            double qv = q_psd_[i];
            if (i == IVX || i == IVY) {
                qv *= qv_mul;
                // 原地转期间速度真值几乎不变，放大 Q 只会让虚假速度有容身之处
                if (spinning_) qv *= spin_q_mul;
            }
            P_[i * NX + i] += qv * dt;
        }
        for (int i = 0; i < NX; i++) x_[i] = xm[i];

        a_motion = std::sqrt(am2);

        // 原地急转期间额外加一条"速度≈0"的软约束。
        // 光靠"不积分"只能防止新增误差，压不住进入旋转前已经积累的残余；
        // 而这段的物理事实是车体中心确实不移动，属于硬约束，值得用。
        if (spinning_) _applySpinZero();

        // ---- 影子轨迹：纯 IMU 积分速度（不参与任何量测修正）----
        // 用途：给"在线延迟估计"提供一份不被 OOSM 回写污染的参考。
        // 为什么必须用独立的轨迹：延迟估计的比较基准如果取自"被量测修正过的
        // 状态历史"，那么一旦选中某个延迟 d，_applyCorrectionBack 就会把
        // x(t-d) 拽成刚好等于量测值，于是 d 的残差恒为 0、后验立刻坍缩并锁死
        // （实测真实 97 ms 被锁死在 135 ms）。影子轨迹不接收量测，不受此影响。
        // 代价是它会缓慢漂移（零偏残余、重力投影误差），但只用于"形状比对"，
        // 而延迟信息来自机动段的速度变化，1~2 s 内的漂移远小于噪声。
        if (!calibrating) {
            double cwv = std::cos(x_[IYAW]), swv = std::sin(x_[IYAW]);
            vxi_ += (cwv * ab0[0] - swv * ab0[1]) * dt;
            vyi_ += (swv * ab0[0] + cwv * ab0[1]) * dt;
        }
        _pushImu(t_now_ + dt, vxi_, vyi_);

        t_now_ += dt;
        _pushHist();
    }

    // -------------------------------------------------------------------------
    // M1 姿态（比力方向）。实现与 EKF 版一致（限速 + 仅静止更新零偏），
    // 因为这部分"什么时候可以信任加速度计"是物理可观测性问题，换滤波器无解。
    // -------------------------------------------------------------------------
    void update_att(double ax, double ay, double az) {
        // 平面运动模型：车体只在水平面内运动、只绕 z 轴转，roll/pitch 恒为 0，
        // 无需用比力方向校正姿态（原 3D 版的限速/静止校正不再适用）。
        (void)ax; (void)ay; (void)az;
    }

    // -------------------------------------------------------------------------
    // M2 轮速
    // -------------------------------------------------------------------------
    void update_wheel(double vx_w, double vy_w) {
        if (calibrating) return;
        _cur_delay = 0.0;
        double R = R_wheel_nom;
        if (wheel_scale_on_) {
            vx_w *= sw_;
            vy_w *= sw_;
            // 尺度本身不确定 → 等效量测噪声随速度平方增长（标准做法）。
            // 没有这一项，收敛前的偏置轮速会被当成"高精度"直接硬拉状态。
            R += sw_var_ * (vx_w * vx_w + vy_w * vy_w);
        }
        double lg = 0;
        _vel2(vx_w, vy_w, x_[IVX], x_[IVY], R,
              &vb_a_wheel, &vb_b_wheel, gate_floor_, &lg);
        (void)lg;
    }

    // M3 ZUPT（仍然需要"确认静止"才调用：IMM 版才完全去掉这个开关）
    void update_zupt() {
        if (calibrating || !confirmed_still_) return;
        _cur_delay = 0.0;
        double lg = 0;
        if (_vel2(0.0, 0.0, x_[IVX], x_[IVY], zupt_sigma * zupt_sigma,
                  nullptr, nullptr, 0.0, &lg, /*no_vb=*/true) > 0.0)
            zupt_count_++;
    }

    // -------------------------------------------------------------------------
    // M4 视觉速度（OOSM 延迟补偿）
    // -------------------------------------------------------------------------
    void update_vision_delayed(double vx_w, double vy_w, double delay) {
        if (calibrating || !enable_vision_ || hist_n_ <= 0) return;
        if (auto_delay_) {
            _updateDelayPosterior(vx_w, vy_w);
            delay = dl_est_;                  // 后验均值，天然在网格间插值
        }
        delay = std::min(std::max(delay, 0.0), max_delay_);
        double xv[NX];
        if (!_sampleHist(t_now_ - delay, xv)) return;
        _cur_delay = delay;

        // 轮速尺度学习：用"这一帧视觉速度"与"同一时刻的轮速量值"比。
        // 用视觉而不是状态做参考，是因为状态可能已经被偏了的轮速污染过——
        // 拿它当参考等于让偏差自证（这是本模块最容易写错的地方）。
        if (wheel_scale_on_) {
            double vw = _sampleHistVw(t_now_ - delay);
            if (vw > 0.0)
                _wheelScaleUpdate(std::sqrt(vx_w * vx_w + vy_w * vy_w), vw);
        }
        // 无条件记录"收到的视觉速度"（不取决于是否被门控采用）。
        // 原地急转时视觉残差大、常被门控拒，若只记录"被采用的"，旋转判定
        // 就没有可信的速度依据，会退化成用已被污染的状态速度自证——正反馈。
        {
            double vv = std::sqrt(vx_w * vx_w + vy_w * vy_w);
            if (vision_t_meas_ < -1e8) vision_v_lp_ = vv;
            else vision_v_lp_ += 0.18 * (vv - vision_v_lp_);
            vision_t_meas_ = t_now_;
        }

        double lg = 0;
        double w = _vel2(vx_w, vy_w, xv[IVX], xv[IVY], R_vision_nom,
                         &vb_a_vis, &vb_b_vis, gate_floor_, &lg);
        if (w > 0.0) {
            vision_used_++;
            vision_t_last_ = t_now_;
            vision_slow_ = (std::sqrt(vx_w * vx_w + vy_w * vy_w) < vision_still_v);
        }
        last_vision_loglike_ = lg;
    }

    // M5 视觉 yaw
    void update_yaw_delayed(double yaw_w, double delay) {
        if (calibrating || !enable_vision_ || hist_n_ <= 0) return;
        delay = std::min(std::max(delay, 0.0), max_delay_);
        double xv[NX];
        if (!_sampleHist(t_now_ - delay, xv)) return;

        // VB：yaw 是 1 维，同样走 alpha/beta 递推
        double R = R_yaw_nom;
        if (vb_on_) {
            vb_a_yaw = vb_rho * (vb_a_yaw - 1.0) + 1.0;
            vb_b_yaw = vb_rho * vb_b_yaw;
            R = R_yaw_nom * _vbScale(vb_a_yaw, vb_b_yaw);
        }
        double inn = bWrapPi(yaw_w - xv[IYAW]);
        double S = P_[IYAW * NX + IYAW] + R;
        if (S < 1e-12) return;

        double w = 1.0;
        if (gate_mode_ != 0) {
            double d2 = inn * inn / S;
            if (gate_mode_ == 1) {
                if (d2 > gate_chi2_) { yaw_reject_++; return; }
            } else {
                double log_in  = -0.5 * d2 - 0.5 * std::log(2.0 * B_PI * S);
                double log_out = std::log(pi_out_) - std::log(V_out_);
                w = 1.0 / (1.0 + std::exp(std::min(50.0, log_out - log_in)));
            }
        }
        if (w < 0.02) { yaw_reject_++; return; }

        double K[NX];
        double dx[NX];
        for (int i = 0; i < NX; i++) K[i] = P_[i * NX + IYAW] / S;
        for (int i = 0; i < NX; i++) { dx[i] = w * K[i] * inn; x_[i] += dx[i]; }
        _applyCorrectionBack(dx, t_now_ - delay);

        double newP[NX * NX];
        for (int i = 0; i < NX; i++)
            for (int j = 0; j < NX; j++)
                newP[i * NX + j] = P_[i * NX + j] - w * K[i] * P_[IYAW * NX + j];
        _symmetrize(newP);
        for (int i = 0; i < NX * NX; i++) P_[i] = newP[i];

        if (vb_on_) {
            double e = inn - w * K[IYAW] * inn;
            vb_b_yaw += 0.5 * (e * e + P_[IYAW * NX + IYAW]) / R_yaw_nom;
            vb_a_yaw += 0.5;
        }
        yaw_used_++;
    }

    // ---- 输出 ----
    double getVx() const { return x_[IVX]; }
    double getVy() const { return x_[IVY]; }
    double getYaw() const { return x_[IYAW]; }
    double getRoll() const { return 0.0; }    // 平面模型：无 roll 状态
    double getPitch() const { return 0.0; }   // 平面模型：无 pitch 状态
    double getBiasX() const { return x_[IBX]; }
    double getGyroBiasZ() const { return x_[IBGZ]; }
    bool isCalibrated() const { return !calibrating; }
    bool isCalibrating() const { return calibrating; }
    bool isStationary() const { return stationary_; }
    bool hasStillConfirm() const { return confirmed_still_; }
    double timeNow() const { return t_now_; }

    // VB 学到的等效噪声（可以直接读出来看"它认定了多大的噪声"）
    double vbWheelSigma() const { return std::sqrt(R_wheel_nom * _vbScaleC(vb_a_wheel, vb_b_wheel)); }
    double vbVisionSigma() const { return std::sqrt(R_vision_nom * _vbScaleC(vb_a_vis, vb_b_vis)); }
    double vbYawSigma() const { return std::sqrt(R_yaw_nom * _vbScaleC(vb_a_yaw, vb_b_yaw)); }

    // ---- 统计 ----
    long visionUsed() const { return vision_used_; }
    long softRejects() const { return soft_reject_count_; }
    long hardRejects() const { return upd_hard_; }
    long visionRejects() const { return soft_reject_count_ + upd_hard_; }  // 兼容 EKF 版接口
    long cholFails() const { return chol_fail_; }
    long zuptCount() const { return zupt_count_; }
    double lastVisionLogLike() const { return last_vision_loglike_; }
    double lastWeight() const { return last_w_; }
    double covVx() const { return P_[IVX * NX + IVX]; }
    double covVy() const { return P_[IVY * NX + IVY]; }

    // ---- 配置 ----
    void setCalibTime(double t) { calib_time = t; }
    void setAttMode(int m) { att_mode = m; }
    void enableVision(bool on) { enable_vision_ = on; }
    void setVisionNoise(double s) { R_vision_nom = s * s; }
    void setWheelNoise(double s) { R_wheel_nom = s * s; }
    void setYawNoise(double s) { R_yaw_nom = s * s; }
    void setVisionYawNoise(double s) { R_yaw_nom = s * s; }   // 与 EKF 版同名的兼容别名
    void setVisionMaxDelay(double s) { max_delay_ = s; }
    // 在线延迟估计：开启后 update_vision_delayed 的 delay 参数被忽略
    void setVisionAutoDelay(bool on) { auto_delay_ = on; }
    void setDelayGrid(double dmax, int /*保留*/) {
        double step = dmax / (NDL - 1);
        for (int i = 0; i < NDL; i++) dl_grid_[i] = step * i;
        dl_est_ = std::min(dl_est_, dmax);
    }
    void setDelayForget(double gamma) { delay_ll_gamma_ = std::min(0.9999, std::max(0.0, gamma)); }
    void setDelayShadowMaxDev(double d) { delay_shadow_max_dev_ = std::max(0.05, d); }
    double estimatedDelay() const { return dl_est_; }
    // 诊断用：影子轨迹（纯 IMU 积分速度）当前值与时间戳
    void shadowVel(double* vx, double* vy) const { *vx = vxi_; *vy = vyi_; }
    double shadowTime() const { return iv_n_ > 0 ? iv_[iv_head_].t : -1.0; }
    double stateTime() const { return t_now_; }
    double delayConfidence() const { return dl_pmax_; }
    double delayMap() const { return dl_pmap_; }
    int delayGridCount() const { return NDL; }
    double delayGridAt(int i) const { return (i >= 0 && i < NDL) ? dl_grid_[i] : -1.0; }
    double delayProbAt(int i) const { return (i >= 0 && i < NDL) ? dl_p_[i] : 0.0; }
    double delayLlAt(int i) const { return (i >= 0 && i < NDL) ? dl_ll_[i] : 0.0; }
    void setVisionStillThresh(double v) { vision_still_v = v; }

    // --- 原地急转 ---
    void enableSpin(bool on) { spin_on = on; }
    void setSpinParams(double w_min, double v_max, double sigma) {
        spin_w_min = std::max(0.2, w_min);
        spin_v_max = std::max(0.05, v_max);
        spin_sigma = std::max(0.02, sigma);
    }
    bool isSpinning() const { return spinning_; }
    long spinUpdates() const { return spin_used_; }
    void setWheelSpeed(double vmag, bool valid) { wheel_v_ = vmag; wheel_valid_ = valid; }
    // 在线轮速尺度：开关 / 读数（s=1 表示轮速可信）
    void enableWheelScale(bool on) { wheel_scale_on_ = on; }
    double wheelScale() const { return sw_; }
    double wheelScaleVar() const { return sw_var_; }
    long   wheelScaleFrames() const { return sw_n_; }
    void   setWheelScaleParams(double sig, double pi, double eps) {
        sw_sig_ = sig; sw_pi_ = pi; sw_eps_ = eps;
    }
    void enableVB(bool on) { vb_on_ = on; }
    void setVBParams(double rho, int iter) { vb_rho = rho; vb_iter = std::max(1, iter); }
    void setGateMode(int m) { gate_mode_ = m; }
    void setGateChi2(double c) { gate_chi2_ = c; }
    void setGateOutlierPrior(double pi0, double Vout) { pi_out_ = pi0; V_out_ = Vout; }
    void setStillParams(double dv, double dw, double hold) { still_dv = dv; still_dw = dw; still_hold = hold; }
    void setProcessNoiseVel(double q) { q_psd_[IVX] = q_psd_[IVY] = q; }
    // 机动自适应 Q：q_v *= (1 + k*|a_body|^2)，上限 q_vel_mul_max_
    void setMotionAdaptiveQ(double k, double mul_max = 25.0) {
        q_vel_adapt_ = k; q_vel_mul_max_ = mul_max;
    }
    double motionAdaptiveQ() const { return q_vel_adapt_; }

    // ---- 供 IMM 使用 ----
    void getState(double* xs, double* P) const {
        for (int i = 0; i < NX; i++) xs[i] = x_[i];
        for (int i = 0; i < NX * NX; i++) P[i] = P_[i];
    }
    void setState(const double* xs, const double* P) {
        for (int i = 0; i < NX; i++) x_[i] = xs[i];
        for (int i = 0; i < NX * NX; i++) P_[i] = P[i];
    }
    void resetHistory() { hist_n_ = 0; hist_head_ = 0; }
    void setTime(double t) { t_now_ = t; }
    double lastLogLike() const { return last_vel_loglike_; }

private:
    static const int NHIST = 128;

    double x_[NX];
    double P_[NX * NX];
    double q_psd_[NX];
    double q_vel_adapt_, q_vel_mul_max_;

    // UT 权重
    double alpha_ut, beta_ut, kappa_ut, lambda_;
    double wm_[NS], wc_[NS];
    void _updateWeights() {
        lambda_ = alpha_ut * alpha_ut * (NX + kappa_ut) - NX;
        double d = (double)NX + lambda_;
        wm_[0] = lambda_ / d;
        wc_[0] = lambda_ / d + (1.0 - alpha_ut * alpha_ut + beta_ut);
        for (int i = 1; i < NS; i++) wm_[i] = wc_[i] = 0.5 / d;
    }

    double r0, k_mot, att_max_rate, last_dt_, a_motion;
    double R_wheel_nom, R_vision_nom, R_yaw_nom, zupt_sigma;

    bool vb_on_;
    double vb_rho;
    int vb_iter;
    double vb_a_wheel, vb_b_wheel;
    double vb_a_vis, vb_b_vis;
    double vb_a_yaw, vb_b_yaw;
    double vb_min_scale, vb_max_scale;

    int gate_mode_;
    double pi_out_, V_out_, gate_chi2_, gate_floor_;
    int reanchor_after_, consec_soft_;
    double reanchor_Rmul_, last_w_;
    double outlier_ema_;
    long soft_reject_count_;

    double still_lpf_hz, still_dv, still_dw, still_hold;
    double still_t_, fn_lp_, wn_lp_;
    bool   spin_on;
    double spin_w_min, spin_dv, spin_v_max, spin_hold, spin_sigma, spin_q_mul;
    double spin_alpha_min, spin_alpha_lpf_hz;
    double wn_prev_, alpha_lp_;
    bool stationary_, confirmed_still_;
    double wheel_v_; bool wheel_valid_;
    double zupt_wheel_v;
    bool vision_slow_; double vision_still_v; double vision_t_last_;
    double vision_t_meas_, vision_v_lp_;      // 收到即记录（不受门控影响）
    bool   spinning_; double spin_t_;
    double vb_a_spin, vb_b_spin;
    long   spin_used_;

    double calib_time, calib_t, sx, sy, sz, sN, sgx, sgy, sgz;
    bool calibrating;

    double t_now_;
    bool enable_vision_;
    double max_delay_;

    struct Snap { double t; double x[NX]; double vw; };
    Snap hist_[NHIST];
    int hist_n_, hist_head_;

    // 影子轨迹（纯 IMU 积分速度），只供延迟估计使用
    static const int NIV = 192;               // ~2.5 s @75Hz
    struct IvSnap { double t, vx, vy; };
    IvSnap iv_[NIV];
    int iv_n_ = 0, iv_head_ = 0;
    double vxi_ = 0.0, vyi_ = 0.0;

    long chol_fail_, vision_used_, zupt_count_, upd_ok_, upd_soft_, upd_hard_;
    long yaw_used_ = 0, yaw_reject_ = 0;
    double last_vision_loglike_ = 0.0, last_vel_loglike_ = 0.0;

    // ---- 在线视觉延迟估计（多假设后验）----
    // 工程动机：视觉端到端延迟取决于图像采集、打包、无线传输、解码、队列，
    // 实测每次换相机/换网络都会变，人工填 DelayMs 填错就直接崩（填 0 时
    // 实测 26 cm/s）。这里把延迟当成一个离散随机变量在线估计：对每个候选
    // 延迟网格点算"若延迟是 d_k，则此刻到达的量测应对应历史 x(t-d_k)"，
    // 用残差似然累积后验，用后验均值作为连续插值的延迟。
    // 为什么可行而不会像软门控那样自毁：延迟估计不动 P、不动门控阈值，
    // 它只决定"回看多远"，不改变量测被接受的概率。
    static const int NDL = 14;                // 0,15,...,195 ms（步长 15 ms）
    double dl_grid_[NDL];
    double dl_ll_[NDL];                       // 累积对数似然（已减最大值，防数值发散）
    double dl_p_[NDL];                        // 归一化后验
    double dl_est_ = 0.0;                     // 后验均值（连续）
    double dl_pmax_ = 0.0;                    // 最大后验概率（置信度，1.0=完全确定）
    double dl_pmap_ = 0.0;                    // 最大后验概率对应的网格延迟
    long   dl_frames_ = 0;
    bool   auto_delay_ = false;
    double delay_ll_gamma_ = 0.995;           // 每帧遗忘（半衰期随 gamma 变）
    double delay_ll_clip_ = 3.0;              // 单帧对数似然贡献下限（防一次锁死）
    double delay_shadow_max_dev_ = 0.35;      // 影子/状态偏差上限（m/s），超过则停更

    // ---- 在线轮速尺度（v_true = s · v_wheel）----
    static const int NSW = 41;                // 0.80 ... 1.20，步长 0.01
    double sw_grid_[NSW], sw_p_[NSW];
    double sw_ = 1.0, sw_var_ = 0.01;
    double sw_sig_, sw_pi_, sw_vout_, sw_vmin_, sw_eps_;
    long   sw_n_ = 0, sw_skip_ = 0;
    bool   wheel_scale_on_ = true;

    // ---------------------------------------------------------------- 工具
    static void _matMul(const double* A, const double* B, double* C, int ra, int ca, int cb) {
        for (int i = 0; i < ra; i++)
            for (int j = 0; j < cb; j++) {
                double s = 0;
                for (int k = 0; k < ca; k++) s += A[i * ca + k] * B[k * cb + j];
                C[i * cb + j] = s;
            }
    }
    static void _matT(const double* A, double* At, int r, int c) {
        for (int i = 0; i < r; i++)
            for (int j = 0; j < c; j++) At[j * r + i] = A[i * c + j];
    }
    void _symmetrize(const double* M) {
        for (int i = 0; i < NX; i++)
            for (int j = i; j < NX; j++) {
                double v = 0.5 * (M[i * NX + j] + M[j * NX + i]);
                P_[i * NX + j] = v;
                P_[j * NX + i] = v;
            }
    }
    void _applyP(const double* KH) {
        double newP[NX * NX];
        for (int i = 0; i < NX; i++)
            for (int j = 0; j < NX; j++) {
                double s = 0;
                for (int k = 0; k < NX; k++)
                    s += ((i == k ? 1.0 : 0.0) - KH[i * NX + k]) * P_[k * NX + j];
                newP[i * NX + j] = s;
            }
        _symmetrize(newP);
    }

    double _vbScale(double a, double b) const {
        if (a <= 1.001) return 1.0;
        double s = b / (a - 1.0);
        return std::min(vb_max_scale, std::max(vb_min_scale, s));
    }
    double _vbScaleC(double a, double b) const {
        if (a <= 1.001) return 1.0;
        return std::min(vb_max_scale, std::max(vb_min_scale, b / (a - 1.0)));
    }

    void _pushHist() {
        hist_head_ = (hist_head_ + 1) % NHIST;
        hist_[hist_head_].t = t_now_;
        for (int i = 0; i < NX; i++) hist_[hist_head_].x[i] = x_[i];
        // 轮速量值随快照一起存：视觉帧带 97 ms 延迟到达，要跟"同一时刻的轮速"
        // 比较才能算尺度，否则加速段会凭空学出偏差。
        hist_[hist_head_].vw = wheel_valid_ ? wheel_v_ : -1.0;
        if (hist_n_ < NHIST) hist_n_++;
    }

    // 取 t 时刻的轮速量值（无效返回 -1）
    double _sampleHistVw(double t) const {
        if (hist_n_ <= 0) return -1.0;
        int i_new = hist_head_;
        int i_old = (hist_head_ - (hist_n_ - 1) + NHIST * 2) % NHIST;
        if (t >= hist_[i_new].t) return hist_[i_new].vw;
        if (t < hist_[i_old].t) return hist_[i_old].vw;
        int idx = i_new;
        for (int k = 0; k < hist_n_ - 1; k++) {
            int prev = (idx - 1 + NHIST) % NHIST;
            if (hist_[prev].t <= t) {
                double a = hist_[prev].vw, b = hist_[idx].vw;
                if (a < 0.0 || b < 0.0) return -1.0;
                double t0 = hist_[prev].t, t1 = hist_[idx].t;
                double w = (t1 > t0) ? (t - t0) / (t1 - t0) : 0.0;
                return (1.0 - w) * a + w * b;
            }
            idx = prev;
        }
        return hist_[i_old].vw;
    }
    bool _sampleHist(double t, double* out) const {
        if (hist_n_ <= 0) return false;
        int i_new = hist_head_;
        int i_old = (hist_head_ - (hist_n_ - 1) + NHIST * 2) % NHIST;
        if (t >= hist_[i_new].t) {
            for (int i = 0; i < NX; i++) out[i] = hist_[i_new].x[i];
            return true;
        }
        if (t < hist_[i_old].t) return false;
        int idx = i_new;
        for (int k = 0; k < hist_n_ - 1; k++) {
            int prev = (idx - 1 + NHIST) % NHIST;
            if (hist_[prev].t <= t) {
                double t0 = hist_[prev].t, t1 = hist_[idx].t;
                double w = (t1 > t0) ? (t - t0) / (t1 - t0) : 0.0;
                for (int i = 0; i < NX; i++) {
                    out[i] = (1.0 - w) * hist_[prev].x[i] + w * hist_[idx].x[i];
                }
                out[IYAW] = hist_[prev].x[IYAW]
                          + w * bWrapPi(hist_[idx].x[IYAW] - hist_[prev].x[IYAW]);
                return true;
            }
            idx = prev;
        }
        for (int i = 0; i < NX; i++) out[i] = hist_[i_old].x[i];
        return true;
    }
    // ---- 多假设延迟后验 ----
    // 对每个候选延迟 d_k：取历史快照 x(t-d_k)，残差 r_k = z - H x(t-d_k)。
    // 若延迟估计正确，r_k 的方差应等于 P_vv + R（量测噪声 + 该时刻状态不确定性）；
    // 若延迟估计错误，r_k 额外含"这段时间速度真实变化"这一项，方差显著更大。
    // 因此对数似然 -0.5*(r' S^-1 r) 就能把正确延迟挑出来，不需要注入任何激励。
    // 累积时每帧减去当帧最大值（等价于归一化），再乘遗忘因子，避免长时间后
    // 早期的一次坏估计把后验永久锁死。
    void _updateDelayPosterior(double z0, double z1) {
        if (hist_n_ < 3) return;

        double R = R_vision_nom;
        if (vb_on_) R *= _vbScale(vb_a_vis, vb_b_vis);
        R += gate_floor_ * gate_floor_;
        double sv0 = P_[IVX * NX + IVX] + R;
        double sv1 = P_[IVY * NX + IVY] + R;
        if (sv0 < 1e-9 || sv1 < 1e-9) return;

        // 参考轨迹用影子轨迹（纯 IMU 积分），不用状态历史：
        // 状态历史被 _applyCorrectionBack 改写过，会造成"选中即最优"的
        // 正反馈坍缩（实测真实 97 ms 被锁死在 135 ms）。影子轨迹不受修正影响。
        //
        // 注意：绝不能对残差"去公共模"（减去各候选均值）。
        //   r(d) = z - s(t-d) ≈ (z - s(t)) + a*d，其中 a 是当前机体加速度。
        //   减去均值后 r-mean ≈ a*(d - d_mid)，平方项顶点恒在网格中点，
        //   于是无论真实延迟多少都估成 ~97 ms（网格中点），且 LL 曲面严格对称。
        //   实测三个真实延迟 50/97/150 ms 全部给出 97 ms，正是这个错误造成的。
        //   "影子轨迹有常值漂移"的顾虑也不成立：常值对所有候选是同一加法，不改变排序。
        // 影子轨迹与状态之间的低频偏差（常数项）先去掉了再算残差。
        // 它与候选延迟无关，纯加法常数，不改变各候选的排序，但能把 d² 拉回
        // 正常量级——否则影子一旦有 0.5~1 m/s 的整体偏移（例如开机时车已经在动、
        // 标定前提被违反），d² 会大到让似然完全由偏移主导，后验乱跳（实测在
        // 集成自测里估出 15 ms 而真值 70 ms，RMS 反而比填 0 更差）。
        // 注意这与"减去各候选的均值"完全不同：那是跨候选中心化，会把
        // r(d)=c+a*d 变成 a*(d-d_mid)，顶点恒在网格中点（实测把 50/97/150
        // 全估成 97 ms）。这里减的是同一个常数，不碰候选间的相对关系。
        const double offx = x_[IVX] - vxi_;
        const double offy = x_[IVY] - vyi_;

        // 影子健康度：纯 IMU 积分没有绝对参考，一旦零偏标定错误（典型原因：
        // 开机没静置就已在运动，标定把真实加速度当成零偏），它会持续漂移，
        // 此时任何延迟估计都是错的。判据：影子与状态的低频偏差超过阈值即停更，
        // 保持上一次估计值（通常已收敛）。这是"宁可不用，不要用错"。
        if (std::sqrt(offx * offx + offy * offy) > delay_shadow_max_dev_) return;

        double ll[NDL];
        double lmax = -1e300, lmin = 1e300;
        int nok = 0;
        for (int k = 0; k < NDL; k++) {
            double vx = 0.0, vy = 0.0;
            if (!_sampleImu(t_now_ - dl_grid_[k], &vx, &vy)) { ll[k] = -1e300; continue; }
            double y0 = z0 - (vx + offx), y1 = z1 - (vy + offy);
            ll[k] = -0.5 * (y0 * y0 / sv0 + y1 * y1 / sv1);
            if (ll[k] > lmax) lmax = ll[k];
            if (ll[k] < lmin) lmin = ll[k];
            nok++;
        }
        if (nok < 3) return;
        // 无信息帧（匀速/静止，各候选残差几乎相同）不更新后验，
        // 否则噪声会把它推向网格中点。
        if (lmax - lmin < 0.5) return;
        if (lmax <= -1e299) return;

        for (int k = 0; k < NDL; k++) {
            if (ll[k] <= -1e299) { dl_p_[k] = 0.0; continue; }
            // 单帧贡献下裁到 -delay_ll_clip_：不裁剪时一帧残差差 40 就产生
            // e^-40 的 log-odds，后验立刻坍缩且永久锁死，之后延迟真变了也跟不上。
            double d = ll[k] - lmax;
            if (d < -delay_ll_clip_) d = -delay_ll_clip_;
            dl_ll_[k] = delay_ll_gamma_ * dl_ll_[k] + d;
        }

        double m = dl_ll_[0];
        for (int k = 1; k < NDL; k++) m = std::max(m, dl_ll_[k]);
        double sum = 0.0, mean = 0.0, pmax = 0.0;
        int kmax = 0;
        for (int k = 0; k < NDL; k++) {
            double p = std::exp(std::min(60.0, dl_ll_[k] - m));
            dl_p_[k] = p; sum += p;
            if (p > pmax) { pmax = p; kmax = k; }
        }
        if (sum <= 0.0) return;
        for (int k = 0; k < NDL; k++) {
            dl_p_[k] /= sum;
            mean += dl_p_[k] * dl_grid_[k];
        }
        // 后验均值在边界外时不外推（避免估计跑到网格外）
        mean = std::min(std::max(mean, dl_grid_[0]), dl_grid_[NDL - 1]);
        dl_est_ = mean;
        dl_pmax_ = pmax / sum;
        dl_pmap_ = dl_grid_[kmax];
        dl_frames_++;
    }

    // ---- 轮速尺度：离散贝叶斯后验 ----
    // 似然用 inlier/outlier 混合：
    //   p(v_vis | s_k) = (1-π)·N(v_vis; s_k·v_wheel, σ) + π·U(0, v_out)
    // outlier 分量对 s 是常数，所以"打滑帧"只在归一化时摊薄后验、不改变它的
    // 形状——这就是它比"残差超阈值就丢"强的地方：打滑不需要被识别出来，
    // 它天然不投票。
    //
    // 数值实现两点（都为了省 μs，75Hz 主循环里 41 点 × log/exp 太贵）：
    //   1) 在概率域递推，不在对数域：省掉 41 次 log，只剩 41 次 exp；
    //   2) 归一化因子 1/(σ√2π) 与 π/V 都是与 k 无关的常数，直接折算进系数。
    // 遗忘用"向均匀分布混合"实现（p ← (1-ε)p + ε/N），比 pow(logp, γ) 便宜，
    // 且天然给出一个下界，不会像对数域那样把某些格子压成 0 后永不复活。
    void _wheelScaleUpdate(double v_vis, double vw) {
        if (vw < sw_vmin_ || v_vis < sw_vmin_) return;
        // 可解释性闸门（很关键）：网格已经声明"尺度只可能在 0.8~1.2"，
        // 那么 |v_vis/vw| 落在网格之外时，这一帧按定义就不是尺度问题（是打滑/
        // 卡轮/轮子空转），必须整帧丢弃。
        // 只靠似然里的 outlier 混合是不够的：混合项虽然对 s 平坦，但高斯尾巴
        // 在"最靠近解释打滑值的那个格点"上还是略高一点点，100 帧滑 1.5 秒
        // 足以把 s 从 1.00 拽到 0.82（实测），退出打滑后 s 要好几秒才回得来，
        // 这期间轮速全部被错误缩放——比不做尺度估计还差。
        double ratio = v_vis / vw;
        if (ratio < sw_grid_[0] - 0.03 || ratio > sw_grid_[NSW - 1] + 0.03) {
            sw_skip_++;
            return;
        }
        const double inv2s2 = 1.0 / (2.0 * sw_sig_ * sw_sig_);
        const double c_out = sw_pi_ * (sw_sig_ * 2.5066282746) / sw_vout_;
        double sum = 0.0;
        for (int k = 0; k < NSW; k++) {
            double e = v_vis - sw_grid_[k] * vw;
            double L = (1.0 - sw_pi_) * std::exp(-e * e * inv2s2) + c_out;
            sw_p_[k] = sw_p_[k] * L;
            sum += sw_p_[k];
        }
        if (sum < 1e-300) return;
        double mean = 0.0, var = 0.0;
        for (int k = 0; k < NSW; k++) {
            sw_p_[k] /= sum;
            sw_p_[k] = (1.0 - sw_eps_) * sw_p_[k] + sw_eps_ / NSW;
            mean += sw_p_[k] * sw_grid_[k];
        }
        for (int k = 0; k < NSW; k++) {
            double d = sw_grid_[k] - mean;
            var += sw_p_[k] * d * d;
        }
        sw_ = std::min(sw_grid_[NSW - 1], std::max(sw_grid_[0], mean));
        sw_var_ = std::min(0.10 * 0.10, std::max(1e-6, var));   // 夹住：突变不让它发散
        sw_n_++;
    }

    void _pushImu(double t, double vx, double vy) {
        iv_head_ = (iv_head_ + 1) % NIV;
        iv_[iv_head_].t = t; iv_[iv_head_].vx = vx; iv_[iv_head_].vy = vy;
        if (iv_n_ < NIV) iv_n_++;
    }
    // 双线性时间插值（与 _sampleHist 同风格，但数据源是影子轨迹）
    bool _sampleImu(double t, double* vx, double* vy) const {
        if (iv_n_ <= 0) return false;
        int i_new = iv_head_;
        int i_old = (iv_head_ - (iv_n_ - 1) + NIV * 2) % NIV;
        if (t >= iv_[i_new].t) { *vx = iv_[i_new].vx; *vy = iv_[i_new].vy; return true; }
        if (t < iv_[i_old].t) return false;
        int idx = i_new;
        for (int k = 0; k < iv_n_ - 1; k++) {
            int prev = (idx - 1 + NIV) % NIV;
            if (iv_[prev].t <= t) {
                double t0 = iv_[prev].t, t1 = iv_[idx].t;
                double w = (t1 > t0) ? (t - t0) / (t1 - t0) : 0.0;
                *vx = (1.0 - w) * iv_[prev].vx + w * iv_[idx].vx;
                *vy = (1.0 - w) * iv_[prev].vy + w * iv_[idx].vy;
                return true;
            }
            idx = prev;
        }
        *vx = iv_[i_old].vx; *vy = iv_[i_old].vy;
        return true;
    }

    // -------------------------------------------------------------------------
    // 原地急转的零速软约束
    // -------------------------------------------------------------------------
    // 与 ZUPT 的区别：
    //   ZUPT   sigma=0.02 m/s，用于"确认静止"，很硬；
    //   这里   sigma=0.15 m/s，四轮差速原地转时中心仍可能有几厘米/秒的滑移，
    //          过硬会把真实的小位移压掉，反而在退出旋转时产生跳变。
    // 不过门控、不走 VB：它不是"可能出错的外部量测"，而是物理约束。
    void _applySpinZero() {
        double lg = 0.0;
        if (_vel2(0.0, 0.0, x_[IVX], x_[IVY], spin_sigma * spin_sigma,
                  &vb_a_spin, &vb_b_spin, 0.0, &lg, /*no_vb=*/true,
                  /*no_gate=*/true) > 0.0)
            spin_used_++;
    }

    void _applyCorrectionBack(const double* dx, double t_v) {
        int idx = hist_head_;
        for (int k = 0; k < hist_n_; k++) {
            if (hist_[idx].t < t_v) break;
            for (int i = 0; i < NX; i++) hist_[idx].x[i] += dx[i];
            idx = (idx - 1 + NHIST) % NHIST;
        }
    }

    // ---------------------------------------------------------------- 核心更新
    // 2 维速度量测（轮速 / 视觉 / ZUPT 共用）
    //   vxref/vyref：算残差用的状态（延迟补偿时是历史快照）
    //   返回软权重 w（0=完全拒绝）；logp_out 回传混合对数似然（IMM 用）
    double _vel2(double z0, double z1, double vxref, double vyref,
                 double Rnom, double* pa, double* pb, double floor_sig,
                 double* logp_out, bool no_vb = false, bool no_gate = false) {
        // --- VB 先验遗忘 ---
        double Rscale = 1.0;
        if (vb_on_ && !no_vb) {
            *pa = vb_rho * (*pa - 1.0) + 1.0;
            *pb = vb_rho * (*pb);
            Rscale = _vbScale(*pa, *pb);
        }
        double R = Rnom * Rscale + floor_sig * floor_sig;

        double Pvv[4] = {P_[IVX * NX + IVX], P_[IVX * NX + IVY],
                         P_[IVY * NX + IVX], P_[IVY * NX + IVY]};
        double S[4] = {Pvv[0] + R, Pvv[1], Pvv[2], Pvv[3] + R};
        double Sinv[4];
        if (!bInv2(S, Sinv)) return 0.0;

        double y0 = z0 - vxref, y1 = z1 - vyref;
        double d2 = y0 * (Sinv[0] * y0 + Sinv[1] * y1)
                  + y1 * (Sinv[2] * y0 + Sinv[3] * y1);

        // --- 鲁棒权重 ---
        double w = 1.0;
        double log_in = -0.5 * d2 - 0.5 * std::log(std::max(1e-18, S[0] * S[3] - S[1] * S[2]))
                        - std::log(2.0 * B_PI);
        // 离群先验在线学习：pi 不再写死，用指数滑动估计"最近离群率"。
        // 依据：打滑/串色这类污染是成段出现的，不是独立同分布的。写死 pi=0.05 时，
        // 慢速打滑的残差相对噪声不够大，软权重会给 0.3~0.5 的部分信任，把虚高
        // 速度一点点吃进状态（实测 4.5 cm/s）。学出 pi 后持续离群会自动收紧。
        double pi_eff = std::min(0.45, std::max(0.005, 1.5 * outlier_ema_));
        double log_out = std::log(pi_eff) - std::log(V_out_);
        double log_mix = bLogAddExp(log_in, log_out);
        if (no_gate) {
            // 内部物理约束（例如原地转的零速），不是外部量测，不做离群判定：
            // 它不可能"错"，只是方差大小的问题。
        } else if (gate_mode_ == 2) {
            // 实用软门控：门内全信，门外指数衰减（连续、无跳变，但不给离群值留余地）
            //
            // 为什么不用"纯贝叶斯 inlier 概率"（gate_mode==3 保留了那个版本作对照）：
            //   纯贝叶斯的 w = p_in/(p_in+p_out)，其中 p_in 的方差是 S = P + R。
            //   持续离群期间状态不更新，P 因 Q 持续增长 → S 变大 → d2 变小 →
            //   w 反而回升 → 打滑量测又被吃进去 → 这是正反馈。
            //   实测：纯贝叶斯版在高速段打滑（t=15~16s）RMS 33 cm/s，比硬门控差 13 倍。
            //   根因是"打滑是系统性偏差，不是噪声"，贝叶斯似然无法区分两者——
            //   要真正解决得把偏差建成状态（IMM 的打滑模型），代价大且当前不需要。
            if (d2 <= gate_chi2_) w = 1.0;
            else w = std::exp(-(d2 - gate_chi2_) / gate_chi2_);
        } else if (gate_mode_ == 3) {
            w = std::exp(log_in - log_mix);
        } else if (gate_mode_ == 1) {
            if (d2 > gate_chi2_) w = 0.0;
        }
        if (!no_gate) outlier_ema_ += 0.05 * ((1.0 - w) - outlier_ema_);
        if (logp_out) *logp_out = log_mix;
        last_vel_loglike_ = log_mix;
        last_w_ = w;

        if (w < 0.02) {                     // 等价拒绝
            soft_reject_count_++;
            consec_soft_++;
            // 硬门控才做"斜坡重锚"：它是一刀切，拒久了可能真死锁。
            // 软门控不需要重锚——w 很小但非 0，且 P 会因 Q 持续增长使 S 变大、
            // d2 变小、w 自行回升，本身就有自愈能力。强行重锚反而把离群值灌进状态
            //（实测轮速打滑 1.6x 时，重锚使 RMS 从 2.1 恶化到 4.5 cm/s）。
            if (gate_mode_ == 1 && consec_soft_ >= reanchor_after_) {
                consec_soft_ = 0;
                double Rg = Rnom * reanchor_Rmul_ + floor_sig * floor_sig;
                _vel2_apply(z0, z1, vxref, vyref, Rg, 1.0, -1.0);
                upd_soft_++;
                return 1.0;
            }
            upd_hard_++;
            return 0.0;
        }
        consec_soft_ = 0;
        _vel2_apply(z0, z1, vxref, vyref, R, w, d2);

        // --- VB 后验：beta += 0.5*E[(y-Hm)'(y-Hm)]/Rnom ---
        // 注意 _last_dx0 里已经乘过软权重 w，这里不能再乘一次
        if (vb_on_ && !no_vb) {
            double ex = y0 - _last_dx0, ey = y1 - _last_dx1;
            double emp = (ex * ex + ey * ey);
            *pb += 0.5 * emp / Rnom;
            *pa += 0.5;
        }
        upd_ok_++;
        return w;
    }

    // 执行二维速度更新（w 为软权重，会缩放增益）
    void _vel2_apply(double z0, double z1, double vxref, double vyref,
                     double R, double w, double d2) {
        // d2 早期用于"软权重"内部再算一次马氏距离，现在门控已在 _vel2 里完成，
        // 这里不再需要；保留参数只为两处调用点签名一致（-1.0 表示不适用）。
        (void)d2;
        double S[4] = {P_[IVX * NX + IVX] + R, P_[IVX * NX + IVY],
                       P_[IVY * NX + IVX], P_[IVY * NX + IVY] + R};
        double Sinv[4];
        if (!bInv2(S, Sinv)) return;
        double y0 = z0 - vxref, y1 = z1 - vyref;

        double K[NX * 2];
        for (int i = 0; i < NX; i++) {
            double p0 = P_[i * NX + IVX], p1 = P_[i * NX + IVY];
            K[i * 2 + 0] = p0 * Sinv[0] + p1 * Sinv[2];
            K[i * 2 + 1] = p0 * Sinv[1] + p1 * Sinv[3];
        }
        double dx[NX];
        for (int i = 0; i < NX; i++)
            dx[i] = w * (K[i * 2 + 0] * y0 + K[i * 2 + 1] * y1);
        _last_dx0 = dx[IVX];
        _last_dx1 = dx[IVY];
        for (int i = 0; i < NX; i++) x_[i] += dx[i];
        _applyCorrectionBack(dx, t_now_ - _cur_delay);

        double newP[NX * NX];
        for (int i = 0; i < NX; i++)
            for (int j = 0; j < NX; j++)
                newP[i * NX + j] = P_[i * NX + j]
                    - w * (K[i * 2 + 0] * P_[IVX * NX + j] + K[i * 2 + 1] * P_[IVY * NX + j]);
        _symmetrize(newP);
        for (int i = 0; i < NX * NX; i++) P_[i] = newP[i];
    }
    double _last_dx0 = 0.0, _last_dx1 = 0.0;

public:
    // 延迟量：_vel2_apply 内部回写历史需要知道 t_v；由 update_vision_delayed 设置
    double _cur_delay = 0.0;
private:

    // ---------------------------------------------------------------- 运动学
    static void fNominal(const double* xs,
                         double ax, double ay, double az,
                         double gx, double gy, double gz, double dt,
                         int model, double* xp, double* ab = nullptr) {
        // 平面运动模型：只绕 z 轴转，仅用 gz；gx/gy 与 roll/pitch 不进模型。
        (void)gx; (void)gy;
        double vx = xs[IVX], vy = xs[IVY], yaw = xs[IYAW];
        double bx = xs[IBX], by = xs[IBY], bz = xs[IBZ];
        double wz = gz - xs[IBGZ];
        yaw += wz * dt;

        double abx = ax - bx;                 // 平面：重力固定抵在 z 轴上，水平无投影
        double aby = ay - by;
        double abz = az - bz - B_G;           // 只作记录 / 静止判据，不参与速度积分

        if (model != 2) {                     // model 2 = 原地急转：速度保持，不积分比力
            // 原地急转时加计水平分量是杆臂项（-ω²r + α×r），积分它必然得到虚假速度
            double cw = std::cos(yaw), sw = std::sin(yaw);
            vx += (cw * abx - sw * aby) * dt;
            vy += (sw * abx + cw * aby) * dt;
        }

        xp[IVX] = vx; xp[IVY] = vy; xp[IYAW] = yaw;
        xp[IBX] = bx; xp[IBY] = by; xp[IBZ] = bz;
        xp[IBGZ] = xs[IBGZ];
        if (ab) { ab[0] = abx; ab[1] = aby; ab[2] = abz; }
    }

    void _detectStill(double ax, double ay, double az,
                      double gx, double gy, double gz, double dt) {
        double fx = ax - x_[IBX], fy = ay - x_[IBY], fz = az - x_[IBZ];
        double fn = std::sqrt(fx * fx + fy * fy + fz * fz);
        (void)gx; (void)gy;
        double wn = std::fabs(gz);          // 平面模型：只有绕 z 轴转动
        double k = dt / (dt + 1.0 / (2.0 * B_PI * still_lpf_hz));
        fn_lp_ += k * (fn - fn_lp_);
        wn_lp_ += k * (wn - wn_lp_);
        bool raw = (std::fabs(fn_lp_ - B_G) < still_dv) && (wn_lp_ < still_dw);
        if (raw) still_t_ += dt; else still_t_ = 0.0;
        stationary_ = (still_t_ >= still_hold);
        // 轮速一律换算到"真实尺度"再与阈值比：轮径偏差 15% 就足以让
        // 静止判定和旋转退出判据一起失准。
        double wv_true = wheel_valid_ ? wheel_v_ * sw_ : 0.0;
        bool wheel_slow = wheel_valid_ && (wv_true < zupt_wheel_v);
        bool vision_fresh = (t_now_ - vision_t_last_) < 0.3;
        confirmed_still_ = stationary_ && (wheel_slow || (vision_slow_ && vision_fresh));

        // ---- 原地急转检测（与"静止"互斥）----
        // 典型的足球机器人动作：冲刺 -> 急刹 -> 原地转 180° -> 再冲刺。
        // 转向那 1 秒里 v_center ≈ 0，但 ω 峰值可达 5 rad/s。三个判据：
        //   1) 确实在快转（wn 大）——静止判据要求 ω 小，所以这段永远判不了静止；
        //   2) 没有大机动（水平比力小）——排除急加速/急刹；
        //   3) 速度确实小——排除"弧线行驶"（v=1.6, ω=2 时前两项也成立）。
        // 三项同时满足才进入，避免把正常转弯也冻住。
        // 速度来源优先级：视觉 > 轮速 > 状态。
        // 视觉优先的理由：轮速在打滑时会高估（原地转时四轮对转也可能读数不为 0），
        // 而视觉是绝对基准。这里用的是"收到即低通"的值（vision_v_lp_），不受
        // 门控影响——否则状态先被积大、视觉再被门控拒，就形成"越错越不信视觉"
        // 的死锁。
        bool v_small;
        if ((t_now_ - vision_t_meas_) < 0.3) {
            v_small = (vision_v_lp_ < spin_v_max);
        } else if (wheel_valid_) {
            v_small = (wv_true < spin_v_max);
        } else {
            v_small = (std::sqrt(x_[IVX] * x_[IVX] + x_[IVY] * x_[IVY]) < spin_v_max);
        }
        // 硬退出：轮速明确说明已经在跑（轮速只会高估，不会把 1 m/s 说成 0.1），
        // 就不再保持旋转模式——避免视觉延迟让"起步"被冻结 100 ms。
        if (wheel_valid_ && wv_true > 2.6 * spin_v_max) v_small = false;
        // 角加速度：旋转"启动瞬间"ω 还很小（ω²r 小），但 α×r 已经是峰值。
        // 只靠 ω 判据必然晚 30~70 ms，而这段时间恰好是杆臂切向加速度最大处
        // （实测 α≈15 rad/s²、r=7cm → 1.1 m/s²，50 ms 积出 5 cm/s，
        //  再加上低通与确认延迟，实测起始段误差冲到 15 cm）。
        // 陀螺噪声 0.01 rad/s 差分后约 0.75 rad/s²，低通后远小于阈值 6，可靠。
        double alpha = (wn - wn_prev_) / std::max(1e-6, dt);
        wn_prev_ = wn;
        double ka = dt / (dt + 1.0 / (2.0 * B_PI * spin_alpha_lpf_hz));
        alpha_lp_ += ka * (alpha - alpha_lp_);

        bool spinning_now = (wn_lp_ > spin_w_min)
                         || (std::fabs(alpha_lp_) > spin_alpha_min);
        bool spin_raw = spin_on
                     && spinning_now
                     && (std::fabs(fn_lp_ - B_G) < spin_dv)
                     && v_small;
        if (spin_raw) spin_t_ += dt; else spin_t_ = 0.0;
        spinning_ = (spin_t_ >= spin_hold);
    }

    void _calib(double ax, double ay, double az, double gx, double gy, double gz, double dt) {
        (void)gx; (void)gy;
        calib_t += dt;
        sx += ax; sy += ay; sz += az;
        sgz += gz; sN += 1.0;
        x_[IVX] = x_[IVY] = x_[IYAW] = 0.0;
        if (calib_t >= calib_time) {
            x_[IBX] = sx / sN;
            x_[IBY] = sy / sN;
            x_[IBZ] = sz / sN - B_G;
            x_[IBGZ] = sgz / sN;
            for (int i = IBX; i <= IBGZ; i++) P_[i * NX + i] = 0.01 * 0.01;
            calibrating = false;
            fn_lp_ = B_G; wn_lp_ = 0.0; still_t_ = 0.0; stationary_ = false;
            vxi_ = x_[IVX]; vyi_ = x_[IVY];   // 影子轨迹起点对齐状态
            iv_n_ = 0; iv_head_ = 0;
            _pushImu(t_now_ + dt, vxi_, vyi_);
        }
    }
};

// =============================================================================
// ImmEstimator — 交互多模型（2 模型：运动积分 / 速度保持）
//
// 为什么要 IMM 而不是调 ZUPT：
//   "静止"与"运动"不是同一个模型的两种参数，而是两个过程模型。用一个模型 +
//   阈值切换，切换点必然不连续：要么起步迟滞（阈值高），要么停车抖动（阈值低）。
//   IMM 并行跑两个滤波器，用每帧量测似然更新模型概率 mu，输出是加权混合，
//   过渡天然连续。停车时 mu_still 自动升到 ~1，起步时自动掉下来，无需阈值。
// =============================================================================
class ImmEstimator {
public:
    static const int NX = UkfEstimator::NX;

    UkfEstimator f_[2];      // 0 = 运动，1 = 速度保持
    double mu_[2];
    // 转移速率（1/s）：PI_ij ≈ T_ij*dt（连续时间马尔可夫链，按 dt 离散化）
    double rate_m2s = 1.2;   // 运动 → 静止
    double rate_s2m = 0.8;   // 静止 → 运动

    ImmEstimator() { reset(); }

    void reset() {
        f_[0].reset();
        f_[1].reset();
        f_[0].motion_model = 0;
        f_[1].motion_model = 1;
        f_[1].setProcessNoiseVel(1e-7);      // 静止模型：速度几乎不随机游走
        f_[0].setProcessNoiseVel(0.02);
        mu_[0] = 0.5; mu_[1] = 0.5;
        // 两个子滤波器共享配置
    }

    // 配置转发（对两个模型同时生效）
    void setCalibTime(double t) { f_[0].setCalibTime(t); f_[1].setCalibTime(t); }
    void setAttMode(int m) { f_[0].setAttMode(m); f_[1].setAttMode(m); }
    void enableVision(bool on) { f_[0].enableVision(on); f_[1].enableVision(on); }
    void setVisionNoise(double s) { f_[0].setVisionNoise(s); f_[1].setVisionNoise(s); }
    void setWheelNoise(double s) { f_[0].setWheelNoise(s); f_[1].setWheelNoise(s); }
    void setYawNoise(double s) { f_[0].setYawNoise(s); f_[1].setYawNoise(s); }
    void setVisionMaxDelay(double s) { f_[0].setVisionMaxDelay(s); f_[1].setVisionMaxDelay(s); }
    void setVisionStillThresh(double v) { f_[0].setVisionStillThresh(v); f_[1].setVisionStillThresh(v); }
    void setWheelSpeed(double v, bool ok) { f_[0].setWheelSpeed(v, ok); f_[1].setWheelSpeed(v, ok); }
    void enableVB(bool on) { f_[0].enableVB(on); f_[1].enableVB(on); }
    void setGateMode(int m) { f_[0].setGateMode(m); f_[1].setGateMode(m); }
    void setGateChi2(double c) { f_[0].setGateChi2(c); f_[1].setGateChi2(c); }
    void setTransition(double m2s, double s2m) { rate_m2s = m2s; rate_s2m = s2m; }

    // -------------------------------------------------------------------------
    void predict(double ax, double ay, double az, double gx, double gy, double gz, double dt) {
        if (dt <= 0) return;
        if (f_[0].isCalibrating()) {          // 标定期两模型同步，不混合
            f_[0].predict(ax, ay, az, gx, gy, gz, dt);
            f_[1].predict(ax, ay, az, gx, gy, gz, dt);
            return;
        }

        // 1) 转移概率（连续时间近似，dt 内有很小概率切换）
        double p[2][2];
        double a01 = rate_m2s * dt, a10 = rate_s2m * dt;
        a01 = std::min(a01, 0.5); a10 = std::min(a10, 0.5);
        p[0][0] = 1.0 - a01; p[0][1] = a01;
        p[1][0] = a10;       p[1][1] = 1.0 - a10;

        // 2) 混合
        double cj[2], w[2][2];
        for (int j = 0; j < 2; j++) {
            cj[j] = p[0][j] * mu_[0] + p[1][j] * mu_[1];
            if (cj[j] < 1e-12) cj[j] = 1e-12;
            for (int i = 0; i < 2; i++) w[i][j] = p[i][j] * mu_[i] / cj[j];
        }
        double xs[2][NX], Ps[2][NX * NX];
        for (int i = 0; i < 2; i++) f_[i].getState(xs[i], Ps[i]);

        // yaw 展开：把模型 1 的 yaw 平移到模型 0 附近再线性混合，避免跨 ±pi
        double dyaw1 = bWrapPi(xs[1][IYAW_IDX] - xs[0][IYAW_IDX]);
        double xsA[2][NX];
        for (int i = 0; i < 2; i++)
            for (int k = 0; k < NX; k++) xsA[i][k] = xs[i][k];
        xsA[0][IYAW_IDX] = xs[0][IYAW_IDX];
        xsA[1][IYAW_IDX] = xs[0][IYAW_IDX] + dyaw1;

        for (int j = 0; j < 2; j++) {
            double xm[NX], Pm[NX * NX];
            for (int k = 0; k < NX; k++) xm[k] = 0.0;
            for (int k = 0; k < NX * NX; k++) Pm[k] = 0.0;
            for (int k = 0; k < NX; k++)
                xm[k] = w[0][j] * xsA[0][k] + w[1][j] * xsA[1][k];

            for (int i = 0; i < 2; i++) {
                double d[NX];
                for (int k = 0; k < NX; k++) d[k] = xsA[i][k] - xm[k];
                for (int a = 0; a < NX; a++)
                    for (int b = 0; b < NX; b++)
                        Pm[a * NX + b] += w[i][j] * (Ps[i][a * NX + b] + d[a] * d[b]);
            }
            for (int a = 0; a < NX; a++)
                for (int b = 0; b < NX; b++)
                    Pm[a * NX + b] = 0.5 * (Pm[a * NX + b] + Pm[b * NX + a]);
            f_[j].setState(xm, Pm);
        }
        cj_[0] = cj[0]; cj_[1] = cj[1];

        // 3) 各模型独立预测
        f_[0].predict(ax, ay, az, gx, gy, gz, dt);
        f_[1].predict(ax, ay, az, gx, gy, gz, dt);
        // 时间轴对齐（两个子滤波器同步推进）
        f_[1].setTime(f_[0].timeNow());
    }

    void update_att(double ax, double ay, double az) {
        f_[0].update_att(ax, ay, az);
        f_[1].update_att(ax, ay, az);
    }

    void update_wheel(double vx, double vy) {
        f_[0].update_wheel(vx, vy);
        f_[1].update_wheel(vx, vy);
        _bayesUpdate();
    }

    void update_vision_delayed(double vx, double vy, double delay) {
        f_[0].update_vision_delayed(vx, vy, delay);
        f_[1].update_vision_delayed(vx, vy, delay);
        _bayesUpdate();
    }

    void update_yaw_delayed(double yaw, double delay) {
        f_[0].update_yaw_delayed(yaw, delay);
        f_[1].update_yaw_delayed(yaw, delay);
        _bayesUpdate();
    }

    void update_zupt() { update_wheel(0.0, 0.0); }   // IMM 下 ZUPT 退化为"零速度量测"

    // ---- 输出：加权混合 ----
    double getVx() const { return mu_[0] * f_[0].getVx() + mu_[1] * f_[1].getVx(); }
    // 轮速尺度由各子滤波器各自维护（同源同数据，值一致），转发第 0 个即可
    double wheelScale() const { return f_[0].wheelScale(); }
    double wheelScaleVar() const { return f_[0].wheelScaleVar(); }
    void   enableWheelScale(bool on) { f_[0].enableWheelScale(on); f_[1].enableWheelScale(on); }
    void   setWheelScaleParams(double sig, double pi, double eps) {
        f_[0].setWheelScaleParams(sig, pi, eps); f_[1].setWheelScaleParams(sig, pi, eps);
    }
    double getVy() const { return mu_[0] * f_[0].getVy() + mu_[1] * f_[1].getVy(); }
    double getYaw() const {
        double ref = f_[0].getYaw();
        return ref + mu_[0] * 0.0 + mu_[1] * bWrapPi(f_[1].getYaw() - ref);
    }
    double getRoll() const { return f_[0].getRoll(); }
    double getPitch() const { return f_[0].getPitch(); }
    double getBiasX() const { return f_[0].getBiasX(); }
    double muMoving() const { return mu_[0]; }
    double muStill() const { return mu_[1]; }
    bool isCalibrated() const { return f_[0].isCalibrated(); }
    bool isStationary() const { return mu_[1] > 0.5; }
    long visionUsed() const { return f_[0].visionUsed() + f_[1].visionUsed(); }
    double vbVisionSigma() const { return f_[0].vbVisionSigma(); }
    double vbWheelSigma() const { return f_[0].vbWheelSigma(); }
    double timeNow() const { return f_[0].timeNow(); }

private:
    static const int IYAW_IDX = 2;
    double cj_[2] = {1.0, 1.0};

    void _bayesUpdate() {
        // 模型概率：mu_j ∝ c_j * exp(loglik_j)
        double l0 = f_[0].lastLogLike();
        double l1 = f_[1].lastLogLike();
        double a0 = std::log(std::max(1e-12, cj_[0])) + l0;
        double a1 = std::log(std::max(1e-12, cj_[1])) + l1;
        double m = std::max(a0, a1);
        double e0 = std::exp(a0 - m), e1 = std::exp(a1 - m);
        double s = e0 + e1;
        if (s <= 0 || !std::isfinite(s)) return;
        // 平滑：限制单帧最大跳变，避免偶发离群帧把模型概率一把推死
        double m0 = e0 / s, m1 = e1 / s;
        mu_[0] = 0.85 * mu_[0] + 0.15 * m0;
        mu_[1] = 0.85 * mu_[1] + 0.15 * m1;
        double t = mu_[0] + mu_[1];
        mu_[0] /= t; mu_[1] /= t;
    }
};

} // namespace vp

#endif // VP_BAYES_H
