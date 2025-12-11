#ifndef _CRAWDATAWIDGET_H_
#define _CRAWDATAWIDGET_H_

#include <QWidget>

class CRawDataWidget : public QWidget
{
public:
	CRawDataWidget(QWidget* parent);

	void setRawData(const QPolygonF& rawData);
	void setMargins(int left, int right, int top, int bottom);

	virtual QSize minimumSizeHint() const override;

protected:
	virtual void paintEvent(QPaintEvent* event) override;

private:
	QPointF m_maxGainPoint;
	QPointF m_minGainPoint;
	int xMarginLeft = 8;
	int xMarginRight = 8;
	int yMarginTop = 8;
	int yMarginBottom = 30;

	QPolygonF m_poly;
};





#endif // _CRAWDATAWIDGET_H_

