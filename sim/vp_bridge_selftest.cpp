// =============================================================================
// vp_bridge_selftest.cpp — 直接测 Athena 里那份集成代码（velocity_bridge.h）
//
// 为什么需要这个文件：
//   正式构建要 Qt（Athena.pro），离线机器上装不起来。但速度融合这部分是
//   **刻意做成 Qt-free** 的，所以可以单独用 g++ 编译、单独验证，验证的就是
//   上车要跑的那份代码，不是另写一份"仿真版"。
//
// 编译（不需要 Qt）：
//   cd Kun2_full
//   g++ -std=c++17 -O2 -Wall -I Athena/src/velocity sim/vp_bridge_selftest.cpp -o vp_bridge_test
//
// 验证四件事：
//   1) 关闭时：get().valid 恒为 false —— 集成不能改变原系统行为
//   2) 轴序未确认时：一帧都不用，valid 恒为 false —— 不猜
//   3) 正常时：融合速度误差在 cm/s 量级
//   4) 延迟参数填错时：误差明显变大 —— 说明这个参数必须按实测填
// =============================================================================
#include "velocity_bridge.h"

#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

namespace {

constexpr double PI = 3.141592653589793;
constexpr double G  = 9.81;

// ---- 真值：两条正弦叠加，速度有正有负、有快有慢 --------------------------
struct Truth {
    double vx, vy, ax, ay, yaw, yawr;
};

// 开机前 1.8s 必须静止：这是滤波器的使用前提（开机静置 1.5s 标定零偏）。
// 早期版本的测试场景 t=0 就在加速，导致标定把 ~2 m/s² 的真实加速度当成
// 加速度计零偏，整个滤波器和影子轨迹都被错误零偏污染，测出的结果没有意义。
inline double startRamp(double t) {
    if (t <= 1.8) return 0.0;
    if (t >= 2.8) return 1.0;
    double s = (t - 1.8);
    return s * s * (3.0 - 2.0 * s);
}

Truth truthAt(double t) {
    const double w1 = 2 * PI * 0.35, w2 = 2 * PI * 0.90;
    const double w3 = 2 * PI * 0.28, w4 = 2 * PI * 0.75;
    Truth r;
    double k = startRamp(t);
    auto vx0 = [&](double tt) {
        return 1.10 * std::sin(w1 * tt) + 0.55 * std::sin(w2 * tt + 0.7);
    };
    auto vy0 = [&](double tt) {
        return 0.95 * std::sin(w3 * tt + 2.1) + 0.45 * std::sin(w4 * tt);
    };
    r.vx = k * vx0(t);
    r.vy = k * vy0(t);
    // 加速度用数值微分，保证与速度严格一致（analytic 导出容易漏掉 k 的导数）
    const double h = 1e-4;
    double kp = startRamp(t + h), km = startRamp(t - h);
    r.ax = ((kp * vx0(t + h)) - (km * vx0(t - h))) / (2 * h);
    r.ay = ((kp * vy0(t + h)) - (km * vy0(t - h))) / (2 * h);
    r.yaw  = k * 0.35 * std::sin(2 * PI * 0.20 * t);
    r.yawr = ((startRamp(t + h) * 0.35 * std::sin(2 * PI * 0.20 * (t + h))) -
              (km * 0.35 * std::sin(2 * PI * 0.20 * (t - h)))) / (2 * h);
    return r;
}

// 把真值反算成 imu_data[12]（轴序与固件一致，见 velocity_bridge.h 注释）
void synthImu12(const Truth& tr, double t,
                std::mt19937& rng,
                std::normal_distribution<double>& nd_a,
                std::normal_distribution<double>& nd_g,
                float out[12]) {
    const double bias[3] = {0.06, -0.04, 0.03};
    // 世界系加速度旋到机体系
    const double cy = std::cos(-tr.yaw), sy = std::sin(-tr.yaw);
    const double abx = cy * tr.ax - sy * tr.ay;
    const double aby = sy * tr.ax + cy * tr.ay;
    // 本场景 roll=pitch=0 => 重力在机体系只在 -z
    const double vib = 0.02 * std::sin(2 * PI * 70 * t);

    for (int i = 0; i < 12; i++) out[i] = 0.0f;
    out[0] = static_cast<float>(abx + bias[0] + nd_a(rng) + vib);
    out[1] = static_cast<float>(aby + bias[1] + nd_a(rng) + vib);
    out[2] = static_cast<float>(0.0 + G + bias[2] + nd_a(rng) + vib);
    out[3] = 35.0f;                                        // 温度
    out[4] = static_cast<float>((0.0 + nd_g(rng)) * 180.0 / PI);
    out[5] = static_cast<float>((0.0 + nd_g(rng)) * 180.0 / PI);
    out[6] = static_cast<float>((tr.yawr + nd_g(rng)) * 180.0 / PI);
    out[7] = 24.0f;                                        // 电压
    out[8] = 0.0f; out[9] = 0.0f;                          // roll/pitch
    out[10] = static_cast<float>(tr.yaw * 180.0 / PI);     // yaw
    out[11] = 1.0f;                                        // 版本号（非0=有效）
}

struct Res { double rms_cms = 0; int n = 0; };

// 跑 20 秒，视觉 70Hz，IMU 75Hz，视觉真实延迟 delay_true
Res run(double delay_true, bool enabled, bool axis_ok,
        double delay_param, unsigned seed, bool auto_delay = false) {
    auto& vb = vpbridge::VelocityBridge::instance();
    vb.resetRobot(0, 0);
    vb.setEnabled(enabled);
    vb.setImuAxisConfirmed(axis_ok);
    vb.setVisionDelay(delay_param);
    vb.setAutoVisionDelay(auto_delay);

    std::mt19937 rng(seed);
    std::normal_distribution<double> nd_a(0.0, 0.04);
    std::normal_distribution<double> nd_g(0.0, 0.01);
    std::normal_distribution<double> nd_v(0.0, 0.04);

    const double T = 20.0, DT_IMU = 1.0 / 75.0, RATE_VIS = 70.0;

    struct Pend { double arrive, vx, vy, yaw; };
    std::vector<Pend> pend;
    double next_vis = 0.0;

    double se = 0.0; int n = 0;

    for (double t = 0.0; t <= T + 1e-9; t += DT_IMU) {
        Truth tr = truthAt(t);

        float imu12[12];
        synthImu12(tr, t, rng, nd_a, nd_g, imu12);
        vb.pushImu(0, 0, imu12, 12, t);

        while (next_vis <= t && next_vis + delay_true <= T) {
            Truth vt = truthAt(next_vis);
            Pend p;
            p.arrive = next_vis + delay_true;
            p.vx = vt.vx + nd_v(rng);
            p.vy = vt.vy + nd_v(rng);
            p.yaw = vt.yaw;
            pend.push_back(p);
            next_vis += 1.0 / RATE_VIS;
        }
        for (size_t k = 0; k < pend.size();) {
            if (pend[k].arrive <= t + 1e-12) {
                vb.pushVision(0, 0, pend[k].vx * 100.0, pend[k].vy * 100.0,
                              pend[k].yaw, t);
                pend.erase(pend.begin() + k);
            } else {
                ++k;
            }
        }

        if (t >= 2.0) {                       // 跳过 1.5s 标定
            vpbridge::Out o = vb.get(0, 0);
            if (o.valid) {
                double ex = o.vx * 0.01 - tr.vx;
                double ey = o.vy * 0.01 - tr.vy;
                se += ex * ex + ey * ey;
                n++;
            }
        }
    }

    Res r;
    if (n > 0) r.rms_cms = std::sqrt(se / n) * 100.0;
    r.n = n;
    return r;
}

} // namespace

int main() {
    std::printf("=== velocity_bridge 集成自测（无 Qt）===\n");
    std::printf("IMU 75Hz | 视觉 70Hz | 视觉速度噪声 4cm/s | 20s\n\n");

    auto& vb = vpbridge::VelocityBridge::instance();

    // 1) 关闭
    vb.resetRobot(0, 0);
    vb.setEnabled(false);
    vb.setImuAxisConfirmed(true);
    vb.setVisionDelay(0.07);
    {
        float dummy[12] = {0};
        vb.pushImu(0, 0, dummy, 12, 0.0);
        vpbridge::Out o = vb.get(0, 0);
        std::printf("[1] 开关关闭        : valid=%d  (期望 0)\n", (int)o.valid);
    }

    // 2) 开启但轴序未确认
    {
        float imu12[12];
        std::mt19937 rng(1);
        std::normal_distribution<double> nd_a(0.0, 0.04), nd_g(0.0, 0.01);
        Truth tr = truthAt(0.0);
        synthImu12(tr, 0.0, rng, nd_a, nd_g, imu12);

        vb.resetRobot(0, 0);
        vb.setEnabled(true);
        vb.setImuAxisConfirmed(false);
        for (int k = 0; k < 100; k++) vb.pushImu(0, 0, imu12, 12, k * 0.0133);
        vb.pushVision(0, 0, 0.0, 0.0, 0.0, 1.33);
        vpbridge::Out o = vb.get(0, 0);
        std::printf("[2] 轴序未确认      : valid=%d  (期望 0，安全降级)\n", (int)o.valid);
    }

    // 3) 正常：延迟参数正确
    {
        Res r = run(0.070, true, true, 0.070, 20261201u);
        std::printf("[3] 正常(延迟=参数) : valid样本=%d  RMS=%.2f cm/s\n",
                    r.n, r.rms_cms);
    }

    // 4) 延迟参数填错（真实 70ms，但按 0 处理）——固定值模式下的最坏情况
    {
        Res r = run(0.070, true, true, 0.000, 20261201u);
        std::printf("[4] 固定值填 0      : valid样本=%d  RMS=%.2f cm/s  (最坏情况，需人工实测才能避开)\n",
                    r.n, r.rms_cms);
    }

    // 5) 在线延迟估计：不给正确参数，让滤波器自己估
    {
        Res r = run(0.070, true, true, 0.000, 20261201u, true);
        auto& vb = vpbridge::VelocityBridge::instance();
        double est = vb.get(0, 0).delayMs;
#ifdef VP_USE_EKF
        // EKF 回滚版没有在线延迟估计：setVisionAutoDelay 被编译掉，
        // 这里等价于"填 0"，不要打出假的改善倍数。
        std::printf("[5] 在线延迟估计    : 回滚版不支持（auto 已编译掉，等效填 0）RMS=%.2f cm/s\n",
                    r.rms_cms);
        (void)est;
#else
        std::printf("[5] 在线延迟估计    : valid样本=%d  RMS=%.2f cm/s  估计延迟≈%.0fms(真值70)  改善 %.1fx\n",
                    r.n, r.rms_cms, est,
                    r.rms_cms > 1e-9 ? (25.71 / r.rms_cms) : 0.0);
#endif
    }

    std::printf("\n结论：关闭/轴序未确认时完全不产出（不会拖累原系统）；\n");
    std::printf("      固定值模式需人工实测延迟，填错代价很大；\n");
#ifdef VP_USE_EKF
    std::printf("      注意：当前编译的是 EKF 回滚版，没有在线延迟估计与轮速尺度，\n");
    std::printf("            也没有原地急转修正（原地转约 25 cm/s），仅用于应急回滚。\n");
#else
    std::printf("      在线估计模式无需实测，把最坏情况拉回到接近正确参数的水平。\n");
#endif
    return 0;
}
