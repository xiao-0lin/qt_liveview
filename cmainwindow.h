#ifndef _CMAINWINDOW_H_
#define _CMAINWINDOW_H_

#include <QMainWindow>
#include <VSEUtilities_API.h>
#include <mutex>
#include <memory>
#include "CRawDataWidget.h"
//新增
#include <deque>
#include <array>

using namespace vseUtilities;
namespace Ui { class MainWindow; };

class CMainWindow : public QMainWindow
{
    Q_OBJECT
public:
    CMainWindow();
    ~CMainWindow();
    void showIfError(vseUtilities::Result result);
 //   CMainWindow() : acce{} {}  // 初始化为0
private slots:
    void on_pushButtonStart_clicked();
    void on_pushButtonStop_clicked();
    void updateRawData();
    //void onRxRawData(int64_t timestamp, float value);
    //void onRxRawData1(int64_t timestamp, float value);
    void onRxRawData(int64_t timestamp, float valueSensor1, float valueSensor2, float valueSensor3, float valueSensor4, uint8_t valueInput1, uint8_t valueInput2);
    //新增
    void addFilteredValue(float value);
    void addFilteredValue1(float value);
 //   void applyRealTimeFilter();
    void process_data();

  //  void fft();
    std::array<float, 1000> getAccelerationData() const;

private:
    Ui::MainWindow* m_pUi;

    WaitFunction m_waitFunction;
    IRawData::RawDataFunction m_rawDataFunction;
    IRawData::RawDataFunction m_rawDataFunction1;
    IRawDataAnReSa::RawDataAnReSaFunction m_rawDataAnReSaFunction;
    std::unique_ptr<IVse> m_pVse;
    std::unique_ptr<IRawData> m_pRawData;
    std::unique_ptr<IVse> m_pVse1;
    std::unique_ptr<IRawData> m_pRawData1;
    //QPolygonF m_currentRawData;
    QPolygonF m_currentRawData1;
    QVector<QPolygonF> m_currentRawData;
    std::recursive_mutex m_rawDataMutex;
    QTimer* m_pUpdateTimer;
    uint32_t m_samplerate = 1000;
    //新增
    struct SensorData {
        int64_t timestamp;
        float rawValue;
        float filteredValue;
        QPointF displayPoint;
    };

    std::deque<SensorData> m_sensorData;
    std::unique_ptr<IRawDataAnReSa> m_pRawDataAnReSa;

    std::array<float, 1000> acce;  // 固定大小的数组
    std::array<float, 1000> acce1;  // 固定大小的数组
    int writeIndex = 0;
    int writeIndex1 = 0;
    int Num;
    float frequency = 16;
    std::vector<float> amp_list0;
    std::vector<float> effectiveAmp;
    bool isFull = false;
    double fft_array[1000] = {}; // 初始化数组
    // 线程安全的数组访问
    mutable std::recursive_mutex acceMutex;

};
#endif // _CMAINWINDOW_H_
