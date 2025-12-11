#include "SignalProcessor.h"
#include <fftw3.h>
#include <numeric>
#include <algorithm>
#include <QDebug>
#include <Eigen/Dense>
#include <QVector>
#include <QString>
#include <QTextStream>
#include <QDebug>
#include <string>
#include <QTextStream>
#include <QFile>
#include <QDateTime>
#include <vector>
#include <QDir>
#include <cmath>

#include <QCoreApplication>  // 添加这个头文件
#include <QThread>          // 添加这个头文件
#include <algorithm>        // 添加这个头文件用于std::min


double diff;
// ---------------- 构造 ----------------
SignalProcessor::SignalProcessor() {}

//--------------------emd分级---------------------------------------
// 三次样条插值结构体
struct Spline {
    std::vector<double> x, y, b, c, d;

    void set_points(const std::vector<double>& x_, const std::vector<double>& y_) {
        x = x_;
        y = y_;
        int n = (int)x.size();
        b.resize(n); c.resize(n); d.resize(n);

        std::vector<double> h(n-1);
        for (int i = 0; i < n-1; i++) h[i] = x[i+1] - x[i];

        std::vector<double> alpha(n-1);
        for (int i = 1; i < n-1; i++) {
            alpha[i] = 3.0/h[i]*(y[i+1]-y[i]) - 3.0/h[i-1]*(y[i]-y[i-1]);
        }

        std::vector<double> l(n), mu(n), z(n);
        l[0] = 1; mu[0] = 0; z[0] = 0;

        for (int i = 1; i < n-1; i++) {
            l[i] = 2*(x[i+1]-x[i-1]) - h[i-1]*mu[i-1];
            mu[i] = h[i]/l[i];
            z[i] = (alpha[i]-h[i-1]*z[i-1])/l[i];
        }

        l[n-1] = 1; z[n-1] = 0; c[n-1] = 0;

        for (int j = n-2; j >= 0; j--) {
            c[j] = z[j] - mu[j]*c[j+1];
            b[j] = (y[j+1]-y[j])/h[j] - h[j]*(c[j+1]+2*c[j])/3.0;
            d[j] = (c[j+1]-c[j])/(3*h[j]);
        }
    }

    double operator()(double x_val) const {
        int idx = std::upper_bound(x.begin(), x.end(), x_val) - x.begin() - 1;
        idx = std::max(0, std::min(idx, (int)x.size()-2));
        double dx = x_val - x[idx];
        return y[idx] + b[idx]*dx + c[idx]*dx*dx + d[idx]*dx*dx*dx;
    }
};

// 寻找极值点
void find_extrema(const std::vector<double>& signal,
                  std::vector<int>& maxima,
                  std::vector<int>& minima) {
    maxima.clear();
    minima.clear();
    int n = (int)signal.size();

    if (n < 3) return;

    std::vector<double> diff(n-1);
    for (int i = 0; i < n-1; i++) {
        diff[i] = signal[i+1] - signal[i];
    }

    for (int i = 1; i < n-1; i++) {
        if (diff[i-1] > 0 && diff[i] <= 0) {
            maxima.push_back(i);
        } else if (diff[i-1] < 0 && diff[i] >= 0) {
            minima.push_back(i);
        }
    }

    // 添加边界点
    if (!maxima.empty()) {
        maxima.insert(maxima.begin(), 0);
        maxima.push_back(n-1);
    }
    if (!minima.empty()) {
        minima.insert(minima.begin(), 0);
        minima.push_back(n-1);
    }
}

// 创建包络线
std::vector<double> create_envelope(const std::vector<double>& signal,
                                   const std::vector<int>& indices) {
    int n = (int)signal.size();
    std::vector<double> envelope(n, 0.0);

    if (indices.size() < 2) return envelope;

    std::vector<double> x_vals, y_vals;
    for (int idx : indices) {
        x_vals.push_back(idx);
        y_vals.push_back(signal[idx]);
    }

    Spline spline;
    spline.set_points(x_vals, y_vals);

    for (int i = 0; i < n; i++) {
        envelope[i] = spline(i);
    }

    return envelope;
}

// 筛选过程
void sift(const std::vector<double>& signal,
          std::vector<double>& imf,
          std::vector<double>& residue,
          int max_iterations = 1000,
          double stopping_criteria = 0.05) {

    int n = (int)signal.size();
    residue = signal;
    imf = std::vector<double>(n, 0.0);

    std::vector<int> maxima, minima;

    for (int iter = 0; iter < max_iterations; iter++) {
        std::vector<double> h = residue;
        find_extrema(h, maxima, minima);

        if (maxima.size() < 2 || minima.size() < 2) {
            break;
        }

        std::vector<double> upper_env = create_envelope(h, maxima);
        std::vector<double> lower_env = create_envelope(h, minima);
        std::vector<double> mean_env(n);

        for (int i = 0; i < n; i++) {
            mean_env[i] = (upper_env[i] + lower_env[i]) / 2.0;
        }

        // 计算停止判据
        double numerator = 0.0, denominator = 0.0;
        for (int i = 0; i < n; i++) {
            double diff = residue[i] - h[i];
            numerator += diff * diff;
            denominator += residue[i] * residue[i];
        }
        double sd = numerator / denominator;

        if (sd < stopping_criteria) {
            imf = h;
            for (int i = 0; i < n; i++) {
                residue[i] = residue[i] - imf[i];
            }
            break;
        }

        for (int i = 0; i < n; i++) {
            residue[i] = residue[i] - mean_env[i];
        }
    }
}

// EMD主分解函数
std::vector<std::vector<double>> emd_decompose(const std::vector<double>& signal,
                                              int max_imfs = 10,
                                              int max_iterations = 1000,
                                              double stopping_criteria = 0.05) {

    std::vector<std::vector<double>> imfs;
    std::vector<double> residue = signal;
    std::vector<double> imf;

    std::vector<int> maxima, minima;

    for (int i = 0; i < max_imfs; i++) {
        sift(residue, imf, residue, max_iterations, stopping_criteria);

        find_extrema(imf, maxima, minima);
        if (maxima.size() + minima.size() < 4) {
            break;
        }

        imfs.push_back(imf);

        find_extrema(residue, maxima, minima);
        if (maxima.size() + minima.size() <= 2) {
            break;
        }
    }

    if (!imfs.empty()) {
        imfs.push_back(residue);
    }

    return imfs;
}
// 平滑版 AGC，带自适应 targetRMS 及增益上下限（in-place）
void agcFilterSmoothAdaptive(QVector<double>& x,
                             int window = 121,               // 推荐: acc=121, vel=201, disp=501
                             double targetRMS = -1.0,       // <0 表示自适应，会由数据计算
                             double smoothFactor = 0.05,
                             double eps = 1e-12,
                             double minGain = 0.2,
                             double maxGain = 5.0)
{
    int N = x.size();
    if (N <= 0) return;
    if (window < 3) window = 3;
    if (window % 2 == 0) ++window; // 保证奇数

    int half = window / 2;
    QVector<double> xcopy = x;
    QVector<double> localRMS(N);

    // 1) 计算局部 RMS（边界用可变窗口）
    for (int i = 0; i < N; ++i) {
        int s = std::max(0, i - half);
        int e = std::min(N - 1, i + half);
        double sumSq = 0.0;
        int cnt = 0;
        for (int j = s; j <= e; ++j) {
            double v = xcopy[j];
            sumSq += v * v;
            ++cnt;
        }
        localRMS[i] = std::sqrt(sumSq / (cnt + eps));
    }

    // 2) 如果 targetRMS < 0，自动计算（用局部 RMS 的中位数或75百分位更稳）
    double chosenTarget = targetRMS;
    if (targetRMS < 0.0) {
        // 取中位数以避免少数大峰影响
        QVector<double> tmp = localRMS;
        std::sort(tmp.begin(), tmp.end());
        chosenTarget = tmp[tmp.size()/2]; // median
        if (chosenTarget <= eps) {
            // 备选：取 75 百分位
            chosenTarget = tmp[ std::min<int>(tmp.size()-1, (int)(0.75 * tmp.size())) ];
            if (chosenTarget <= eps) chosenTarget = 1.0; // 最后兜底
        }
    }

    // 3) 应用平滑增益（指数平滑）
    double lastGain = 1.0;
    for (int i = 0; i < N; ++i) {
        double gain = chosenTarget / (localRMS[i] + eps);

        // 限幅
        if (gain > maxGain) gain = maxGain;
        if (gain < minGain) gain = minGain;

        // 平滑
        double smGain = smoothFactor * gain + (1.0 - smoothFactor) * lastGain;
        lastGain = smGain;

        // 输出
        x[i] = xcopy[i] * smGain;
    }
}
// ---------------- Biquad 滤波器---一种IIR（无限脉冲响应）滤波器----------------
double SignalProcessor::Biquad::process(double in)
{
    // 计算当前输出：y[n] = b0*x[n] + z1（z1存储历史状态）
    double out = b0 * in + z1;

    // 更新延迟寄存器z1：z1 = b1*x[n] - a1*y[n] + z2
    z1 = b1 * in - a1 * out + z2;

    // 更新延迟寄存器z2：z2 = b2*x[n] - a2*y[n]
    z2 = b2 * in - a2 * out;

    return out;
}

// 设计巴特沃斯滤波器（二阶）
SignalProcessor::Biquad SignalProcessor::designButterworth(double cutoff, double fs, bool highpass)
{
    double omega = 2.0 * M_PI * cutoff / fs;
    double tan_term = std::tan(omega / 2.0); // 双线性变换
    double tan2 = tan_term * tan_term;
    double sqrt2 = std::sqrt(2.0);

    double b0, b1, b2, a0, a1, a2;

    if (highpass) {
        double norm = 1.0 / (1.0 + sqrt2 * tan_term + tan2);
        b0 = 1.0 * norm;
        b1 = -2.0 * norm;
        b2 = 1.0 * norm;
        a0 = 1.0;
        a1 = 2.0 * (tan2 - 1.0) * norm;
        a2 = (1.0 - sqrt2 * tan_term + tan2) * norm;
    } else {
        double norm = 1.0 / (1.0 + sqrt2 * tan_term + tan2);
        b0 = tan2 * norm;
        b1 = 2.0 * tan2 * norm;
        b2 = tan2 * norm;
        a0 = 1.0;
        a1 = 2.0 * (tan2 - 1.0) * norm;
        a2 = (1.0 - sqrt2 * tan_term + tan2) * norm;
    }

    return {a0, a1, a2, b0, b1, b2};
}
// 应用滤波器处理数据序列
QVector<double> SignalProcessor::applyFilter(const QVector<double>& data, Biquad& filter)
{
    QVector<double> y(data.size());  // 创建输出向量

    // 对每个数据点依次应用滤波器
    for (int i = 0; i < data.size(); ++i)
        y[i] = filter.process(data[i]);  // 处理当前采样点

    return y;
}
// 零相位滤波：先正向再反向
QVector<double> SignalProcessor::zeroPhaseFilter(const QVector<double>& data, Biquad filter)
{
    // 注意传值 filter，避免改变外部状态
    // 正向滤波
    QVector<double> forward = applyFilter(data, filter);

    // 反转并重置状态后再滤波
    std::reverse(forward.begin(), forward.end());
    filter.z1 = filter.z2 = 0.0;
    QVector<double> backward = applyFilter(forward, filter);

    // 再反转回来
    std::reverse(backward.begin(), backward.end());
    return backward;
}

QVector<double> SignalProcessor:: computeSGKernel_safe(int window_size, int poly_order)
{
    if (window_size % 2 == 0) window_size++;
    int half = window_size / 2;

    Eigen::MatrixXd A(window_size, poly_order + 1);
    for (int i = -half; i <= half; ++i) {
        double val = 1.0;
        for (int k = 0; k <= poly_order; ++k) {
            A(i + half, k) = val;
            val *= i;
        }
    }

    Eigen::MatrixXd ATA = A.transpose() * A;
    // 检查数值奇异性
    double det = 0.0;
    bool use_identity = false;
    // Try to compute determinant in a numerically stable way; if fails, fallback
    try {
        det = ATA.determinant();
        if (std::fabs(det) < 1e-12) use_identity = true;
    } catch (...) {
        use_identity = true;
    }

    QVector<double> kernel(window_size, 0.0);
    if (use_identity) {
        qWarning() << "⚠ SG Kernel: 奇异或接近奇异，使用单位卷积核（无平滑）";
        kernel[half] = 1.0;
        return kernel;
    }

    // pinv = (A^T A)^{-1} * A^T  -> shape (poly+1) x window_size
    Eigen::MatrixXd pinv = ATA.ldlt().solve(A.transpose());
    // coefficients for estimating center value c0 are the first row of pinv
    Eigen::VectorXd coeffs = pinv.row(0).transpose(); // length = window_size

    // copy to QVector and normalize (确保和为1)
    double s = 0.0;
    for (int i = 0; i < window_size; ++i) {
        kernel[i] = coeffs[i];
        s += kernel[i];
    }
    if (std::fabs(s) < 1e-15) {
        qWarning() << "⚠ SG Kernel: 核和接近0，使用单位卷积核";
        std::fill(kernel.begin(), kernel.end(), 0.0);
        kernel[half] = 1.0;
        return kernel;
    }
    // 归一化
    for (int i = 0; i < window_size; ++i) kernel[i] /= s;
    return kernel;
}

// Savitzky-Golay with reflect padding (no edge attenuation)
QVector<double> SignalProcessor::savitzkyGolayFilter(const QVector<double>& x, int window_size, int poly_order)
{
    if (window_size % 2 == 0) window_size++;
    int n = x.size();
    if (n == 0) return QVector<double>();

    if (n < window_size) {
        qWarning() << "⚠ SG Filter: 数据长度小于窗口，返回原信号";
        return x;
    }

    QVector<double> kernel = computeSGKernel_safe(window_size, poly_order);
    int half = window_size / 2;

    // 反射填充：长度 n + 2*half
    int npad = n + 2 * half;
    std::vector<double> xp(npad);
    // left reflect
    for (int i = 0; i < half; ++i) {
        xp[i] = x[half - i]; // reflect about index 0
    }
    // center original
    for (int i = 0; i < n; ++i) xp[half + i] = x[i];
    // right reflect
    for (int i = 0; i < half; ++i) {
        xp[half + n + i] = x[n - 2 - i >= 0 ? n - 2 - i : 0]; // reflect about last index
    }

    QVector<double> y(n);
    for (int i = 0; i < n; ++i) {
        double sum = 0.0;
        int base = i; // xp index corresponding to kernel[0] is base
        for (int j = 0; j < window_size; ++j) {
            sum += xp[base + j] * kernel[j];
        }
        y[i] = sum;
    }

    return y;
}
// Hampel 去孤点（in-place）

QVector<double> hampelFilter(const QVector<double>& x, int window = 11, double nSigma = 3.0) {
    QVector<double> y = x; // 创建输出向量的副本

    int N = x.size();
    if (N < window) {
        return y; // 如果窗口大于数据长度，返回原始数据
    }

    int half = window / 2;

    for (int i = half; i < N - half; ++i) {
        // 提取窗口数据
        QVector<double> windowData;
        windowData.reserve(window);
        for (int j = i - half; j <= i + half; ++j) {
            windowData.append(x[j]);
        }

        // 计算中位数
        QVector<double> sortedWindow = windowData;
        std::sort(sortedWindow.begin(), sortedWindow.end());
        double median = sortedWindow[half];

        // 计算MAD (Median Absolute Deviation)
        QVector<double> deviations;
        deviations.reserve(window);
        for (double value : windowData) {
            deviations.append(qAbs(value - median));
        }

        std::sort(deviations.begin(), deviations.end());
        double mad = deviations[half]; // MAD的中位数

        // 计算标准差估计
        double sigma = 1.4826 * mad;

        // 检测异常值并修正
        if (qAbs(x[i] - median) > nSigma * sigma) {
            y[i] = median;
        }
    }

    // 处理边界情况（可选）
    // 对于前half和后half个点，可以使用较小的窗口或保持原值
    for (int i = 0; i < half; ++i) {
        // 可以保持原值，或者使用可用的较小窗口处理
    }

    for (int i = N - half; i < N; ++i) {
        // 可以保持原值，或者使用可用的较小窗口处理
    }

    return y;
}
// ---------------- 积分（梯形法） ----------------
QVector<double> SignalProcessor::integrateTrapezoid(const QVector<double>& x, double dt)
{
    QVector<double> y(x.size());  // 创建积分结果向量

    // 检查输入是否为空
    if (x.isEmpty()) return y;

    y[0] = 0.0;  // 设置积分初始值为0

    // 使用梯形法则进行数值积分
    for (int i = 1; i < x.size(); ++i)
        // 当前积分值 = 前一刻积分值 + 梯形面积
        y[i] = y[i-1] + 0.5 * (x[i] + x[i-1]) * dt;

    return y;
}
// ---------------- 积分（频域法） ----------------
QVector<double>SignalProcessor:: integrateFrequencyDomainSafe(const QVector<double>& acc, double fs, double cutoff_freq )
{
    int N = acc.size();
    if (N == 0) return QVector<double>();

    // 检查参数合理性
    if (fs <= 0) {
        qWarning() << "采样率必须大于0";
        return QVector<double>(N, 0.0);
    }

    if (cutoff_freq < fs/N) {
        qWarning() << "截止频率小于频率分辨率，调整为最小有效值";
        cutoff_freq = fs/N;
    }

    QVector<double> displacement(N);
    fftw_complex *in = nullptr, *out = nullptr;

    try {
        int out_size = N/2 + 1;  // 实数FFT的输出大小

        in = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * out_size);
        out = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * out_size);

        if (!in || !out) throw std::bad_alloc();

        fftw_plan plan_f = fftw_plan_dft_r2c_1d(N, const_cast<double*>(acc.data()), out, FFTW_ESTIMATE);
        fftw_plan plan_b = fftw_plan_dft_c2r_1d(N, in, displacement.data(), FFTW_ESTIMATE);

        fftw_execute(plan_f);

        double df = fs / N;

        for (int k = 0; k < out_size; ++k) {
            double freq = k * df;

            if (freq < cutoff_freq || freq < 1e-12) {
                in[k][0] = 0;
                in[k][1] = 0;
            } else {
                double omega = 2 * M_PI * freq;
                double denom = -(omega * omega);
                // 高频衰减因子
                double atten_factor = 1.0;

                // 从0.4fs开始衰减，到0.5fs衰减到0
                if (freq > 0.4 * fs) {
                    double transition = (freq - 0.4*fs) / (0.1*fs);  // 0到1
                    if (transition >= 1.0) {
                        atten_factor = 0.0;
                    } else {
                        // 线性衰减
                        atten_factor = 1.0 - transition;

                        // 或者使用余弦衰减（更平滑）
                        // atten_factor = 0.5 * (1.0 + cos(M_PI * transition));
                    }
                }

                // 应用积分和衰减
                in[k][0] = out[k][0] / denom * atten_factor;
                in[k][1] = out[k][1] / denom * atten_factor;
            }
        }
        // for (int k = 0; k < out_size; ++k) {
        //     double freq = k * df;

        //     if (freq < cutoff_freq || freq < 1e-12) {
        //         in[k][0] = 0;
        //         in[k][1] = 0;
        //     } else {
        //         double omega = 2 * M_PI * freq;
        //         double denom = -(omega * omega);
        //         in[k][0] = out[k][0] / denom;
        //         in[k][1] = out[k][1] / denom;
        //     }
        // }

        fftw_execute(plan_b);

        // 归一化
        for (int i = 0; i < N; i++) {
            displacement[i] /= N;
        }

        fftw_destroy_plan(plan_f);
        fftw_destroy_plan(plan_b);

    } catch (const std::exception& e) {
        qWarning() << "FFT处理异常:" << e.what();
        displacement.fill(0);
    } catch (...) {
        qWarning() << "未知FFT处理异常";
        displacement.fill(0);
    }

    if (in) fftw_free(in);
    if (out) fftw_free(out);

    return displacement;
}
// ---------------- 时域指标 ----------------
SignalStats SignalProcessor::computeStats(const QVector<double>& x)
{
    // 检查输入是否为空，为空则返回零值统计
    if (x.isEmpty()) return {0, 0, 0};

    // 使用标准库算法找到最小值和最大值
    auto [minIt, maxIt] = std::minmax_element(x.begin(), x.end());
    double maxVal = *maxIt;   // 最大值
    double minVal = *minIt;   // 最小值

    // 计算平方和用于RMS计算
    double sumSquares = 0.0;
    for (double v : x) sumSquares += v*v;

    // 计算均方根值(RMS)
    double rms = std::sqrt(sumSquares / x.size());

    // 返回统计结果：峰值、RMS、峰峰值
    return {
        qMax(std::abs(maxVal), std::abs(minVal)),  // 峰值（取绝对值较大的）
        rms,                                       // 均方根值
        maxVal - minVal                            // 峰峰值
    };
}

// ---------------- FFT 幅值谱 ----------------

//保持原有的频谱计算函数不变
Spectrum SignalProcessor::computeAmplitudeSpectrum(const QVector<double>& x, double fs)
{
    Spectrum spec;
    int N = x.size();
    if (N <= 0) return spec;

    double* in = (double*) fftw_malloc(sizeof(double) * N);
    fftw_complex* out = (fftw_complex*) fftw_malloc(sizeof(fftw_complex) * (N/2 + 1));

    for (int i=0; i<N; ++i) in[i] = x[i];

    fftw_plan plan = fftw_plan_dft_r2c_1d(N, in, out, FFTW_ESTIMATE);
    fftw_execute(plan);

    int halfN = N/2 + 1;
    spec.freq.resize(halfN);
    spec.amplitude.resize(halfN);

    for (int i=0; i<halfN; ++i) {
        double mag = std::sqrt(out[i][0]*out[i][0] + out[i][1]*out[i][1]);
        spec.freq[i] = i * fs / N;
        if (i == 0 || i == halfN - 1)
            spec.amplitude[i] = mag / N;
        else
            spec.amplitude[i] = 2.0 * mag / N;
    }

    fftw_destroy_plan(plan);
    fftw_free(in);
    fftw_free(out);

    return spec;
}

// 计算主频率
double SignalProcessor::findDominantFrequency(const Spectrum& spec)
{
    if (spec.amplitude.size() < 3) return 0.0;

    int start = 1; // 跳过直流分量 (0 Hz)
    int maxIndex = start;
    double maxAmplitude = spec.amplitude[start];

    for (int i = start + 1; i < spec.amplitude.size(); ++i) {
        if (spec.amplitude[i] > maxAmplitude) {
            maxAmplitude = spec.amplitude[i];
            maxIndex = i;
        }
    }

    // 抛物线插值
    if (maxIndex > start && maxIndex < spec.amplitude.size() - 1) {
        double alpha = spec.amplitude[maxIndex - 1];
        double beta  = spec.amplitude[maxIndex];
        double gamma = spec.amplitude[maxIndex + 1];
        double p = 0.5 * (alpha - gamma) / (alpha - 2*beta + gamma);
        double preciseFreq = spec.freq[maxIndex] + p * (spec.freq[1] - spec.freq[0]);
        return preciseFreq;
    }

    return spec.freq[maxIndex];
}
std::vector<double> container (const std::vector<double>& signal,
                              const int Length) {
    static std::vector<double> buffer;
    // 参数检查
    if (Length <= 0) {
        return std::vector<double>();
    }

    // 添加新数据
    buffer.insert(buffer.end(), signal.begin(), signal.end());

    // 如果超过最大长度，删除最老的数据
    if (buffer.size() > Length) {
        int removeCount = buffer.size() - Length;
        buffer.erase(buffer.begin(), buffer.begin() + removeCount);
    }

    return buffer;
}
std::vector<double> discontainer (const std::vector<double>& signal,
                              const int Length) {
    static std::vector<double> buffer;
    // 参数检查
    if (Length <= 0) {
        return std::vector<double>();
    }

    // 添加新数据
    buffer.insert(buffer.end(), signal.begin(), signal.end());

    // 如果超过最大长度，删除最老的数据
    if (buffer.size() > Length) {
        int removeCount = buffer.size() - Length;
        buffer.erase(buffer.begin(), buffer.begin() + removeCount);
    }

    return buffer;
}
std::vector<double> FFTcontainer (const std::vector<double>& signal,
                              const int Length) {
    static std::vector<double> buffer;
    // 参数检查
    if (Length <= 0) {
        return std::vector<double>();
    }

    // 添加新数据
    buffer.insert(buffer.end(), signal.begin(), signal.end());

    // 如果超过最大长度，删除最老的数据
    if (buffer.size() > Length) {
        int removeCount = buffer.size() - Length;
        buffer.erase(buffer.begin(), buffer.begin() + removeCount);
    }

    return buffer;
}
QVector<double> SignalProcessor::detrend(const QVector<double>& x, const QString& mode, double dt)
{
    QVector<double> y(x.size());
    if (x.isEmpty()) return y;

    int N = x.size();

    // --- 1. 均值去除 ---
    if (mode == "mean") {
        double mean = std::accumulate(x.begin(), x.end(), 0.0) / N;
        for (int i = 0; i < N; ++i)
            y[i] = x[i] - mean;
    }

    // --- 2. 线性去趋势 ---
    else if (mode == "linear") {
        double sumT = 0, sumY = 0, sumTY = 0, sumT2 = 0;

        for (int i = 0; i < N; ++i) {
            double t = i * dt;
            sumT  += t;
            sumY  += x[i];
            sumTY += t * x[i];
            sumT2 += t * t;
        }

        double denom = N * sumT2 - sumT * sumT;
        double a = (N * sumTY - sumT * sumY) / denom;
        double b = (sumY - a * sumT) / N;

        for (int i = 0; i < N; ++i) {
            double t = i * dt;
            y[i] = x[i] - (a * t + b);
        }
    }

    // --- 3. 二次去趋势（poly2，使用中心化时间以提高数值稳定性）---
    else if (mode == "poly2") {
        using namespace Eigen;
        MatrixXd A(N, 3);
        VectorXd vecY(N);

        // 为了数值稳定，把时间轴中心化到 0：
        //   原本 t = i * dt
        //   现在 t = (i - mid) * dt, 其中 mid = (N - 1) / 2
        double mid = (N - 1) / 2.0;

        for (int i = 0; i < N; ++i) {
            double t = (i - mid) * dt;  // 中心化后的时间
            A(i, 0) = 1.0;              // 常数项
            A(i, 1) = t;                // 一次项
            A(i, 2) = t * t;            // 二次项
            vecY(i) = x[i];
        }

        // 使用最小二乘求解多项式系数 [a, b, c]
        VectorXd coef = (A.transpose() * A).ldlt().solve(A.transpose() * vecY);

        // 去除拟合趋势
        for (int i = 0; i < N; ++i) {
            double t = (i - mid) * dt;
            y[i] = x[i] - (coef[0] + coef[1]*t + coef[2]*t*t);
        }

        // 这样做的好处：
        // 1. 时间居中 → 避免 t^2 数值过大导致病态矩阵
        // 2. 结果更稳定，尤其在采样率高（如 1000Hz）时
        // 3. 去趋势结果与原方法等价，只是拟合更准确
    }

    else {
        qWarning() << "detrend(): Unknown mode:" << mode << ", returning input data.";
        y = x;
    }

    return y;
}
//
// 查找波峰和波谷，考虑平滑处理
static void findPeaksAndValleysAdvanced(const QVector<double>& data,
                                        QVector<int>& peakIndices,
                                        QVector<int>& valleyIndices,
                                        int windowSize = 3) {
    if (data.size() < windowSize * 2 + 1) return;

    peakIndices.clear();
    valleyIndices.clear();

    for (int i = windowSize; i < data.size() - windowSize; ++i) {
        bool isPeak = true;
        bool isValley = true;

        // 检查窗口内的所有点
        for (int j = 1; j <= windowSize; ++j) {
            if (data[i] <= data[i-j] || data[i] <= data[i+j]) {
                isPeak = false;
            }
            if (data[i] >= data[i-j] || data[i] >= data[i+j]) {
                isValley = false;
            }
        }

        if (isPeak) {
            peakIndices.append(i);
        } else if (isValley) {
            valleyIndices.append(i);
        }
    }
}

static void getPeakAndValleyValues(const QVector<double>& data,
                                   const QVector<int>& peakIndices,
                                   const QVector<int>& valleyIndices,
                                   QVector<double>& peakValues,
                                   QVector<double>& valleyValues) {
    peakValues.clear();
    valleyValues.clear();

    for (int index : peakIndices) {
        peakValues.append(data[index]);
    }

    for (int index : valleyIndices) {
        valleyValues.append(data[index]);
    }
}

// 对波峰值从大到小排序
static void sortPeakValuesDescending(QVector<double>& peakValues) {
    std::sort(peakValues.begin(), peakValues.end(), std::greater<double>());
}

// 对波谷值从大到小排序（波谷值通常是负数，从大到小排序会先显示较大的负数）
static void sortValleyValuesDescending(QVector<double>& valleyValues) {
    std::sort(valleyValues.begin(), valleyValues.end(), std::greater<double>());
}


// 计算去掉最大最小四个值后的平均值
static double calculateTrimmedAverage(const QVector<double>& sortedValues) {
    if (sortedValues.size() <= 8) {
        // 如果数据量太小，直接返回所有数据的平均值
        double sum = 0;
        for (double value : sortedValues) {
            sum += value;
        }
        return sum / sortedValues.size();
    }

    // 去掉最大的4个和最小的4个值
    QVector<double> trimmedValues = sortedValues.mid(4, sortedValues.size() - 8);

    // 计算平均值
    double sum = 0;
    for (double value : trimmedValues) {
        sum += value;
    }
    return sum / trimmedValues.size();
}


static double calculatePeakValleyDifference(const QVector<double>& data,
                                            int windowSize = 3) {
    if (data.size() < windowSize * 2 + 1) {
        return 0.0; // 或者返回一个错误值，根据你的需求调整
    }

    // 查找波峰和波谷
    QVector<int> peakIndices, valleyIndices;
    findPeaksAndValleysAdvanced(data, peakIndices, valleyIndices, windowSize);

    // 获取波峰和波谷的值
    QVector<double> peakValues, valleyValues;
    getPeakAndValleyValues(data, peakIndices, valleyIndices, peakValues, valleyValues);

    // 如果没有找到足够的波峰或波谷，返回0
    if (peakValues.isEmpty() || valleyValues.isEmpty()) {
        return 0.0;
    }

    // 对波峰值从大到小排序并计算平均值
    sortPeakValuesDescending(peakValues);
    double peakAverage = calculateTrimmedAverage(peakValues);

    // 对波谷值从大到小排序并计算平均值
    sortValleyValuesDescending(valleyValues);
    double valleyAverage = calculateTrimmedAverage(valleyValues);

    // 返回差值
    return peakAverage - valleyAverage;
}

//均值计算
double SignalProcessor:: Average(double newValue) {
    static QVector<double> dataArray(15, 0.0);
    static int currentIndex = 0;
    double runningSum = 0.0;
    int count = 0 ;
    static bool bufferFull = false;

    // 如果已经存满10个值，先减去最早的值
    if (bufferFull) {
        runningSum -= dataArray[currentIndex];
    }

    // 添加新值
    dataArray[currentIndex] = newValue;
    for (int i=0;i<10;i++){
        runningSum += dataArray[i];
        count++;
    }
    //runningSum += newValue;

    // 更新索引
    currentIndex = (currentIndex + 1) % 15;

    // 计算平均值
 //   int currentSizen = bufferFull ?10: currentIndex;
    double average = runningSum / count;
    qDebug() << "runningSum:" << runningSum;
    qDebug() << "当前数组:" << dataArray << "平均值:" << average;

    return average;
}
// double SignalProcessor::Average(double newValue) {
//     static const int BUFFER_SIZE = 15;  // 定义常量，方便修改

//     static QVector<double> dataArray(BUFFER_SIZE, 0.0);
//     static int currentIndex = 0;
//  //   double runningSum = 0.0;
//     static bool bufferFull = false;
//     static double sum = 0.0;  // 使用静态变量保存当前和

//     // 更高效的实现：维护一个运行和
//     if (bufferFull) {
//         sum -= dataArray[currentIndex];  // 减去即将被覆盖的值
//     }

//     // 添加新值
//     sum += newValue;
//     dataArray[currentIndex] = newValue;

//     // 更新索引
//     currentIndex = (currentIndex + 1) % BUFFER_SIZE;

//     // 检查是否已满
//     if (currentIndex == 0) {
//         bufferFull = true;
//     }

//     // 计算平均值
//     int count = bufferFull ? BUFFER_SIZE : currentIndex;
//     double average = sum / count;
//     qDebug() << "当前数组:" << dataArray << "平均值:" << average;
//     return average;
// }

// FFT辅助函数实现
QVector<std::complex<double>> performRealFFT(const QVector<double>& input)
{
    int n = input.size();
    if (n == 0) {
        return QVector<std::complex<double>>();
    }

    QVector<std::complex<double>> output(n / 2 + 1);

    // 分配FFTW输入输出数组
    double* in = (double*)fftw_malloc(sizeof(double) * n);
    fftw_complex* out = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * (n / 2 + 1));

    // 复制输入数据
    for (int i = 0; i < n; ++i) {
        in[i] = input[i];
    }

    // 创建并执行FFT计划
    fftw_plan plan = fftw_plan_dft_r2c_1d(n, in, out, FFTW_ESTIMATE);
    fftw_execute(plan);

    // 复制输出数据
    for (int i = 0; i < n / 2 + 1; ++i) {
        output[i] = std::complex<double>(out[i][0], out[i][1]);
    }

    // 清理FFTW资源
    fftw_destroy_plan(plan);
    fftw_free(in);
    fftw_free(out);

    return output;
}

QVector<double> performRealIFFT(const QVector<std::complex<double>>& input, int outputSize)
{
    if (input.isEmpty() || outputSize <= 0) {
        return QVector<double>();
    }

    int spectrumSize = input.size();
    QVector<double> output(outputSize);

    // 分配FFTW输入输出数组
    fftw_complex* in = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * spectrumSize);
    double* out = (double*)fftw_malloc(sizeof(double) * outputSize);

    // 复制输入数据
    for (int i = 0; i < spectrumSize; ++i) {
        in[i][0] = input[i].real();
        in[i][1] = input[i].imag();
    }

    // 创建并执行IFFT计划
    fftw_plan plan = fftw_plan_dft_c2r_1d(outputSize, in, out, FFTW_ESTIMATE);
    fftw_execute(plan);

    // 复制输出数据并归一化（IFFT需要除以N）
    for (int i = 0; i < outputSize; ++i) {
        output[i] = out[i] / outputSize;
    }

    // 清理FFTW资源
    fftw_destroy_plan(plan);
    fftw_free(in);
    fftw_free(out);

    return output;
}

// 辅助函数声明
QVector<double> createHannWindow(int length);
// 辅助函数实现
QVector<double> createHannWindow(int length)
{
    QVector<double> window(length);
    for (int i = 0; i < length; ++i) {
        window[i] = 0.5 * (1 - cos(2 * M_PI * i / (length - 1)));
    }
    return window;
}

// // 振动频率计算函数（您提供的代码，稍作调整）
// double calculateVibrationFrequency(const QVector<double>& acc,
//                                                     double samplingRate,
//                                                     double targetRPM)
// {
//     // 您提供的完整函数实现
//     // 参数验证
//     if (acc.isEmpty() || samplingRate <= 0) {
//         qDebug() << "频率计算: 输入参数无效";
//         return 0.0;
//     }

//     // 固定参数设置
//     const int FFT_POINTS = 30000;     // FFT点数
//     const int SEGMENTS = 6;           // 分段数量
//     const double OVERLAP_RATIO = 0.5; // 重叠比例50%
//     std::vector <double> tempVector(acc.begin(), acc.end());
//     std::vector <double> accacc = FFTcontainer(tempVector,148000);
//  //   QList<double> accacc(bigbox.begin(), bigbox.end());
//     int dataLength = accacc.size();
//     int stepSize = static_cast<int>(FFT_POINTS * (1 - OVERLAP_RATIO));

//     // 验证数据长度是否足够
//     int requiredLength = FFT_POINTS + (SEGMENTS - 1) * stepSize;
//     if (dataLength < requiredLength) {
//         qDebug() << "频率计算: 数据长度不足，需要至少" << requiredLength << "点，当前只有" << dataLength << "点";
//         return 0.0;
//     }

//     // 计算频率分辨率
//     double frequencyResolution = samplingRate / FFT_POINTS;

//     // 根据目标转速确定频率搜索范围
//     double targetFrequency = targetRPM / 60.0;
//     double searchMargin = 10; // ±2Hz搜索范围
//     double minSearchFreq = std::max(0.0, targetFrequency - searchMargin);
//     double maxSearchFreq = targetFrequency + searchMargin;

//     // 转换为频率索引范围
//     int minIndex = static_cast<int>(minSearchFreq / frequencyResolution);
//     int maxIndex = static_cast<int>(maxSearchFreq / frequencyResolution);
//     maxIndex = std::min(maxIndex, FFT_POINTS / 2);

//     // 创建汉宁窗函数
//     QVector<double> hanningWindow(FFT_POINTS);
//     for (int i = 0; i < FFT_POINTS; ++i) {
//         hanningWindow[i] = 0.5 * (1 - cos(2 * M_PI * i / (FFT_POINTS - 1)));
//     }

//     // 初始化平均频谱
//     QVector<double> averageSpectrum(FFT_POINTS / 2 + 1, 0.0);

//     // 分段处理：加窗 + FFT + 频谱平均
//     for (int seg = 0; seg < SEGMENTS; ++seg) {
//         int startIndex = seg * stepSize;

//         // 提取当前段数据并加窗
//         QVector<double> windowedSegment(FFT_POINTS);
//         for (int i = 0; i < FFT_POINTS; ++i) {
//             int dataIndex = startIndex + i;
//             windowedSegment[i] = accacc[dataIndex] * hanningWindow[i];
//         }

//         // 执行FFT
//         QVector<std::complex<double>> spectrum = performRealFFT(windowedSegment);

//         // 计算幅度谱并累加到平均频谱
//         for (int i = 0; i <= FFT_POINTS / 2; ++i) {
//             double magnitude = std::abs(spectrum[i]);
//             averageSpectrum[i] += magnitude;
//         }
//     }

//     // 完成频谱平均
//     for (int i = 0; i < averageSpectrum.size(); ++i) {
//         averageSpectrum[i] /= SEGMENTS;
//     }

//     // 在目标频率范围内寻找峰值
//     double maxMagnitude = 0.0;
//     double vibrationFrequency = 0.0;

//     for (int i = minIndex; i <= maxIndex; ++i) {
//         if (averageSpectrum[i] > maxMagnitude) {
//             maxMagnitude = averageSpectrum[i];
//             vibrationFrequency = i * frequencyResolution;
//         }
//     }

//     // 如果没有找到峰值，返回0
//     if (maxMagnitude == 0.0) {
//         qDebug() << "频率计算: 在目标频率范围内未找到明显峰值";
//         return 0.0;
//     }

//     qDebug() << "频率计算完成: 检测到振动频率" << vibrationFrequency << "Hz";
//     return vibrationFrequency;
// }


#include <complex>


// 假设已经有的函数声明
std::vector<double> FFTcontainer(const std::vector<double>& data, int param);
QVector<std::complex<double>> performRealFFT(const QVector<double>& data);

// 辅助函数：重采样信号（线性插值）
static std::vector<double> resampleSignalLinear(const std::vector<double>& original, double factor)
{
    if (factor <= 1.0 || original.empty()) {
        return original; // 不需要重采样
    }

    int newLength = static_cast<int>(original.size() * factor);
    std::vector<double> resampled(newLength);

    for (int i = 0; i < newLength; ++i) {
        double originalIndex = i / factor;
        int idx1 = static_cast<int>(originalIndex);
        int idx2 = idx1 + 1;

        // 边界检查
        if (idx1 < 0) {
            resampled[i] = original[0];
            continue;
        }

        if (idx1 >= static_cast<int>(original.size()) - 1) {
            resampled[i] = original.back();
            continue;
        }

        // 线性插值
        double fraction = originalIndex - idx1;
        resampled[i] = original[idx1] * (1.0 - fraction) + original[idx2] * fraction;
    }

    return resampled;
}

// 辅助函数：通用的FFT频率计算
static double computeFFTFrequency(const std::vector<double>& data,
                                  double samplingRate,
                                  double targetRPM,
                                  int fftPoints,
                                  int segments)
{
    if (data.size() < fftPoints || fftPoints <= 0) {
        qDebug() << "数据不足，无法进行FFT";
        return 0.0;
    }

    // 计算频率分辨率
    double frequencyResolution = samplingRate / fftPoints;

    // 根据目标转速确定频率搜索范围
    double targetFrequency = targetRPM / 60.0;
    double searchMargin = 10.0; // ±10Hz搜索范围
    double minSearchFreq = std::max(0.0, targetFrequency - searchMargin);
    double maxSearchFreq = targetFrequency + searchMargin;

    // 转换为频率索引范围
    int minIndex = static_cast<int>(minSearchFreq / frequencyResolution);
    int maxIndex = static_cast<int>(maxSearchFreq / frequencyResolution);
    maxIndex = std::min(maxIndex, fftPoints / 2);
    minIndex = std::max(0, minIndex);

    // 创建汉宁窗函数
    QVector<double> hanningWindow(fftPoints);
    for (int i = 0; i < fftPoints; ++i) {
        hanningWindow[i] = 0.5 * (1 - cos(2 * M_PI * i / (fftPoints - 1)));
    }

    // 初始化平均频谱
    QVector<double> averageSpectrum(fftPoints / 2 + 1, 0.0);

    // 分段处理
    int stepSize = static_cast<int>(fftPoints * 0.5); // 50%重叠
    int actualSegments = 0;

    for (int seg = 0; seg < segments; ++seg) {
        int startIndex = seg * stepSize;

        // 检查是否越界
        if (startIndex + fftPoints > static_cast<int>(data.size())) {
            break;
        }

        // 提取当前段数据并加窗
        QVector<double> windowedSegment(fftPoints);
        for (int i = 0; i < fftPoints; ++i) {
            int dataIndex = startIndex + i;
            windowedSegment[i] = data[dataIndex] * hanningWindow[i];
        }

        // 执行FFT
        QVector<std::complex<double>> spectrum = performRealFFT(windowedSegment);

        // 计算幅度谱并累加到平均频谱
        for (int i = 0; i <= fftPoints / 2; ++i) {
            double magnitude = std::abs(spectrum[i]);
            averageSpectrum[i] += magnitude;
        }

        actualSegments++;
    }

    if (actualSegments == 0) {
        qDebug() << "无法计算任何分段";
        return 0.0;
    }

    // 完成频谱平均
    for (int i = 0; i < averageSpectrum.size(); ++i) {
        averageSpectrum[i] /= actualSegments;
    }

    // 在目标频率范围内寻找峰值
    double maxMagnitude = 0.0;
    double vibrationFrequency = 0.0;

    for (int i = minIndex; i <= maxIndex && i < averageSpectrum.size(); ++i) {
        if (averageSpectrum[i] > maxMagnitude) {
            maxMagnitude = averageSpectrum[i];
            vibrationFrequency = i * frequencyResolution;
        }
    }

    // 如果没有找到峰值，返回0
    if (maxMagnitude == 0.0) {
        qDebug() << "频率计算: 在目标频率范围内未找到明显峰值";
        return 0.0;
    }

    qDebug() << "频率计算完成: 检测到振动频率" << vibrationFrequency << "Hz, 使用点数:" << fftPoints;
    return vibrationFrequency;
}

double calculateVibrationFrequency(const QVector<double>& acc,
                                   double samplingRate,
                                   double targetRPM)
{
    // 参数验证
    if (acc.isEmpty() || samplingRate <= 0) {
        qDebug() << "频率计算: 输入参数无效";
        return 0.0;
    }

    // 固定参数设置
    const int DESIRED_FFT_POINTS = 30000;   // 期望的FFT点数
    const int MIN_FFT_POINTS = 1024;        // 最小FFT点数（用于快速计算）
    const int MAX_FFT_POINTS = 16384;       // 最大FFT点数（用于快速计算）
    const int MIN_SEGMENTS = 1;             // 最小分段数
    const int MAX_SEGMENTS = 4;             // 最大分段数

    // 将QVector转换为std::vector
    std::vector<double> tempVector(acc.begin(), acc.end());

    // 假设FFTcontainer函数处理数据
    std::vector<double> accacc = FFTcontainer(tempVector, 148000);

    int originalLength = accacc.size();
    qDebug() << "原始数据长度:" << originalLength;

    // 策略1: 如果数据量足够大，直接使用原始数据计算
    if (originalLength >= DESIRED_FFT_POINTS * 3) {
        // 有足够的数据，可以使用原始分辨率
        return computeFFTFrequency(accacc, samplingRate, targetRPM,
                                   DESIRED_FFT_POINTS, 6);
    }

    // 策略2: 如果数据量中等，使用较小但足够的FFT点数
    else if (originalLength >= 5000) {
        // 使用中等大小的FFT点数
        int adaptiveFFTPoints = std::min(originalLength / 2, MAX_FFT_POINTS);
        adaptiveFFTPoints = std::max(adaptiveFFTPoints, MIN_FFT_POINTS);

        int adaptiveSegments = std::max(MIN_SEGMENTS,
                                        std::min(MAX_SEGMENTS, originalLength / adaptiveFFTPoints / 2));

        return computeFFTFrequency(accacc, samplingRate, targetRPM,
                                   adaptiveFFTPoints, adaptiveSegments);
    }

    // 策略3: 数据量很小，使用重采样技术快速获取结果
    else {
        qDebug() << "数据量不足，使用重采样技术";

        // 计算重采样因子
        double resampleFactor = 4.0; // 重采样为原始长度的4倍

        // 重采样信号
        std::vector<double> resampledData = resampleSignalLinear(accacc, resampleFactor);

        // 调整采样率（重采样后有效采样率不变）
        // 注意：这里不需要调整采样率，因为重采样只是插值，不改变信号的频率特性

        // 使用适中的FFT点数
        int fftPointsForResampled = std::min(static_cast<int>(resampledData.size() / 2), 4096);
        fftPointsForResampled = std::max(fftPointsForResampled, MIN_FFT_POINTS);

        int segmentsForResampled = std::max(MIN_SEGMENTS,
                                            std::min(2, static_cast<int>(resampledData.size() / fftPointsForResampled)));

        return computeFFTFrequency(resampledData, samplingRate, targetRPM,
                                   fftPointsForResampled, segmentsForResampled);
    }
}

QVector<double> stabilizeAccelerationSignal(const QVector<double>& acc,
                                            double fs,
                                            double f0,
                                            double delta_f = 2,
                                            int smooth_window_ms = 10)
{
    // 参数验证
    if (acc.isEmpty() || fs <= 0) {
        qDebug() << "稳定加速度信号处理: 输入参数无效";
        return QVector<double>();
    }

    if (f0 <= 0) {
        qDebug() << "稳定加速度信号处理: 主频必须为正数";
        return QVector<double>();
    }

    if (smooth_window_ms <= 0) {
        qDebug() << "稳定加速度信号处理: 平滑窗口长度必须为正数";
        return QVector<double>();
    }

    // qDebug() << "=== 开始稳定加速度信号处理 ===";
    // qDebug() << "输入信号长度:" << acc.size() << "个点";
    // qDebug() << "采样频率:" << fs << "Hz";
    // qDebug() << "主频f0:" << f0 << "Hz";
    // qDebug() << "带通范围:" << (f0 - delta_f) << "-" << (f0 + delta_f) << "Hz";
    // qDebug() << "平滑窗口:" << smooth_window_ms << "ms";

    // 步骤1：计算带通频率范围
    double f_low = f0 - delta_f;
    double f_high = f0 + delta_f;

    // 确保频率范围有效
    if (f_low < 0) f_low = 0;
    if (f_high > fs / 2) f_high = fs / 2;

    qDebug() << "有效主频及谐波范围:" << f_low << "-" << f_high << "Hz";

    // 步骤2：对整段信号进行FFT
    int N = acc.size();

    // 计算FFT长度（使用插值法扩展为2的幂次方）
    int fft_size = 1;
    while (fft_size < N) {
        fft_size <<= 1;
    }

    qDebug() << "FFT长度:" << fft_size;

    // 使用线性插值扩展信号到fft_size长度
    QVector<double> fft_input(fft_size, 0.0);

    if (fft_size > N) {
        // 使用线性插值填充额外的点
        for (int i = 0; i < fft_size; ++i) {
            // 计算插值位置
            double pos = static_cast<double>(i) * (N - 1) / (fft_size - 1);
            int idx1 = static_cast<int>(floor(pos));
            int idx2 = static_cast<int>(ceil(pos));

            if (idx1 == idx2) {
                // 恰好落在原数据点上
                fft_input[i] = acc[idx1];
            } else {
                // 线性插值
                double weight2 = pos - idx1;
                double weight1 = 1.0 - weight2;
                fft_input[i] = acc[idx1] * weight1 + acc[idx2] * weight2;
            }
        }

    } else {
        // 如果fft_size <= N，直接复制（这种情况很少）
        for (int i = 0; i < fft_size; ++i) {
            fft_input[i] = acc[i];
        }
    }

    // 执行FFT
    QVector<std::complex<double>> fft_result = performRealFFT(fft_input);
    int spectrum_length = fft_result.size();


    // 步骤3：构建频域带通窗
    QVector<double> bandpass_window(spectrum_length, 0.0);
    for (int i = 0; i < spectrum_length; ++i) {
        double freq = i * fs / fft_size;
        if (freq >= f_low && freq <= f_high) {
            bandpass_window[i] = 1.0;
        }
    }

    // 计算带通范围内的频率点数量
    int bandpass_points = 0;
    for (int i = 0; i < spectrum_length; ++i) {
        if (bandpass_window[i] > 0) bandpass_points++;
    }


    // 步骤4：频域加窗（带通滤波）
    QVector<std::complex<double>> filtered_spec(spectrum_length);
    for (int i = 0; i < spectrum_length; ++i) {
        filtered_spec[i] = fft_result[i] * bandpass_window[i];
    }

    // 步骤5：IFFT得到滤波后的时域信号
    QVector<double> filtered_acc = performRealIFFT(filtered_spec, fft_size);

    // 将滤波后的信号插值回原始长度
    QVector<double> filtered_acc_original(N, 0.0);
    if (fft_size > N) {
        // 使用线性插值将信号从fft_size点缩减到N点
        for (int i = 0; i < N; ++i) {
            double pos = static_cast<double>(i) * (fft_size - 1) / (N - 1);
            int idx1 = static_cast<int>(floor(pos));
            int idx2 = static_cast<int>(ceil(pos));

            if (idx1 == idx2) {
                filtered_acc_original[i] = filtered_acc[idx1];
            } else {
                double weight2 = pos - idx1;
                double weight1 = 1.0 - weight2;
                filtered_acc_original[i] = filtered_acc[idx1] * weight1 + filtered_acc[idx2] * weight2;
            }
        }
    } else {
        // 如果fft_size <= N，直接复制前N个点
        for (int i = 0; i < N; ++i) {
            filtered_acc_original[i] = filtered_acc[i];
        }
    }

    qDebug() << "稳定加速度算法完成，输出长度:" << filtered_acc_original.size();

    // 步骤6：时域平滑（滑动平均）
    // 将毫秒转换为样本点数
    int smooth_window_length = static_cast<int>(fs * smooth_window_ms / 1000.0);
    if (smooth_window_length % 2 == 0) {
        smooth_window_length += 1; // 确保窗口长度为奇数
    }

    if (smooth_window_length < 3) {
        smooth_window_length = 3; // 最小窗口长度
    }

    QVector<double> stable_acc(filtered_acc_original.size(), 0.0);

    if (smooth_window_length > 1 && smooth_window_length < filtered_acc_original.size()) {
        int half_window = smooth_window_length / 2;

        for (int i = 0; i < filtered_acc_original.size(); ++i) {
            double sum = 0.0;
            int count = 0;

            // 滑动平均窗口
            for (int j = -half_window; j <= half_window; ++j) {
                int idx = i + j;
                if (idx >= 0 && idx < filtered_acc_original.size()) {
                    sum += filtered_acc_original[idx];
                    count++;
                }
            }

            if (count > 0) {
                stable_acc[i] = sum / count;
            } else {
                stable_acc[i] = filtered_acc_original[i];
            }
        }
    } else {
        // 如果窗口太大或太小，直接复制
        stable_acc = filtered_acc_original;
        qDebug() << "跳过时域平滑，窗口长度不合适";
    }

    // 步骤7：实时计算并输出RMS值（每秒一次，即每1000个点一次）
    int samples_per_second = static_cast<int>(fs);
    int total_seconds = stable_acc.size() / samples_per_second;
    // 存储每秒的RMS值
    QVector<double> rms_values;

    for (int sec = 0; sec < total_seconds; ++sec) {
        int start_idx = sec * samples_per_second;
        int end_idx = start_idx + samples_per_second;

        // 确保索引在有效范围内
        if (end_idx > stable_acc.size()) {
            end_idx = stable_acc.size();
        }

        // 计算当前秒的RMS
        double sum_squares = 0.0;
        int count = 0;

        for (int i = start_idx; i < end_idx; ++i) {
            sum_squares += stable_acc[i] * stable_acc[i];
            count++;
        }

        double rms_value = 0.0;
        if (count > 0) {
            rms_value = std::sqrt(sum_squares / count);
            rms_values.append(rms_value);
        }

        // 输出当前秒的RMS值
        qDebug() << QString("时间: %1s - %2s, RMS值: %3")
                        .arg(sec)
                        .arg(sec + 1)
                        .arg(rms_value, 0, 'f', 6);
    }

    // 如果还有剩余样本，计算最后一段的RMS
    int remaining_start = total_seconds * samples_per_second;
    if (remaining_start < stable_acc.size()) {
        double sum_squares = 0.0;
        int count = 0;

        for (int i = remaining_start; i < stable_acc.size(); ++i) {
            sum_squares += stable_acc[i] * stable_acc[i];
            count++;
        }

        double rms_value = 0.0;
        if (count > 0) {
            rms_value = std::sqrt(sum_squares / count);
            rms_values.append(rms_value);
        }

        qDebug() << QString("时间: %1s - 结束, RMS值: %2 (最后%3个样本)")
                        .arg(total_seconds)
                        .arg(rms_value, 0, 'f', 6)
                        .arg(count);
    }

    // 计算并输出整个信号的RMS值
    double total_sum_squares = 0.0;
    for (int i = 0; i < stable_acc.size(); ++i) {
        total_sum_squares += stable_acc[i] * stable_acc[i];
    }

    double total_rms = 0.0;
    if (stable_acc.size() > 0) {
        total_rms = std::sqrt(total_sum_squares / stable_acc.size());
    }

    qDebug() << "\n=== 稳定处理结果汇总 ===";
    qDebug() << "整个信号的RMS值:" << total_rms;
    qDebug() << "信号长度:" << stable_acc.size() << "个样本";
    qDebug() << "总时长:" << static_cast<double>(stable_acc.size()) / fs << "秒";
    qDebug() << "每秒RMS值数量:" << rms_values.size();

    // 输出每秒RMS值的统计信息
    if (rms_values.size() > 0) {
        double rms_sum = 0.0;
        double rms_min = rms_values[0];
        double rms_max = rms_values[0];

        for (double rms : rms_values) {
            rms_sum += rms;
            if (rms < rms_min) rms_min = rms;
            if (rms > rms_max) rms_max = rms;
        }

        double rms_avg = rms_sum / rms_values.size();
        // qDebug() << "每秒RMS平均值:" << rms_avg;
        // qDebug() << "每秒RMS最小值:" << rms_min;
        // qDebug() << "每秒RMS最大值:" << rms_max;
    }


    return stable_acc;
}



// // 位移振幅计算函数（您提供的代码）
// double calculateDisplacementAmplitude(const QVector<double>& acc,
//                                                        double vibrationFrequency,
//                                                        double samplingRate,
//                                                        double windowSize,
//                                                        int outputType)
// {
//     // 您提供的完整函数实现
//     // 参数验证
//     if (acc.isEmpty() || samplingRate <= 0 || vibrationFrequency <= 0) {
//         qDebug() << "位移计算: 输入参数无效";
//         return 0.0;
//     }

//     int windowPoints = static_cast<int>(windowSize * samplingRate);
//     if (acc.size() < windowPoints) {
//         qDebug() << "位移计算: 数据不足，需要" << windowPoints << "点，当前只有" << acc.size() << "点";
//         return 0.0;
//     }

//     // 使用最近1秒的数据
//     QVector<double> oneSecondData;
//     if (acc.size() > windowPoints) {
//         oneSecondData = acc.mid(acc.size() - windowPoints, windowPoints);
//     } else {
//         oneSecondData = acc;
//     }

//     // 打印精密计算出的振动频率
//     qDebug() << "使用IFM方法计算振动频率:" << vibrationFrequency << "Hz"<< "转速:" << vibrationFrequency*60 << "rpm";

//     // 创建汉宁窗
//     int n = oneSecondData.size();
//     QVector<double> hanningWindow(n);
//     for (int i = 0; i < n; ++i) {
//         hanningWindow[i] = 0.5 * (1 - cos(2 * M_PI * i / (n - 1)));
//     }

//     // 加窗
//     QVector<double> windowedData(n);
//     for (int i = 0; i < n; ++i) {
//         windowedData[i] = oneSecondData[i] * hanningWindow[i];
//     }

//     // 执行FFT
//     QVector<std::complex<double>> accSpectrum = performRealFFT(windowedData);

//     // 频域积分：加速度 → 位移
//     int spectrumSize = accSpectrum.size();
//     QVector<std::complex<double>> dispSpectrum(spectrumSize);

//     for (int i = 0; i < spectrumSize; ++i) {
//         double frequency = i * samplingRate / n;
//         if (frequency > 1.0) { // 忽略1Hz以下的频率成分
//             double omega = 2 * M_PI * frequency;
//             dispSpectrum[i] = accSpectrum[i] / (omega * omega);
//         } else {
//             dispSpectrum[i] = std::complex<double>(0.0, 0.0);
//         }
//     }

//     // IFFT回到时域
//     QVector<double> displacement = performRealIFFT(dispSpectrum, n);

//     // 计算三种振幅值
//     double peakAmplitude = 0.0;      // 峰值振幅
//     double rmsAmplitude = 0.0;       // RMS振幅
//     double peakToPeakAmplitude = 0.0; // 峰峰值振幅

//     // 计算峰值振幅（最大绝对值）
//     for (double value : displacement) {
//         double absValue = std::abs(value);
//         if (absValue > peakAmplitude) {
//             peakAmplitude = absValue;
//         }
//     }

//     // 计算RMS振幅
//     double sumSquares = 0.0;
//     for (double value : displacement) {
//         sumSquares += value * value;
//     }
//     rmsAmplitude = std::sqrt(sumSquares / displacement.size());

//     // 计算峰峰值振幅
//     double maxVal = *std::max_element(displacement.begin(), displacement.end());
//     double minVal = *std::min_element(displacement.begin(), displacement.end());
//     peakToPeakAmplitude = maxVal - minVal;


//     // 根据outputType返回对应的振幅值
//     switch (outputType) {
//     case 0: return peakAmplitude;
//     case 1: return rmsAmplitude;
//     case 2: return peakToPeakAmplitude;
//     default: return peakAmplitude;
//     }
// }





// ---------------- 主计算函数 ----------------
SignalResult SignalProcessor::compute(const QVector<double>& acc, double fs)
{
    SignalResult res;
    if (acc.isEmpty()) return res;
    double m_targetRPM = 1000;

    // 1. 计算振动频率
    res.frequency = calculateVibrationFrequency(acc, fs, m_targetRPM);
    qDebug() << "使用IFM计算得到的振动频率:" << res.frequency << "Hz"<< "转速:" << res.frequency*60 << "rpm";

    // 2. 只有当振动频率有效时才进行加速度稳定处理
    if (res.frequency > 0) {
        qDebug() << "振动频率有效，开始稳定处理...";

        // 调用加速度稳定处理函数
        auto stabilizedAcc = stabilizeAccelerationSignal(acc, fs, res.frequency);

        // 将稳定后的加速度保存到结果中
        res.stabilizedAcceleration = stabilizedAcc;
        res.hasStabilizedData = true;

        qDebug() << "稳定处理完成，结果长度:" << stabilizedAcc.size();

        // 3. 计算并输出稳定后加速度的RMS值（每1000个点一次）
        qDebug() << "\n=== 稳定后加速度信号的RMS值 ===";

        // 采样率为1000，所以每1000个点对应1秒
        int window_size = 1000; // 每1000个点计算一次RMS
        int total_windows = stabilizedAcc.size() / window_size;

        for (int window = 0; window < total_windows; ++window) {
            int start_idx = window * window_size;
            int end_idx = start_idx + window_size;

            double sum_squares = 0.0;
            int count = 0;

            // 计算当前1000个点的平方和
            for (int i = start_idx; i < end_idx; ++i) {
                sum_squares += stabilizedAcc[i] * stabilizedAcc[i];
                count++;
            }

            // 计算RMS
            double rms_value = 0.0;
            if (count > 0) {
                rms_value = std::sqrt(sum_squares / count);
            }

            // 输出结果，显示时间窗口和RMS值
            qDebug() << QString("稳定信号-时间窗口: %1s - %2s, RMS值: %3")
                            .arg(static_cast<double>(window), 0, 'f', 1)
                            .arg(static_cast<double>(window + 1), 0, 'f', 1)
                            .arg(rms_value, 0, 'f', 6);
        }

        // 处理剩余不足1000个点的数据（如果有）
        int remaining_points = stabilizedAcc.size() % window_size;
        if (remaining_points > 0) {
            int start_idx = total_windows * window_size;
            double sum_squares = 0.0;

            for (int i = start_idx; i < stabilizedAcc.size(); ++i) {
                sum_squares += stabilizedAcc[i] * stabilizedAcc[i];
            }

            double rms_value = std::sqrt(sum_squares / remaining_points);

            qDebug() << QString("稳定信号-时间窗口: %1s - %2s, RMS值: %3 (最后%4个点)")
                            .arg(static_cast<double>(total_windows), 0, 'f', 1)
                            .arg(static_cast<double>(total_windows) + static_cast<double>(remaining_points)/window_size, 0, 'f', 3)
                            .arg(rms_value, 0, 'f', 6)
                            .arg(remaining_points);
        }


    } else {
        // 如果频率计算失败，跳过加速度稳定步骤
        qDebug() << "振动频率计算失败或为0，跳过加速度稳定处理";
        res.stabilizedAcceleration = acc;  // 使用原始数据
        res.hasStabilizedData = false;

        // 仍然计算原始信号的RMS值（每1000个点）
        qDebug() << "\n=== 原始加速度信号的RMS值 ===";

        int window_size = 1000; // 每1000个点计算一次RMS
        int total_windows = acc.size() / window_size;

        for (int window = 0; window < total_windows; ++window) {
            int start_idx = window * window_size;
            int end_idx = start_idx + window_size;

            double sum_squares = 0.0;
            int count = 0;

            for (int i = start_idx; i < end_idx; ++i) {
                sum_squares += acc[i] * acc[i];
                count++;
            }

            double rms_value = 0.0;
            if (count > 0) {
                rms_value = std::sqrt(sum_squares / count);
            }

            qDebug() << QString("原始信号-时间窗口: %1s - %2s, RMS值: %3")
                            .arg(static_cast<double>(window), 0, 'f', 1)
                            .arg(static_cast<double>(window + 1), 0, 'f', 1)
                            .arg(rms_value, 0, 'f', 6);
        }

        // 处理剩余不足1000个点的数据
        int remaining_points = acc.size() % window_size;
        if (remaining_points > 0) {
            int start_idx = total_windows * window_size;
            double sum_squares = 0.0;

            for (int i = start_idx; i < acc.size(); ++i) {
                sum_squares += acc[i] * acc[i];
            }

            double rms_value = std::sqrt(sum_squares / remaining_points);

            qDebug() << QString("原始信号-时间窗口: %1s - %2s, RMS值: %3 (最后%4个点)")
                            .arg(static_cast<double>(total_windows), 0, 'f', 1)
                            .arg(static_cast<double>(total_windows) + static_cast<double>(remaining_points)/window_size, 0, 'f', 3)
                            .arg(rms_value, 0, 'f', 6)
                            .arg(remaining_points);
        }
    }

    qDebug() << "\n=== 信号处理完成 ===";

    // if (res.frequency > 0) {
    //     // 2. 计算各种位移振幅
    //     res.displacementPeak = calculateDisplacementAmplitude(acc, res.frequency, fs, 1.0, 0);
    //     res.displacementRMS = calculateDisplacementAmplitude(acc, res.frequency, fs, 1.0, 1);
    //     res.displacementPeakToPeak = calculateDisplacementAmplitude(acc, res.frequency, fs, 1.0, 2);
    // }


    double dt = 1.0 / fs;
    // --- 1. 加速度去趋势 ---
    auto acc_linear = detrend(acc, "linear", dt);
    auto acc_mean = detrend(acc_linear, "mean", dt);

    // --- 2. 零相位滤波（高通 + 低通）---
    Biquad hp = designButterworth(4.0, fs, true);   // 去除低频漂移
    Biquad lp = designButterworth(80, fs, false); // 去除高频噪声
    hp.z1 = hp.z2 = 0.0;
    lp.z1 = lp.z2 = 0.0;

    auto acc_hp = zeroPhaseFilter(acc_mean, hp);
    auto acc_zero = zeroPhaseFilter(acc_hp, lp);  // 最终滤波后的加速度
    // // 将 QList 转换为 std::vector
    // std::vector<double> vecacc(acc_zero.begin(), acc_zero.end());
    // // 然后调用 EMD 分解
    // auto acc_emd = emd_decompose(vecacc, 5, 1000, 0.05);
    // // 如果需要将结果存储到 res.displacement
    // // 注意：emd_decompose 返回的是多个 IMF，你需要选择存储哪个
    // // 将 std::vector<double> 转换为 QList<double>
    // auto acc_emd1  = QList<double>(acc_emd[0].begin(), acc_emd[0].end());
    res.accFiltered = hampelFilter(acc_zero, 11 , 3);
    agcFilterSmoothAdaptive(res.accFiltered,63,-1.0,0.01,1e-12,0.8,1.5);
    // 保存加速度数据
    vector_keep(res.accFiltered, "accFiltered");
    //频域积分
    auto displacement_raw = integrateFrequencyDomainSafe(res.accFiltered, 1000, 6 );//数据、采样率、截止频率

    // --- 3. 速度计算 ---
    // (1) 积分
    auto velocity_raw = integrateTrapezoid(res.accFiltered, dt);
    // (2) poly2 去趋势（使用真实时间步 dt）
    auto velocity_mean = detrend(velocity_raw, "mean", dt);
    auto velociy_poly = detrend(velocity_mean, "poly2", dt);
    // (3) 高通滤波去除残余低频漂移
    Biquad hhp = designButterworth(3.0, fs, true);
    hhp.z1 = hhp.z2 = 0.0;
    // (4) S-G 平滑（可保持波形）
    auto velociy_centered = zeroPhaseFilter(velociy_poly , hhp);
    res.velocity  =  savitzkyGolayFilter(velociy_centered, 21, 3);

    // 保存速度数据
    vector_keep(res.velocity, "velocity");

    // // --- 4. 位移计算 ---
    // auto displacement_raw = integrateTrapezoid(res.velocity, dt);//这是时域的位移积分计算
    // (1) poly2 去趋势
    auto displacement_clean = detrend(displacement_raw, "poly2", dt);
    auto displacement_det = detrend(displacement_clean, "mean", dt);
    // (2) 微小高通去除缓慢漂移
    Biquad final_hp = designButterworth(3.0, fs, true);
    final_hp.z1 = final_hp.z2 = 0.0;
    auto displacement_zero = zeroPhaseFilter(displacement_det, final_hp);
    // (3) S-G 平滑（可保持波形）
    auto displacement_SG = savitzkyGolayFilter(displacement_zero, 21, 2);//auto displacement_SG

    // 将 QList 转换为 std::vector
    std::vector<double> vecDisplacement(displacement_SG.begin(), displacement_SG.end());
    // 然后调用 EMD 分解
    auto displacement_emd = emd_decompose(vecDisplacement, 5, 1000, 0.05);
    // 如果需要将结果存储到 res.displacement
    // 注意：emd_decompose 返回的是多个 IMF，你需要选择存储哪个
    // 将 std::vector<double> 转换为 QList<double>
    res.displacement  = QList<double>(displacement_emd[0].begin(), displacement_emd[0].end());
    agcFilterSmoothAdaptive(res.displacement,63,-1.0,0.01,1e-12,0.8,1.5);//窗口、**、平滑因子：越小越平、**、更高的最小增益限制、更低的最大增益限制。
    diff = calculatePeakValleyDifference(res.displacement, 3);
    diff=diff*1000;
    qDebug() <<"峰峰值diff的值为："<<diff;

    // 保存位移数据
    data_keep(diff, "diff");
    vector_keep(res.displacement, "displacement");

    // --- 4.5 扩容  ---
    // std::vector<double> accVector(res.accFiltered.begin(), res.accFiltered.end());
    // std::vector<double> accbigbox = container (accVector,30000);
    // QList<double> accbox(accbigbox.begin(), accbigbox.end());

    // std::vector<double> velVector(res.velocity.begin(), res.velocity.end());
    // std::vector<double> velbigbox = container (velVector,30000);
    // QList<double> velbox(velbigbox.begin(), velbigbox.end());

    std::vector<double> disVector(res.displacement.begin(), res.displacement.end());
    std::vector<double> disbigbox = discontainer (disVector,30000);
    QList<double> disbox(disbigbox.begin(), disbigbox.end());

    // --- 5. 时域特征 ---
    //auto acc
    res.accStats = computeStats(res.accFiltered);//accbox
    res.velStats = computeStats(res.velocity);//velbox
    res.disStats = computeStats(disbox);//res.displacement

    // --- 6. 频谱分析 ---
    std::vector<double> temVector(acc.begin(), acc.end());
    std::vector<double> bigbox = container (temVector,30000);
    QList<double> rawbox(bigbox.begin(), bigbox.end());
    res.spectrum = computeAmplitudeSpectrum(rawbox, fs);
    res.dominantFreq = findDominantFrequency(res.spectrum);

    return res;
}

void SignalProcessor::vector_keep(QVector<double>& head, QString fileName)
{
    // 组合文件名
    QString end = "-Data.csv";
    QString path = QDir::homePath() + "/Desktop/" + fileName + end; // 保存到桌面
    QFile file(path);

    // 获取格式化时间
    QDateTime current = QDateTime::currentDateTime();
    QString timestamp = current.toString("yyyy-MM-dd HH:mm:ss");

    // 如果文件不存在，创建并写入表头
    if (!file.exists())
    {
        qDebug() << "创建振幅数据文件:" << path;
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qDebug() << "无法创建数据文件:" << file.errorString();
            return;
        }

        QTextStream csvOutPut(&file);
        csvOutPut << "Timestamp,Year,Month,Day,Hour,Minute,Data\n";
        file.close();
    }

    // 以追加模式打开文件
    if (!file.open(QIODevice::Append | QIODevice::Text)) {
        qDebug() << "数据文件打开失败:" << file.errorString();
        return;
    }

    QTextStream csvOutPut(&file);

    // 写入时间信息
    csvOutPut << timestamp << ","
              << current.date().year() << ","
              << current.date().month() << ","
              << current.date().day() << ","
              << current.time().hour() << ","
              << current.time().minute() << ",";

    // 写入数据
    int N = head.size();
    for (int i = 0; i < N; ++i) {
        csvOutPut << head[i];
        if (i < N - 1)
            csvOutPut << ",";
    }
    csvOutPut << "\n";

    file.flush();
    file.close();

    //qDebug() << "数据写入成功! 文件保存在桌面:" << path;
}
void SignalProcessor::data_keep(double data, QString fileName)
{
    // 组合文件名
    QString end = "-Data.csv";
    QString path = QDir::homePath() + "/Desktop/" + fileName + end; // 保存到桌面
    QFile file(path);

    // 获取格式化时间
    QDateTime current = QDateTime::currentDateTime();
    QString timestamp = current.toString("yyyy-MM-dd HH:mm:ss");

    // 如果文件不存在，创建并写入表头
    if (!file.exists())
    {
        qDebug() << "创建数据文件:" << path;
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qDebug() << "无法创建数据文件:" << file.errorString();
            return;
        }

        QTextStream csvOutPut(&file);
        csvOutPut << "Timestamp,Year,Month,Day,Hour,Minute,Data\n";
        file.close();
    }

    // 以追加模式打开文件
    if (!file.open(QIODevice::Append | QIODevice::Text)) {
        qDebug() << "数据文件打开失败:" << file.errorString();
        return;
    }

    QTextStream csvOutPut(&file);

    // 设置精度
    csvOutPut.setRealNumberPrecision(15); // 双精度推荐15位
    csvOutPut.setRealNumberNotation(QTextStream::FixedNotation); // 固定小数点

    // 写入时间信息和单个double数据
    csvOutPut << timestamp << ","
              << current.date().year() << ","
              << current.date().month() << ","
              << current.date().day() << ","
              << current.time().hour() << ","
              << current.time().minute() << ","
              << data << "\n";  // 直接写入单个double值

    file.flush();
    file.close();

    //qDebug() << "数据写入成功! 文件保存在桌面:" << path;
}
