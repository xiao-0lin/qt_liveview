#ifndef SIGNALPROCESSOR_H
#define SIGNALPROCESSOR_H

#include <QVector>
#include <QtMath>

struct SignalStats {
    double peak;
    double rms;
    double peak2peak;
};

struct Spectrum {
    QVector<double> freq;       // 频率
    QVector<double> amplitude;  // 幅值谱
};

struct SignalResult {
    QVector<double> accFiltered;  // 滤波后的加速度
    QVector<double> velocity;     // 速度
    QVector<double> displacement; // 位移
    SignalStats accStats;
    SignalStats velStats;
    SignalStats disStats;
    Spectrum spectrum;//频谱
    double dominantFreq;
    double frequency;   // 振动频率
    double displacementPeak; // 位移峰值振幅
    double displacementRMS;  // 位移RMS振幅
    double displacementPeakToPeak; // 位移峰峰值振幅
    QVector<double> stableAcceleration;
    QVector<double> stabilizedAcceleration;  // 稳定后的加速度数据
    bool hasStabilizedData;  // 是否有稳定后的数据
};

class SignalProcessor
{
public:
    SignalProcessor();

    SignalResult compute(const QVector<double>& acc, double fs);
    void vector_keep(QVector<double>& head, QString fileName);
    static void data_keep(double data, QString fileName);
    double  Average(double newValue);
private:
    struct Biquad {
        double a0, a1, a2;
        double b0, b1, b2;
        double z1 = 0, z2 = 0;
        double process(double in);
    };

    Biquad designButterworth(double cutoff, double fs, bool highpass);
    QVector<double> zeroPhaseFilter(const QVector<double>& data, Biquad filter);
    QVector<double> computeSGKernel_safe(int window_size, int poly_order);
    QVector<double> savitzkyGolayFilter(const QVector<double>& x,
                                                         int window_size,
                                                         int poly_order);
    QVector<double> fastSavitzkyGolay(const QVector<double>& x, int window_size, int poly_order);
    QVector<double> applyFilter(const QVector<double>& data, Biquad& filter);
    QVector<double> integrateTrapezoid(const QVector<double>& x, double dt);
    QVector<double> integrateFrequencyDomainSafe(const QVector<double>& acc, double fs, double cutoff_freq = 1.0);
    SignalStats computeStats(const QVector<double>& x);
    QVector<double> detrend(const QVector<double>& x, const QString& mode, double dt);



    Spectrum computeAmplitudeSpectrum(const QVector<double>& x, double fs);
    double findDominantFrequency(const Spectrum& spec);
    // // FFT辅助函数
    // QVector<std::complex<double>> performRealFFT(const QVector<double>& input);
    // QVector<double> performRealIFFT(const QVector<std::complex<double>>& input, int outputSize);

    // // 振动分析函数
    // double calculateVibrationFrequency(const QVector<double>& acc, double samplingRate, double targetRPM);
    // double calculateDisplacementAmplitude(const QVector<double>& acc, double vibrationFrequency,
    //                                       double samplingRate, double windowSize, int outputType);

    // // 可以添加其他私有成员变量
    // double m_targetRPM; // 目标转速
};

#endif // SIGNALPROCESSOR_H
