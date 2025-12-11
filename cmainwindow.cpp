#include <QMessageBox>
#include <QTimer>
#include "CMainWindow.h"
#include "ui_MainWindow.h"
#include "CRawDataWidget.h"
//新增
#include <deque>  // 添加这行
#include <mutex>   // 如果使用了mutex也需要包含
#include <array>
// #include "fftw3.h" //傅里叶变换
#include <algorithm>
#include <QDebug>// qt自带
#include  "SignalProcessor.h"

using namespace std;

extern double diff;
#define RETURN_IF_ERROR(valOrFunc) { auto __v = (valOrFunc); if (__v.isError()) { showIfError(__v); return; } }
/* CMainWindow::CMainWindow
* ----------------------------------------------------------------------------
*/
CMainWindow::CMainWindow():
    m_pUpdateTimer(nullptr)

{
    m_pUi = new Ui::MainWindow();
    m_pUi->setupUi(this);
    m_currentRawData = { {},{},{},{},{},{}, };
    //m_pUi->rawDataWidget->setMargins(30, 8, 8, 8);
    // 设置widget的内容边距
    // m_rawDataWidgets
    //     << m_pUi->rawDataWidget_1
    //     << m_pUi->rawDataWidget_2
    //     << m_pUi->rawDataWidget_3
    //     << m_pUi->rawDataWidget_4
    //     << m_pUi->rawDataWidget_5
    //     << m_pUi->rawDataWidget_6;
    // // layout
    // for (auto p : m_rawDataWidgets)
    // {
    //     p->setMargins(0, 0, 0, 0);
    // }
    //m_pUi->rawDataWidget->setContentsMargins(30, 8, 8, 8);
    m_pUi->ipEdit->setText("192.168.0.1");
    m_pUi->pushButtonStop->setEnabled(false);
    connect(m_pUi->levelOfDetails, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, [](int newIdx) { ICore::instance()->setTraceLevel(int8_t(newIdx - 1)); });
    // One time initializations for VSE Utilities library. Define receiver and format for trace messages.
    ICore::instance()->setTraceFunction([this](const std::string& m) { m_pUi->logTextEdit->appendPlainText(QString::fromStdString(m)); });
    ICore::instance()->setTraceFormat("%L (%T): %M");
    // Simplifications for later usage: initialize the callback function pointers
    m_waitFunction = []() { qApp->processEvents(); };
     m_rawDataAnReSaFunction=std::bind(&CMainWindow::onRxRawData, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6, std::placeholders::_7);
    //m_rawDataFunction1 = std::bind(&CMainWindow::onRxRawData1, this, std::placeholders::_1, std::placeholders::_2);
    m_pUpdateTimer = new QTimer(this);
    connect(m_pUpdateTimer, &QTimer::timeout, this, &CMainWindow::updateRawData);
}
/* CMainWindow::~CMainWindow
 * ----------------------------------------------------------------------------
 */
CMainWindow::~CMainWindow()
{
    if (m_pRawData != nullptr)
    {
        m_pRawData->stop();
    }
    if (m_pRawData1 != nullptr)
    {
        m_pRawData1->stop();
    }
}
/* CMainWindow::showIfError
 * ----------------------------------------------------------------------------
 */
void CMainWindow::showIfError(Result result)
{
    if (result.isError())
    {
        QString errortext = "An error occurred: ";
        if (!result.text().empty())
        {
            errortext += QString::fromStdString(result.text());
        }
        else
        {
            errortext += QString::fromStdString(ICore::instance()->notificationCodeToString(result.code()));
        }
        QMessageBox::warning(this, "Error", errortext);
    }
}
/* CMainWindow::on_pushButtonStart_clicked
 * ----------------------------------------------------------------------------
 */
void CMainWindow::on_pushButtonStart_clicked()
{
    m_pUi->logTextEdit->clear();
    m_currentRawData.clear();
    // Create an instance of IVse to access a real device.
    m_pVse.reset(IVse::create());
    // Create an instance of IRawData to monitor the raw data.
    // m_pRawData.reset(IRawData::create());
    // m_pRawData1.reset(IRawData::create());
    m_pRawDataAnReSa.reset(IRawDataAnReSa::create());
    // Connect to the VSE device. We use UDP, since this reduces network load
    RETURN_IF_ERROR(m_pVse->connect(m_pUi->ipEdit->text().toStdString(), 3321, true, m_waitFunction));
    // Start the raw data monitoring. The received raw data will be notified directly to m_rawDataFunction, which points
    // to the method CMainWindow::onRxRawData(int64_t timestamp, float value).
    RETURN_IF_ERROR(m_pRawDataAnReSa->start(m_pVse.get(), m_rawDataAnReSaFunction, nullptr, m_waitFunction))
    // RETURN_IF_ERROR(
    //     m_pRawData->start(          // 调用IRawData接口的start方法
    //         m_pVse.get(),           // 参数1: VSE设备指针
    //         //(uint8_t)m_pUi->sensorSpinBox->value(),    // 参数2: 传感器编号
    //         2,
    //         m_samplerate,           // 参数3: 采样率
    //         m_rawDataFunction,      // 参数4: 数据回调函数
    //         nullptr,                // 参数5: 可能为用户数据或额外参数
    //         m_waitFunction          // 参数6: 等待/超时处理函数
    //         )
    //     );
    // RETURN_IF_ERROR(
    //     m_pRawData1->start(          // 调用IRawData接口的start方法
    //         m_pVse.get(),           // 参数1: VSE设备指针
    //         //(uint8_t)m_pUi->sensorSpinBox->value(),    // 参数2: 传感器编号
    //         3,
    //         m_samplerate,           // 参数3: 采样率
    //         m_rawDataFunction1,      // 参数4: 数据回调函数
    //         nullptr,                // 参数5: 可能为用户数据或额外参数
    //         m_waitFunction          // 参数6: 等待/超时处理函数
    //         )
    //     );
    m_pUi->sensorSpinBox->setEnabled(false);
    m_pUi->ipEdit->setEnabled(false);
    m_pUi->pushButtonStart->setEnabled(false);
    m_pUi->pushButtonStop->setEnabled(true);

    m_pUpdateTimer->start(100);
}
/* CMainWindow::on_pushButtonStop_clicked
* ----------------------------------------------------------------------------
*/
void CMainWindow::on_pushButtonStop_clicked()
{
    if (m_pRawData != nullptr)
    {
        m_pRawData->stop();
    }
    if (m_pRawData1 != nullptr)
    {
        m_pRawData1->stop();
    }
    m_pUpdateTimer->stop();
    m_pUi->sensorSpinBox->setEnabled(true);
    m_pUi->ipEdit->setEnabled(true);
    m_pUi->pushButtonStart->setEnabled(true);
    m_pUi->pushButtonStop->setEnabled(false);
}
/* CMainWindow::updateRawData
 * ----------------------------------------------------------------------------
 */

void CMainWindow::updateRawData()
{
    lock_guard<recursive_mutex> lock(m_rawDataMutex);
    //m_pUi->rawDataWidget->setRawData(m_currentRawData1);
    process_data();
}

void CMainWindow::onRxRawData(int64_t timestamp, float valueSensor1, float valueSensor2, float valueSensor3, float valueSensor4, uint8_t valueInput1, uint8_t valueInput2)
{
    lock_guard<recursive_mutex> lock(m_rawDataMutex);
    const int numEntriesFor1Second = 100000;    // The raw data resolution or sample-rate cannot be modified and is always 100000 Samples per seconds. Please read the VSE manuals for details.
    auto addValue = [&](int polygonIndex, float value)
    {
        if (m_currentRawData[polygonIndex].size() > numEntriesFor1Second)
        {
            m_currentRawData[polygonIndex].pop_front();
        }
        const QPointF point(qreal(timestamp), value);
        m_currentRawData[polygonIndex].push_back(point);
    };
    addValue(0, valueSensor1);
    addValue(1, valueSensor2);
    addValue(2, valueSensor3);
    addValue(3, valueSensor4);
    addValue(4, valueInput1);
    addValue(5, valueInput2);

    addFilteredValue(valueSensor1);
    addFilteredValue1(valueSensor2);
}
// void CMainWindow::onRxRawData(int64_t timestamp, float value)
// {
//     // 使用互斥锁保护共享数据，防止多线程同时访问造成数据竞争
//     lock_guard<std::recursive_mutex> lock(m_rawDataMutex);

//     // 计算1秒钟对应的数据条目数（采样率决定）
//     const int numEntriesFor1Second = m_samplerate;

//     // 维护固定长度的数据缓冲区：当数据量超过1秒容量时，移除最旧的数据点
//     // 这样可以保持缓冲区只包含最近1秒的数据，避免内存无限增长
//     if (m_currentRawData.size() > numEntriesFor1Second)
//     {
//         m_currentRawData.pop_front();  // 移除队列前端（最旧）的数据点
//     }

//     // 将时间戳和数值组合成QPointF坐标点（用于Qt绘图）
//     // qreal(timestamp): 将int64_t时间戳转换为Qt的qreal类型（通常是double）
//     // value: 传感器采集的数值
//     const QPointF point(qreal(timestamp), value);

//     // 将新的数据点添加到缓冲区末尾（最新数据）
//     m_currentRawData.push_back(point);

//     // // 每增加一千个数据点时，输出当前的value值
//     // static int dataCounter = 0;
//     // dataCounter++;

//     // if (dataCounter % 1000 == 0) {
//     //     qDebug() << "原始数据里的value的值为:" << value;
//     // }
//     addFilteredValue(value);
//     // 创建新数据点
//     SensorData newData;
//     newData.timestamp = timestamp;
//     newData.rawValue = value;
//     newData.filteredValue = 0;  // 初始值，将在滤波后更新
//     newData.displayPoint = QPointF(qreal(timestamp), value);

//     m_sensorData.push_back(newData);

// }

// void CMainWindow::onRxRawData1(int64_t timestamp, float value)
// {
//     // 使用互斥锁保护共享数据，防止多线程同时访问造成数据竞争
//     lock_guard<std::recursive_mutex> lock1(m_rawDataMutex);

//     // 计算1秒钟对应的数据条目数（采样率决定）
//     const int numEntriesFor1Second = m_samplerate;

//     // 维护固定长度的数据缓冲区：当数据量超过1秒容量时，移除最旧的数据点
//     // 这样可以保持缓冲区只包含最近1秒的数据，避免内存无限增长
//     if (m_currentRawData1.size() > numEntriesFor1Second)
//     {
//         m_currentRawData1.pop_front();  // 移除队列前端（最旧）的数据点
//     }

//     // 将时间戳和数值组合成QPointF坐标点（用于Qt绘图）
//     // qreal(timestamp): 将int64_t时间戳转换为Qt的qreal类型（通常是double）
//     // value: 传感器采集的数值
//     const QPointF point(qreal(timestamp), value);

//     // 将新的数据点添加到缓冲区末尾（最新数据）
//     m_currentRawData1.push_back(point);

//     // // 每增加一千个数据点时，输出当前的value值
//     // static int dataCounter = 0;
//     // dataCounter++;

//     // if (dataCounter % 1000 == 0) {
//     //     qDebug() << "原始数据里的value的值为:" << value;
//     // }
//     addFilteredValue1(value);
//     // 创建新数据点
//     SensorData newData;
//     newData.timestamp = timestamp;
//     newData.rawValue = value;
//     newData.filteredValue = 0;  // 初始值，将在滤波后更新
//     newData.displayPoint = QPointF(qreal(timestamp), value);

//     m_sensorData.push_back(newData);

// }
// 添加新值到环形数组
void CMainWindow::addFilteredValue(float value) {
    // 使用互斥锁保证线程安全
    std::lock_guard<recursive_mutex> lock(acceMutex);

    // 将新值写入当前写入位置
    acce[writeIndex] = value;

    // 更新写入索引，实现环形缓冲（模1000循环）
    writeIndex = (writeIndex + 1) % 1000;

    // 如果写入索引回到0，说明数组已写满一圈
    if (writeIndex == 0) isFull = true;
}
void CMainWindow::addFilteredValue1(float value) {
    // 使用互斥锁保证线程安全
    std::lock_guard<recursive_mutex> lock(acceMutex);

    // 将新值写入当前写入位置
    acce1[writeIndex1] = value;

    // 更新写入索引，实现环形缓冲（模1000循环）
    writeIndex1 = (writeIndex1 + 1) % 1000;

    // 如果写入索引回到0，说明数组已写满一圈
    if (writeIndex1 == 0) isFull = true;
}
// 获取数组副本（线程安全）
std::array<float, 1000> CMainWindow::getAccelerationData() const {
    // 使用互斥锁保证线程安全
    std::lock_guard<std::recursive_mutex> lock(acceMutex);

    if (isFull) {
        // 数组已满情况：重新排序为时间顺序
        std::array<float, 1000> result;

        // 将环形数组中较新的数据（writeIndex到末尾）复制到结果数组开头
        auto newDataSize = acce.size() - writeIndex;
        std::copy(acce.begin() + writeIndex, acce.end(), result.begin());

        // 将环形数组中较旧的数据（开头到writeIndex）复制到结果数组剩余部分
        std::copy(acce.begin(), acce.begin() + writeIndex,
                  result.begin() + newDataSize);

        return result;
    } else {
        // 数组未满情况：前面部分填充0
        std::array<float, 1000> result{}; // 初始化为全0

        // 将有效数据复制到结果数组的开头部分（更合理的方式）
        std::copy(acce.begin(), acce.begin() + writeIndex, result.begin());

        return result;
    }
}


void CMainWindow::process_data()
{

    std::array<float, 1000> accelerationData;
    for (int i = 0; i < 1000; i++) {
        accelerationData[i] = acce[i];
    }

  //  qDebug() << "accelerationData的第一个值为：" << accelerationData[0];

    //
    QList<qreal> accelList;
    accelList.reserve(1000);  // 预分配空间
    for (const auto& value : accelerationData) {
        accelList.append(static_cast<qreal>(value));
    }

    // 处理
    SignalProcessor processor;
    auto result = processor.compute(accelList, 1000);
    double averdiff=processor.Average(diff);
    processor.data_keep(averdiff, "averdiff");
    qDebug() <<"diff的均值为："<<averdiff;
    qDebug() << "加速度（m/s2）---峰值（绝对值较大的那个）:" << result.accStats.peak
             << "   均方根RMS:" << result.accStats.rms
             << "   峰峰值P-P:" << result.accStats.peak2peak;
    SignalProcessor::data_keep(result.accStats.rms, "acc-rms");
    qDebug() << "速 度（mm/s）---峰值（绝对值较大的那个）:" << result.velStats.peak*1000
             << "   均方根RMS:" << result.velStats.rms*1000
             << "   双峰值P-P:" << result.velStats.peak2peak;//result.velStats.peak2peak*1000
    SignalProcessor::data_keep(result.velStats.rms*1000, "velocity-rms");
    qDebug() << "位 移mm---单峰值（绝对值较大的那个）:" << result.disStats.peak*1000
             << "   RMS计算峰峰值:" << result.disStats.rms*1000*2*1.414
             << "   原始计算峰峰值P-P:" << result.disStats.peak2peak*1000;
    qDebug() << "信号主频率: " << result.dominantFreq << " Hz" << "转速: " << result.dominantFreq*60 << "rpm" ;
    double averdis =result.disStats.rms*2000*1.414;
//    double averdis=processor.Average(rawdis);
    processor.data_keep(averdis, "averdis");
    SignalProcessor::data_keep( result.dominantFreq, "Freq");
    qDebug() <<"--------------------------积分法分界线--------------------------";

    // 使用 std::copy 进行复制
    //std::copy(accelerationData.begin(), accelerationData.end(), fft_array);

    //下面两行代码的意思是将频率取整赋给cycle_num，再将cycle_num乘以600后除以frequency，再取整赋给num。
    // this->frequency = result.dominantFreq;
    // int cycle_num = (int)(this->frequency);
    // if (frequency<1){
    //     frequency=1;
    // }
    // Num = (int)(cycle_num * 600 / this->frequency);

    // //这里是手动计算rms值
    // float sumAi0 = 0;
    // for(int i = 0; i < Num; i++)//num用在这里了
    // {
    //     sumAi0 += accelerationData  [i+400] * accelerationData  [i+400];//从第400到1000的平方和。
    // }
    // float rmsAi0 = qSqrt(sumAi0 / Num);//qSqrt(): 这是 Qt 提供的平方根函数，用于计算参数的平方根。
    // float velAi0;
    // float ampAi0;
    // float amprmsAi0;
    // // M_PI是π的意思，根号2一般是正弦的有效值。
    // //double omega = 2 * M_PI * this->frequency;  // 角频率
    // double omega = 2 * M_PI * 14.1667* 14.1667;  // 角频率
    // velAi0 = rmsAi0 / omega * 1.414;  //速度
    // amprmsAi0 = result.accStats.rms / omega ;
    // qDebug() <<"公式ifm使用的加速度："<<result.accStats.rms;
/*    double amp_ifm=amprmsAi0/2;
    ampAi0 = rmsAi0 / (omega * omega) * 1.414; */ // 加速度RMS值转换为位移峰值
    // // qDebug() <<"加速度rms的值为："<<rmsAi0;
    // qDebug() <<"公式ifm位移一半："<<amp_ifm*1000;
    // qDebug() <<"公式ifm位移："<<amprmsAi0;
    // qDebug() <<"--------------------------公式法分界线--------------------------";
}
