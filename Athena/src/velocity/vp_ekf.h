// =============================================================================
// accel_velocity_estimator_ekf.h — 贝叶斯误差状态 EKF（v3）
//
// 用户约定：凡滤波一律用贝叶斯滤波（EKF/UKF），不用手调增益的互补滤波。
// 所有增益都由 Q/R 经卡尔曼方程算出。
//
// 状态 x[7] = [vx, vy, yaw, bax, bay, baz, bgz]   （平面运动，只绕 z 轴转）
//   vx,vy            世界系速度
//   yaw              航向（由 gz - bgz 积分，roll/pitch 恒 0）
//   bax..baz         加速度计零偏（平面内用于 ax/ay 积分，baz 用于 az 静止判据）
//   bgz              陀螺 z 轴零偏
//
// 平面化说明：车轮式机器人在地面做平面运动，绕 x/y 的转动为 0，
//   gx/gy 不进入模型，原 v3 的 roll/pitch 状态与 M1 姿态通道已移除。
//
// 测量通道：
//   M2 轮速：世界系速度，NIS 卡方门控 + 温和重锚
//   M3 零速：静止确认时速度=0（ZUPT）
//
// ---------------------------------------------------------------------------
// v3 相对 v2 的 5 处结构性改进（每条都有实测支撑，见 test_stress.cpp 输出）
// 说明：以下 2~5 项为原 3D 版历史背景；平面版已移除 roll/pitch 状态与 M1 姿态
//       通道（update_att 为 no-op），保留 Q 按 dt 缩放与静止判据逻辑。
// ---------------------------------------------------------------------------
// 1) 状态加入陀螺零偏（原 3D 版 8->11 维；平面版只保留 bgz，共 7 维）。
//    MEMS 陀螺 0.02 rad/s ≈ 1.1°/s，一分钟 66°；开机静置标定直接学掉。
// 2) Q 按 dt 缩放（原为每步常数）。原实现在 1kHz 下每秒注入的过程噪声是 200Hz
//    的 5 倍，换个采样率滤波特性就变。现用 PSD×dt，实测 100/200/500/1000Hz 的
//    精度单调改善（2.0→1.1 cm/s）而不是跑偏。
// 3) 修掉 M1 的"自我抵消"。v2 用预测运动加速度做补偿：
//       fg = fb - ab_est = (f-b) - [(f-b)+g_body] = -g_body
//    而预测重力方向 h 恰等于 -g_body/|g_body| ⇒ 创新恒为 0，M1 实际失效，
//    姿态一直是纯陀螺积分（这也是 v2 必须靠"运动门控+拍脑袋 att_alpha"的原因）。
// 4) 加速度计校姿态改成"只在轮速确认静止时用"（mode 5，默认）。依据：
//    加速度计的倾斜欺骗量 ≈ atan(a_h/g)，a_h = 1 m/s² 就有 5.8°；而"准静态"
//    判据（|‖f‖-g|）在 a_h < 1.2 时无法区分真静止和慢速运动，于是把 6° 假倾斜
//    放了进来——实测 accel-only 从 1.5 恶化到 4.7 cm/s。运动中干脆只信陀螺。
// 5) 零偏状态只在"确认静止"时更新。零偏是慢变量，正是倾斜误差最易钻进去的地方：
//    实测运动中把真值为 0 的陀螺零偏一路拉到 0.02 rad/s，姿态随后长漂。
//
// ---------------------------------------------------------------------------
// 已确认的能力边界（不是调参能解决的，写清楚免得被误用）
// ---------------------------------------------------------------------------
// * 单个加速度计**无法区分"倾斜"和"水平加速度"**（物理可观测性），所以运动
//   期间不能信任它做姿态校正；长时间纯 IMU 运行姿态会漂（实测 120s 约 15 cm/s）。
// * 轮速的**乘性打滑**（轮速 = 真值 × k，k 恒定）在匀速时与"速度状态偏置"
//   数学上不可区分，任何滤波器都解不了。真正的解法在**4 轮冗余解算层**
//   （逐轮残差门控，3 个全向轮仍可完全观测车身速度），车身层门控只是兜底。
// * 单靠 IMU 分不清"静止"和"匀速直行"，所以 ZUPT 必须有轮速复核才能启用。
//
// 用法：
//   BayesEstimator est;
//   // 上电后车静置水平 >= calib_time 秒（同时标定加速度计与陀螺零偏）
//   est.setWheelSpeed(|v_wheel|, have_wheel);   // 供静止复核（无轮速传 false）
//   est.predict(ax,ay,az, gx,gy,gz, dt);
//   est.update_att(ax,ay,az);                 // M1
//   est.update_wheel(vx_w, vy_w);             // M2
//   est.update_zupt();                        // M3（内部会自己判 confirmed_still）
//
// 数值实现：NX×NX 数值雅可比 + 解析 2x2/3x3 求逆，无 Eigen 依赖。
// 复杂度：每周期 NX 次运动学求值 + 3 次 NX³ 矩阵乘（平面 NX=7，1kHz 约 15 MFLOP/s）。
// =============================================================================
#ifndef ACCEL_VELOCITY_ESTIMATOR_EKF_H
#define ACCEL_VELOCITY_ESTIMATOR_EKF_H

#include <algorithm>
#include <cmath>

class BayesEstimator {
public:
    static const int NX = 7;

    // 状态索引（平面运动：只绕 z 轴转；roll/pitch 恒 0，gx/gy 不参与）
    enum { IVX = 0, IVY, IYAW, IBX, IBY, IBZ, IBGZ };

    // 姿态测量模式
    //   0 = 运动补偿（v2 行为，创新恒为 0，仅作对照保留）
    //   1 = 比力方向 + 自适应 R（会把水平加速度吸收成倾斜，见下方说明）
    //   2 = 校正限速：每周期姿态最多转 att_max_rate*dt，静止确认后不限速
    //   4 = 准静态窗口校正：只在 IMU 判据认为"没有线加速度"时校姿态（实测不够准）
    //   5 = 仅"轮速确认静止"时校姿态（v3 默认）：运动中纯陀螺，停车才校正
    //   3 = 纯陀螺（对照，永不校正）
    //
    // 为什么必须限速、而不是靠"调大 R"或"按运动加速度门控"：
    //   加速度计无法区分"倾斜"和"水平加速度"。调大 R 只是把吸收变慢；而按
    //   a_motion 门控会自我抵消——姿态一旦偏了，去重力算出的 a_motion 就变小，
    //   门控反而打开（实测 a_motion 一直停在 0.5 而真实加速度是 2.0）。
    //   限速作用在"输出"上，不受这个自反馈影响：持续 2s 加速最多吸收 0.04 rad，
    //   实测正弦加速误差从 -2.63 m/s（全吸收）降到 -0.12 m/s。
    int att_mode = 5;

    BayesEstimator() { reset(); }

    void reset() {
        for (int i = 0; i < NX; i++) x[i] = 0.0;

        // P0：初值协方差（对角线）
        double p0[NX];
        p0[IVX] = p0[IVY] = 0.25;              // 速度初值 ±0.5 m/s
        p0[IYAW] = 0.01;
        p0[IBX] = p0[IBY] = p0[IBZ] = 0.0025;  // ±0.05 m/s^2
        p0[IBGZ] = 4e-4;                       // ±0.02 rad/s（平面只估 z 轴陀螺零偏）
        for (int i = 0; i < NX; i++)
            for (int j = 0; j < NX; j++)
                P[i * NX + j] = (i == j) ? p0[i] : 0.0;

        // 过程噪声谱密度（单位：状态量²/秒），实际 Q = diag(q)*dt
        //   速度随机游走来自加速度计噪声 ~0.14 m/s²/√Hz -> 0.02 (m/s)²/s
        q_psd[IVX] = q_psd[IVY] = 0.02;
        q_psd[IYAW] = 2e-4;                    // 陀螺噪声
        q_psd[IBX] = q_psd[IBY] = q_psd[IBZ] = 2e-7;
        q_psd[IBGZ] = 2e-9;

        r0    = 0.05;      // 姿态测量噪声基准 rad
        k_mot = 1.0;       // R 随 atan(a_h/g) 增长的系数
        att_gate_acc = 0.5; // 模式2：|a_h| 超过此值就停止用加速度计校姿态（m/s^2）
        att_max_rate = 0.02;// 模式3：姿态校正限速 rad/s（≈1.1°/s），防止持续加速被瞬间吸收
        last_dt_ = 0.005;
        R_wheel = 0.05 * 0.05;

        wheel_gate = true;
        gate_chi2  = 4.61;      // 卡方 2 自由度 90%
        wheel_reject_ = 0;
        consecutive_rejects_ = 0;
        gate_max_rejects = 30;
        gate_floor = 0.08;      // 门控 R 下限 sigma m/s（吸收未建模延迟/挠性）
        ramp_start = 300.0;     // 重锚起始 R 倍数
        ramp_decay = 0.60;      // 重锚 R 每步衰减
        ramp_len = 10;          // 重锚步数
        recovery_left_ = 0; ramp_factor_ = 1.0;
        last_nis_ = 0.0;

        // ZUPT / 静止判据
        still_lpf_hz = 5.0;
        still_dv = 0.08;        // | ‖f-b‖ - g | 阈值 m/s^2（收紧：a=2m/s^2 会让模长偏 0.2）
        still_dw = 0.15;        // |ω| 阈值 rad/s
        still_hold = 0.20;      // 连续满足时长 s
        still_t_ = 0.0;
        fn_lp_ = 9.81; wn_lp_ = 0.0;
        stationary_ = false;
        confirmed_still_ = false;
        wheel_v_ = 0.0; wheel_valid_ = false;
        zupt_wheel_v = 0.15;
        zupt_sigma = 0.02;      // ZUPT 测量噪声 m/s
        zupt_chi2  = 16.0;      // ZUPT 门控（更宽松：P 大时也要能拉回）
        zupt_count_ = 0;

        calib_time = 1.5;
        calibrating = true; calib_t = 0.0;
        sx = sy = sz = sN = 0.0;
        sgx = sgy = sgz = 0.0;
        a_motion = 0.0;
        abx_l = aby_l = abz_l = 0.0;

        // M4 视觉速度（默认关；打开后必须传真实延迟，否则不如不用）
        enable_vision_   = false;
        R_vision         = 0.04 * 0.04;   // sigma 4 cm/s（视觉速度本身已由 4 维 KF 平滑过）
        vision_gate_chi2 = 9.21;          // 卡方 2 自由度 99%：视觉偶发误识别比轮速少，可以松一点
        vision_gate_floor = 0.05;         // 门控残差下限 sigma m/s（吸收延迟补偿的近似误差）
        vision_gate_max_rejects = 20;     // 连续拒 20 帧（≈0.29s）就强制软重锚
        vision_reanchor_r = 20.0;         // 重锚时 R 放大倍数
        vision_consec_reject_ = 0;
        vision_reject_   = 0;
        vision_used_     = 0;
        vision_max_delay = 0.5;           // 缓冲最多回溯 0.5s
        t_now_ = 0.0;
        hist_n_ = 0; hist_head_ = 0;
        last_vision_nis_ = 0.0;

        // M5 视觉 yaw
        R_yaw          = 0.02 * 0.02;     // sigma 1.15°
        yaw_reject_    = 0;
        yaw_used_      = 0;
        last_yaw_nis_  = 0.0;

        // 视觉也能判静止（比轮速更直接：它量的是绝对速度）
        vision_slow_  = false;
        vision_still_v = 0.06;            // m/s
        vision_t_last_ = -1e9;            // 还没有视觉数据
    }

    // -------------------------------------------------------------------------
    // 预测：IMU 运动学传播 + 数值雅可比
    // -------------------------------------------------------------------------
    void predict(double ax, double ay, double az,
                 double gx, double gy, double gz, double dt) {
        if (dt <= 0) return;
        if (calibrating) { _calib(ax, ay, az, gx, gy, gz, dt); return; }

        last_dt_ = dt;
        _detectStill(ax, ay, az, gx, gy, gz, dt);

        double xp[NX], ab[3];
        f_imu(x, ax, ay, az, gx, gy, gz, dt, xp, ab);

        // 数值雅可比 F
        const double eps = 1e-6;
        double F[NX * NX];
        for (int j = 0; j < NX; j++) {
            double xj[NX];
            for (int k = 0; k < NX; k++) xj[k] = x[k];
            xj[j] += eps;
            double fj[NX], abj[3];
            f_imu(xj, ax, ay, az, gx, gy, gz, dt, fj, abj);
            for (int i = 0; i < NX; i++) F[i * NX + j] = (fj[i] - xp[i]) / eps;
        }

        for (int i = 0; i < NX; i++) x[i] = xp[i];
        abx_l = ab[0]; aby_l = ab[1]; abz_l = ab[2];

        // 水平运动加速度量级（用于 M1 的自适应 R）
        a_motion = std::sqrt(ab[0] * ab[0] + ab[1] * ab[1]);

        // P = F P F^T + Q(dt)
        double FP[NX * NX], FPFt[NX * NX], Ft[NX * NX];
        matMul(F, P, FP, NX, NX, NX);
        matT(F, Ft, NX, NX);
        matMul(FP, Ft, FPFt, NX, NX, NX);
        // 协方差更新 + 同步对称化：F 是数值差分得到，FPF^T 在长跑后会缓慢失去
        // 对称性，1kHz 连续几十分钟可能让 P 出现负特征值（表现为"滤波突然不收敛"）。
        // 代价只有 NX²/2 次加法，比事后 debug 便宜得多。
        for (int i = 0; i < NX; i++)
            for (int j = i; j < NX; j++) {
                double v = 0.5 * (FPFt[i * NX + j] + FPFt[j * NX + i]);
                if (i == j) v += q_psd[i] * dt;
                P[i * NX + j] = v;
                P[j * NX + i] = v;
            }

        // 状态历史：M4 延迟补偿要用"收到量测那一时刻"的状态算残差
        t_now_ += dt;
        _pushHist();
    }

    // -------------------------------------------------------------------------
    // 测量 M1：姿态（比力方向 = 重力方向）
    // -------------------------------------------------------------------------
    void update_att(double ax, double ay, double az) {
        // 平面运动模型：roll/pitch 恒 0，不做比力定向姿态校正（原 3D 限速逻辑不再适用）
        (void)ax; (void)ay; (void)az;
    }

    // -------------------------------------------------------------------------
    // 测量 M2：轮速（世界系速度）。带 NIS 卡方门控 + 斜坡重锚。
    // -------------------------------------------------------------------------
    void update_wheel(double vx_w, double vy_w) {
        if (calibrating) return;

        // 重锚阶段：长时间拒绝后，用"大 R 起步 + 指数衰减"的方式温和拉回，
        // 避免一次性硬拽（那等于赌轮速对，打滑时会把状态拽飞：
        //   实测一次性 R×100 在 0.5s 内把状态从 2.59 拽到 4.21，真值 2.10）
        if (recovery_left_ > 0) {
            double R = R_wheel * ramp_factor_;
            ramp_factor_ = std::max(1.0, ramp_factor_ * ramp_decay);
            recovery_left_--;
            _vel2_update(vx_w, vy_w, R, 0.0);
            if (recovery_left_ == 0) ramp_factor_ = 1.0;
            return;
        }

        if (!wheel_gate) {
            _vel2_update(vx_w, vy_w, R_wheel, 0.0);
            return;
        }

        // 门控判定：用"包含模型误差"的 R 算 NIS。
        // 只用 nominal R 会把正常机动(估计滞后)误判成离群——实测理想轮速下
        // 也会误拒 200+ 次，反而损失信息。加一个残差下限吸收未建模的延迟/挠性。
        double Rgate = R_wheel + gate_floor * gate_floor;
        double d2 = _vel2_nis(vx_w, vy_w, Rgate);
        last_nis_ = d2;
        if (d2 > gate_chi2) {
            // 硬拒绝：整帧丢弃。
            //（"放大 R 后继续更新"对持续离群点无效：打滑 0.5s 内状态被拽到 4.2 m/s
            //  而真值 2.1；硬拒绝的 RMS 好一个数量级）
            wheel_reject_++;
            consecutive_rejects_++;
            if (consecutive_rejects_ >= gate_max_rejects) {
                // 连续拒绝太久：分不清"轮速坏"还是"状态偏了"。分不清就分批解决：
                // 一次只拉一点（R 起步 ramp_start 倍，指数衰减），若轮速确实在说谎，
                // 每 30 拍才拉一次，拽偏速度远小于完全信任。
                consecutive_rejects_ = 0;
                recovery_left_ = ramp_len;
                ramp_factor_ = ramp_start;
                _vel2_update(vx_w, vy_w, R_wheel * ramp_factor_, 0.0);
                ramp_factor_ = std::max(1.0, ramp_factor_ * ramp_decay);
                recovery_left_--;
            }
            return;
        }
        consecutive_rejects_ = 0;
        _vel2_update(vx_w, vy_w, R_wheel, 0.0);
    }

    // -------------------------------------------------------------------------
    // 测量 M3：零速更新（ZUPT）。只有编排器确认"静止"时才调用。
    // -------------------------------------------------------------------------
    void update_zupt() {
        if (calibrating || !confirmed_still_) return;
        if (_vel2_update(0.0, 0.0, zupt_sigma * zupt_sigma, zupt_chi2)) {
            zupt_count_++;
            // 静止时速度应严格为 0：直接把残差清掉，避免积分残渣累积
            if (std::fabs(x[IVX]) < 0.02) x[IVX] = 0.0;
            if (std::fabs(x[IVY]) < 0.02) x[IVY] = 0.0;
        }
    }

    // -------------------------------------------------------------------------
    // 测量 M4：视觉速度，带延迟补偿（OOSM-A）
    //
    // 为什么必须补偿延迟：
    //   视觉速度到达时已经是 delay 秒之前的运动状态（本系统 70Hz、4.7 帧 ≈ 67ms，
    //   叠加视觉 KF 的群延迟实际约 90~100ms）。若直接当作"当前量测"送进滤波器，
    //   残差里就混进了 delay*a(t) 这一项，等价于给速度注入一个与加速度成正比的
    //   假误差。不规则运动下 a ≈ 2 m/s² 时，0.067*2 = 13 cm/s，比整条链路的其他
    //   误差都大——这正是"视觉速度看着准、控制却发飘"的根源。
    //
    // 做法（OOSM-A，工程近似）：
    //   1) predict 每次都把状态压进环形缓冲（带时间戳）；
    //   2) 视觉到达时算出它真正对应的时间 t_v = now - delay；
    //   3) 在缓冲里插值出 t_v 时刻的状态 x(t_v)，用 x(t_v) 算残差；
    //   4) 把卡尔曼修正量前向加到当前状态上（速度误差是随机游走，跨时间近似不变）。
    //   协方差仍用当前 P 近似（不回溯 P 的削减）——这会让 P 略偏大，属于保守方向，
    //   不会导致过信量测，因此不做完整回溯。
    // -------------------------------------------------------------------------
    void update_vision_delayed(double vx_w, double vy_w, double delay) {
        if (calibrating || !enable_vision_) return;
        if (hist_n_ <= 0) return;

        if (delay < 0.0) delay = 0.0;
        if (delay > vision_max_delay) delay = vision_max_delay;

        // 取 t_v 时刻的状态（缓冲按时间单调递增，从最新往回找）
        double tv = t_now_ - delay;
        double xv[NX];
        if (!_sampleHist(tv, xv)) return;

        double i0 = vx_w - xv[IVX];
        double i1 = vy_w - xv[IVY];

        // 用当前 P 构造 S（近似，见上）
        double H[2 * NX], Ht[NX * 2], PHt[NX * 2], S[4];
        _buildH(H);
        matT(H, Ht, 2, NX);
        matMul(P, Ht, PHt, NX, NX, 2);
        matMul(H, PHt, S, 2, NX, 2);
        // 门控用的 S 加一个残差下限：延迟补偿是近似，姿态/零偏误差会体现成
        // "系统性残差"。不加下限，状态一旦偏出 10cm/s 就会把所有视觉帧判成
        // 离群 → 再也拉不回来（视觉是唯一的绝对参考，死锁是致命的）。
        double Rg = R_vision + vision_gate_floor * vision_gate_floor;
        S[0] += Rg; S[3] += Rg;

        double Sinv[4];
        if (!inv2(S, Sinv)) return;

        double d2 = i0 * (Sinv[0] * i0 + Sinv[1] * i1)
                  + i1 * (Sinv[2] * i0 + Sinv[3] * i1);
        last_vision_nis_ = d2;
        if (d2 > vision_gate_chi2) {         // 视觉误识别（两车串色等）→ 整帧丢弃
            vision_reject_++;
            vision_consec_reject_++;
            // 超时重锚：连续拒绝太久，分不清"视觉在说谎"还是"状态偏了"。
            // 视觉是唯一的绝对参考，不能一直不信任 → 用放大 R 的方式温和拉一次。
            if (vision_consec_reject_ >= vision_gate_max_rejects) {
                vision_consec_reject_ = 0;
                _vision_apply(vx_w, vy_w, i0, i1, PHt, R_vision * vision_reanchor_r, t_now_ - delay);
            }
            return;
        }
        vision_consec_reject_ = 0;
        _vision_apply(vx_w, vy_w, i0, i1, PHt, R_vision, t_now_ - delay);
    }

    // M4 的执行体：给定残差与 PHt，按指定 R 做一次二维速度更新
    void _vision_apply(double vx_w, double vy_w, double i0, double i1,
                       const double* PHt, double Rmeas, double t_v) {
        dbg_vis_inn += std::sqrt(i0 * i0 + i1 * i1); dbg_vis_inn_n++;
        double S[4] = {PHt[IVX * 2 + 0], PHt[IVX * 2 + 1],
                       PHt[IVY * 2 + 0], PHt[IVY * 2 + 1]};
        S[0] += Rmeas; S[3] += Rmeas;
        double Sinv[4];
        if (!inv2(S, Sinv)) return;

        double K[NX * 2];
        matMul(PHt, Sinv, K, NX, 2, 2);

        double dx[NX];
        for (int i = 0; i < NX; i++)
            dx[i] = K[i * 2 + 0] * i0 + K[i * 2 + 1] * i1;
        for (int i = 0; i < NX; i++) x[i] += dx[i];

        // ★ 关键：把这次修正同步写回 t >= t_v 的历史快照。
        //   历史里存的是"当时尚未被后来的量测修正过"的状态。若只改当前状态，
        //   下一帧视觉还会拿同一个未修正的过去状态去算残差，于是同一份误差被
        //   反复修正——表现为残差越算越大、估计来回震荡（实测残差 14cm 而真误差 5cm）。
        _applyCorrectionBack(dx, t_v);

        double H[2 * NX], KH[NX * NX];
        _buildH(H);
        matMul(K, H, KH, NX, 2, NX);
        _applyP(KH);

        vision_used_++;
        vision_t_last_ = t_now_;

        // 视觉量的是绝对速度，因此它可以直接回答"是不是停住了"
        double vmag = std::sqrt(vx_w * vx_w + vy_w * vy_w);
        vision_slow_ = (vmag < vision_still_v);
    }

    // 把修正量 dx 写回所有 t >= t_v 的历史快照（保持历史与当前状态一致）
    void _applyCorrectionBack(const double* dx, double t_v) {
        int idx = hist_head_;
        for (int k = 0; k < hist_n_; k++) {
            if (hist_[idx].t < t_v) break;
            for (int i = 0; i < NX; i++) hist_[idx].x[i] += dx[i];
            idx = (idx - 1 + NHIST) % NHIST;
        }
    }

    // -------------------------------------------------------------------------
    // 测量 M5：视觉 yaw（延迟补偿同 M4）
    //
    // 为什么必须接这一路：
    //   世界系速度 = R(yaw)·机体系速度，yaw 错 1° 时 2 m/s 的车速就产生 3.5 cm/s
    //   的横向分量误差；yaw 漂 6° 就是 21 cm/s。整个 EKF 里 yaw 原本"无绝对观测"
    //   （无磁力计），只能靠陀螺积分，30s 漂几度很常见。
    //   而 Athena 本来就有视觉 yaw（robot.angle，70Hz，±1°），把它送进来 yaw 立刻
    //   变成可观测量，世界系速度才有意义。
    // -------------------------------------------------------------------------
    void update_yaw_delayed(double yaw_w, double delay) {
        if (calibrating || !enable_vision_) return;
        if (hist_n_ <= 0) return;
        if (delay < 0.0) delay = 0.0;
        if (delay > vision_max_delay) delay = vision_max_delay;

        double xv[NX];
        if (!_sampleHist(t_now_ - delay, xv)) return;

        double i0 = _wrapPi(yaw_w - xv[IYAW]);

        double S = P[IYAW * NX + IYAW] + R_yaw;
        if (S < 1e-12) return;
        double d2 = i0 * i0 / S;
        last_yaw_nis_ = d2;
        if (d2 > vision_gate_chi2 * 1.5) {   // yaw 是 1 自由度，门限略放宽
            yaw_reject_++;
            return;
        }

        double K[NX], dx[NX];
        for (int i = 0; i < NX; i++) K[i] = P[i * NX + IYAW] / S;
        for (int i = 0; i < NX; i++) { dx[i] = K[i] * i0; x[i] += dx[i]; }
        _applyCorrectionBack(dx, t_now_ - delay);

        // P = (I - K H) P，H 只有 IYAW 一列
        double newP[NX * NX];
        for (int i = 0; i < NX; i++)
            for (int j = 0; j < NX; j++)
                newP[i * NX + j] = P[i * NX + j] - K[i] * P[IYAW * NX + j];
        for (int i = 0; i < NX; i++)
            for (int j = i; j < NX; j++) {
                double v = 0.5 * (newP[i * NX + j] + newP[j * NX + i]);
                P[i * NX + j] = v;
                P[j * NX + i] = v;
            }
        yaw_used_++;
    }

    // 便捷 step：predict + M1
    void step(double ax, double ay, double az,
              double gx, double gy, double gz, double dt) {
        predict(ax, ay, az, gx, gy, gz, dt);
        update_att(ax, ay, az);
    }

    // ---- 输出 ----
    double getVx() const { return x[IVX]; }
    double getVy() const { return x[IVY]; }
    double getYaw() const { return x[IYAW]; }
    double getRoll() const { return 0.0; }    // 平面模型：无 roll 状态
    double getPitch() const { return 0.0; }   // 平面模型：无 pitch 状态
    double getBiasX() const { return x[IBX]; }
    double getBiasY() const { return x[IBY]; }
    double getBiasZ() const { return x[IBZ]; }
    double getGyroBiasX() const { return 0.0; }   // 平面模型：不估 x/y 陀螺零偏
    double getGyroBiasY() const { return 0.0; }
    double getGyroBiasZ() const { return x[IBGZ]; }
    bool   isCalibrated() const { return !calibrating; }
    bool   isCalibrating() const { return calibrating; }
    bool   isStationary() const { return stationary_; }
    bool   hasStillConfirm() const { return confirmed_still_; }

    // ---- 配置 ----
    void setCalibTime(double t) { calib_time = t; }
    void setAttitudeNoise(double r0_, double k_mot_) { r0 = r0_; k_mot = k_mot_; }
    void setWheelNoise(double sigma) { R_wheel = sigma * sigma; }
    void setWheelGate(bool on, double chi2 = 4.61) { wheel_gate = on; gate_chi2 = chi2; }
    void setGateTimeout(int n) { gate_max_rejects = (n > 0 ? n : 1); }
    void setGateFloor(double sigma) { gate_floor = sigma; }
    void setRamp(double start, double decay, int len) {
        ramp_start = start; ramp_decay = decay; ramp_len = (len > 0 ? len : 1);
    }
    void setAttMode(int m) { att_mode = m; }
    void setAttGateAcc(double a) { att_gate_acc = a; }
    void setAttMaxRate(double r) { att_max_rate = r; }
    void setZuptNoise(double sigma) { zupt_sigma = sigma; }

    // ---- M4 视觉（默认关）----
    void enableVision(bool on) { enable_vision_ = on; }
    void setVisionNoise(double sigma) { R_vision = sigma * sigma; }
    void setVisionGate(double chi2) { vision_gate_chi2 = chi2; }
    void setVisionMaxDelay(double s) { vision_max_delay = s; }
    void setVisionYawNoise(double sigma) { R_yaw = sigma * sigma; }
    void setVisionStillThresh(double v) { vision_still_v = v; }
    long visionUsed() const { return vision_used_; }
    long visionRejects() const { return vision_reject_; }
    double lastVisionNis() const { return last_vision_nis_; }
    long yawUsed() const { return yaw_used_; }
    long yawRejects() const { return yaw_reject_; }
    double timeNow() const { return t_now_; }
    // 编排器在 predict 前告知轮速（用于静止复核；无轮速时传 valid=false）
    void setWheelSpeed(double vmag, bool valid) { wheel_v_ = vmag; wheel_valid_ = valid; }
    void setZuptWheelThresh(double v) { zupt_wheel_v = v; }
    bool isConfirmedStill() const { return confirmed_still_; }
    void setStillParams(double dv, double dw, double hold) {
        still_dv = dv; still_dw = dw; still_hold = hold;
    }
    double wheelR() const { return R_wheel; }
    double covVx() const { return P[IVX * NX + IVX]; }
    double covRoll() const { return 0.0; }
    double lastNis() const { return last_nis_; }
    long   wheelRejects() const { return wheel_reject_; }
    long   zuptCount() const { return zupt_count_; }
    double dbg_beta = 1.0, dbg_dr = 0.0, dbg_dp = 0.0, dbg_amot = 0.0, dbg_norm = 0.0;
    double dbg_vis_inn = 0.0; long dbg_vis_inn_n = 0;

private:
    static constexpr double G = 9.81;

    double x[NX];
    double P[NX * NX];
    double q_psd[NX];
    double r0, k_mot, att_gate_acc, att_max_rate, last_dt_;
    double R_wheel, calib_time;

    bool   calibrating;
    double calib_t, sx, sy, sz, sN, sgx, sgy, sgz;
    double a_motion, abx_l, aby_l, abz_l;

    bool   wheel_gate;
    double gate_chi2;
    long   wheel_reject_;
    long   consecutive_rejects_;
    int    gate_max_rejects;
    double gate_floor;
    double ramp_start, ramp_decay;
    int    ramp_len, recovery_left_;
    double ramp_factor_;
    double last_nis_;

    // 静止判据
    double still_lpf_hz, still_dv, still_dw, still_hold;
    double still_t_, fn_lp_, wn_lp_;
    bool   stationary_;       // IMU 静止提示（无速度来源时不可靠：匀速行驶也像静止）
    bool   confirmed_still_;  // 静止确认 = IMU 提示 且 轮速也接近 0
    double wheel_v_; bool wheel_valid_;
    double zupt_wheel_v;
    double zupt_sigma, zupt_chi2;
    long   zupt_count_;

    // ---- M4 视觉：状态历史环 + 参数 ----
    static const int NHIST = 256;      // 256 × dt；75Hz 约 3.4s，1kHz 约 0.26s
    struct HistSnap { double t; double x[NX]; };
    HistSnap hist_[NHIST];
    int    hist_n_, hist_head_;
    double t_now_;
    bool   enable_vision_;
    double R_vision, vision_gate_chi2, vision_max_delay;
    double vision_gate_floor;
    int    vision_gate_max_rejects, vision_consec_reject_;
    double vision_reanchor_r;
    long   vision_reject_, vision_used_;
    double last_vision_nis_;
    double R_yaw;
    long   yaw_reject_, yaw_used_;
    double last_yaw_nis_;
    bool   vision_slow_;
    double vision_still_v;
    double vision_t_last_;

    static double _wrapPi(double a) {
        const double TWOPI = 6.283185307179586;
        const double PIH   = 3.141592653589793;
        while (a >  PIH) a -= TWOPI;
        while (a < -PIH) a += TWOPI;
        return a;
    }

    void _pushHist() {
        hist_head_ = (hist_head_ + 1) % NHIST;
        hist_[hist_head_].t = t_now_;
        for (int i = 0; i < NX; i++) hist_[hist_head_].x[i] = x[i];
        if (hist_n_ < NHIST) hist_n_++;
    }

    // 返回 t 时刻（线性插值）的状态；缓冲不够覆盖时返回 false
    bool _sampleHist(double t, double* out) const {
        if (hist_n_ <= 0) return false;
        // 从最新往旧找第一个 t_i <= t
        int i_new = hist_head_;
        int i_old = (hist_head_ - (hist_n_ - 1) + NHIST * 2) % NHIST;
        if (t >= hist_[i_new].t) {            // 比最新还新（delay≈0）→ 直接用最新
            for (int i = 0; i < NX; i++) out[i] = hist_[i_new].x[i];
            return true;
        }
        if (t < hist_[i_old].t) return false; // 超出缓冲深度
        int idx = i_new;
        for (int k = 0; k < hist_n_ - 1; k++) {
            int prev = (idx - 1 + NHIST) % NHIST;
            if (hist_[prev].t <= t) {
                double t0 = hist_[prev].t, t1 = hist_[idx].t;
                double w = (t1 > t0) ? (t - t0) / (t1 - t0) : 0.0;
                for (int i = 0; i < NX; i++)
                    out[i] = (1.0 - w) * hist_[prev].x[i] + w * hist_[idx].x[i];
                return true;
            }
            idx = prev;
        }
        for (int i = 0; i < NX; i++) out[i] = hist_[i_old].x[i];
        return true;
    }

    // -------------------------------------------------------------------------
    // 连续-离散 IMU 运动学（名义状态传播）
    // -------------------------------------------------------------------------
    static void f_imu(const double* xs, double ax, double ay, double az,
                      double gx, double gy, double gz, double dt,
                      double* xp, double* ab) {
        // 平面运动模型：只绕 z 轴转，仅用 gz；gx/gy 与 roll/pitch 不进模型。
        (void)gx; (void)gy;
        double vx = xs[IVX], vy = xs[IVY], yaw = xs[IYAW];
        double bx = xs[IBX], by = xs[IBY], bz = xs[IBZ];
        double wz = gz - xs[IBGZ];
        yaw += wz * dt;

        double abx = ax - bx;              // 平面：重力固定抵在 z 轴上，水平无投影
        double aby = ay - by;
        double abz = az - bz - G;

        double cw = std::cos(yaw), sw = std::sin(yaw);
        vx += (cw * abx - sw * aby) * dt;
        vy += (sw * abx + cw * aby) * dt;

        xp[IVX] = vx; xp[IVY] = vy; xp[IYAW] = yaw;
        xp[IBX] = bx; xp[IBY] = by; xp[IBZ] = bz;
        xp[IBGZ] = xs[IBGZ];
        ab[0] = abx; ab[1] = aby; ab[2] = abz;
    }

    // -------------------------------------------------------------------------
    // 静止检测：比力模长低通 ≈ g 且角速度低通 ≈ 0
    // （低通是为了压掉电机振动；阈值对倾斜不敏感，只对线加速度/转动敏感）
    // -------------------------------------------------------------------------
    void _detectStill(double ax, double ay, double az,
                      double gx, double gy, double gz, double dt) {
        double bx = x[IBX], by = x[IBY], bz = x[IBZ];
        double fx = ax - bx, fy = ay - by, fz = az - bz;
        double fn = std::sqrt(fx * fx + fy * fy + fz * fz);
        (void)gx; (void)gy;
        double wn = std::fabs(gz);          // 平面模型：只有绕 z 轴转动

        double k = dt / (dt + 1.0 / (2.0 * 3.14159265358979 * still_lpf_hz));
        fn_lp_ += k * (fn - fn_lp_);
        wn_lp_ += k * (wn - wn_lp_);

        bool raw = (std::fabs(fn_lp_ - G) < still_dv) && (wn_lp_ < still_dw);
        if (raw) still_t_ += dt; else still_t_ = 0.0;
        stationary_ = (still_t_ >= still_hold);

        // 关键：IMU 分不清"静止"和"匀速直行"（两者的比力模长都等于 g、角速度都为 0）。
        // 所以必须用轮速复核。没有轮速时 confirmed_still_ 永远为 false，
        // 于是不会触发 ZUPT、也不会放开姿态校正限速——这是纯加速度路的安全边界。
        bool wheel_slow = (!wheel_valid_) ? false : (wheel_v_ < zupt_wheel_v);
        // 视觉也能判静止（它量的是绝对速度，不存在"匀速像静止"的问题）。
        // 但要新鲜：视觉断流超过 0.3s 就不采信，避免一直卡在"静止"。
        bool vision_fresh = (t_now_ - vision_t_last_) < 0.3;
        bool vision_slow  = vision_slow_ && vision_fresh;
        confirmed_still_ = stationary_ && (wheel_slow || vision_slow);
    }

    // -------------------------------------------------------------------------
    // 二维速度测量（M2 轮速 / M3 ZUPT 共用）
    // -------------------------------------------------------------------------
    void _buildH(double* H) const {
        for (int i = 0; i < 2 * NX; i++) H[i] = 0.0;
        H[0 * NX + IVX] = 1.0;
        H[1 * NX + IVY] = 1.0;
    }

    void _inno(double z0, double z1, double& i0, double& i1) const {
        i0 = z0 - x[IVX];
        i1 = z1 - x[IVY];
    }

    double _vel2_nis(double z0, double z1, double Rmeas) const {
        double H[2 * NX], Ht[NX * 2], PHt[NX * 2], S[4];
        _buildH(H);
        matT(H, Ht, 2, NX);
        matMul(P, Ht, PHt, NX, NX, 2);
        matMul(H, PHt, S, 2, NX, 2);
        S[0] += Rmeas; S[3] += Rmeas;
        double Sinv[4];
        if (!inv2(S, Sinv)) return 0.0;
        double i0, i1; _inno(z0, z1, i0, i1);
        return i0 * (Sinv[0] * i0 + Sinv[1] * i1)
             + i1 * (Sinv[2] * i0 + Sinv[3] * i1);
    }

    bool _vel2_update(double z0, double z1, double Rmeas, double chi2_thr) {
        double H[2 * NX], Ht[NX * 2], PHt[NX * 2], S[4];
        _buildH(H);
        matT(H, Ht, 2, NX);
        matMul(P, Ht, PHt, NX, NX, 2);
        matMul(H, PHt, S, 2, NX, 2);
        S[0] += Rmeas; S[3] += Rmeas;

        double Sinv[4];
        if (!inv2(S, Sinv)) return false;

        double i0, i1; _inno(z0, z1, i0, i1);
        double d2 = i0 * (Sinv[0] * i0 + Sinv[1] * i1)
                  + i1 * (Sinv[2] * i0 + Sinv[3] * i1);
        last_nis_ = d2;
        if (chi2_thr > 0 && d2 > chi2_thr) return false;

        double K[NX * 2];
        matMul(PHt, Sinv, K, NX, 2, 2);
        for (int i = 0; i < NX; i++)
            x[i] += K[i * 2 + 0] * i0 + K[i * 2 + 1] * i1;

        double KH[NX * NX];
        matMul(K, H, KH, NX, 2, NX);
        _applyP(KH);
        return true;
    }

    void _applyP(const double* KH) {
        double newP[NX * NX];
        for (int i = 0; i < NX; i++)
            for (int j = 0; j < NX; j++) {
                double s = 0.0;
                for (int k = 0; k < NX; k++)
                    s += ((i == k ? 1.0 : 0.0) - KH[i * NX + k]) * P[k * NX + j];
                newP[i * NX + j] = s;
            }
        for (int i = 0; i < NX; i++)
            for (int j = i; j < NX; j++) {
                double v = 0.5 * (newP[i * NX + j] + newP[j * NX + i]);
                P[i * NX + j] = v;
                P[j * NX + i] = v;
            }
    }

    // -------------------------------------------------------------------------
    // 开机标定：静置水平时同时学加速度计零偏与陀螺零偏
    //   加速度计：ax=bax, ay=bay, az=g+baz（水平时重力只在 -z）
    //   陀螺仪  ：读数即零偏（真角速度为 0）
    // -------------------------------------------------------------------------
    void _calib(double ax, double ay, double az,
                double gx, double gy, double gz, double dt) {
        (void)gx; (void)gy;
        calib_t += dt;
        sx += ax; sy += ay; sz += az;
        sgz += gz;
        sN += 1.0;
        x[IVX] = x[IVY] = x[IYAW] = 0.0;

        if (calib_t >= calib_time) {
            x[IBX] = sx / sN;
            x[IBY] = sy / sN;
            x[IBZ] = sz / sN - G;
            x[IBGZ] = sgz / sN;

            // 标定期间车静置水平：零偏先验收紧，避免标定后第一帧被振动噪声拽偏
            for (int i = IBX; i <= IBGZ; i++)
                P[i * NX + i] = 0.01 * 0.01;
            calibrating = false;
            fn_lp_ = G;
            wn_lp_ = 0.0;
            still_t_ = 0.0;
            stationary_ = false;
        }
    }

    // ---- 小矩阵工具（行主序） ----
    static void matMul(const double* A, const double* B, double* C,
                       int ra, int ca, int cb) {
        for (int i = 0; i < ra; i++)
            for (int j = 0; j < cb; j++) {
                double s = 0;
                for (int k = 0; k < ca; k++) s += A[i * ca + k] * B[k * cb + j];
                C[i * cb + j] = s;
            }
    }
    static void matT(const double* A, double* At, int r, int c) {
        for (int i = 0; i < r; i++)
            for (int j = 0; j < c; j++)
                At[j * r + i] = A[i * c + j];
    }
    static bool inv3(const double* M, double* Minv) {
        double a = M[0], b = M[1], c = M[2];
        double d = M[3], e = M[4], f = M[5];
        double g = M[6], h = M[7], i = M[8];
        double det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
        if (std::fabs(det) < 1e-15) return false;
        double inv = 1.0 / det;
        Minv[0] = (e * i - f * h) * inv;
        Minv[1] = (c * h - b * i) * inv;
        Minv[2] = (b * f - c * e) * inv;
        Minv[3] = (f * g - d * i) * inv;
        Minv[4] = (a * i - c * g) * inv;
        Minv[5] = (c * d - a * f) * inv;
        Minv[6] = (d * h - e * g) * inv;
        Minv[7] = (b * g - a * h) * inv;
        Minv[8] = (a * e - b * d) * inv;
        return true;
    }
    static bool inv2(const double* M, double* Minv) {
        double det = M[0] * M[3] - M[1] * M[2];
        if (std::fabs(det) < 1e-18) return false;
        double inv = 1.0 / det;
        Minv[0] = M[3] * inv; Minv[1] = -M[1] * inv;
        Minv[2] = -M[2] * inv; Minv[3] = M[0] * inv;
        return true;
    }
};

#endif // ACCEL_VELOCITY_ESTIMATOR_EKF_H
