#include <QtCore>
#include <QtGui>
#include "CRawDataWidget.h"


/* CRawDataWidget::CRawDataWidget
* ----------------------------------------------------------------------------
*/
CRawDataWidget::CRawDataWidget(QWidget* parent) : QWidget(parent)
{
	xMarginLeft = 30;
	xMarginRight = 8;
	yMarginTop = 8;
	yMarginBottom = QFontMetrics(font()).height() + 5 + 5;

	m_maxGainPoint = QPointF(-1, -1);
	m_minGainPoint = QPointF(-1, -1);
}

/* CRawDataWidget::setRawData
* ----------------------------------------------------------------------------
*/
void CRawDataWidget::setRawData(const QPolygonF& rawData)
{
	m_poly = rawData;

	if (!m_poly.isEmpty())
	{
		m_maxGainPoint = m_poly.first();
		m_minGainPoint = m_poly.first();

		for (const auto& p : m_poly)
		{
			if (p.y() > m_maxGainPoint.y())
			{
				m_maxGainPoint = p;
			}

			if (p.y() < m_minGainPoint.y())
			{
				m_minGainPoint = p;
			}
		}
	}

	update();
}

/* CRawDataWidget::setMargins
 * ----------------------------------------------------------------------------
 */
void CRawDataWidget::setMargins(int left, int right, int top, int bottom)
{
	xMarginLeft = left;
	xMarginRight = right;
	yMarginTop = top;
	yMarginBottom = bottom;

	update();
}

/* CRawDataWidget::minimumSizeHint
* ----------------------------------------------------------------------------
*/
QSize CRawDataWidget::minimumSizeHint() const
{
	return QSize(xMarginLeft + 300 + xMarginRight, yMarginTop + 50 + yMarginBottom);
}

/* CRawDataWidget::paintEvent
* ----------------------------------------------------------------------------
*/
void CRawDataWidget::paintEvent(QPaintEvent* )
{
	const int yZeroLine = yMarginTop + (height() - (yMarginTop + yMarginBottom)) / 2;

	QPen coordinatePen(QColor(140, 140, 140), 0, Qt::SolidLine);
	QPen coordinatePenDetails(QColor(239, 228, 176), 0, Qt::SolidLine);

	QPainter painter(this);
	painter.save();

	// -- background
	QLinearGradient linearGrad(QPointF(0, 0), QPointF(0, height()/2));
	linearGrad.setColorAt(0, QColor(70, 70, 70));
	linearGrad.setColorAt(1, QColor(10, 10, 10));

	painter.fillRect(0, 0, width(), height(), linearGrad);

	// -- coordinate rect
	QRect coordinateRect(xMarginLeft, yMarginTop, width() - xMarginLeft - xMarginRight, height() - yMarginTop - yMarginBottom);
	painter.setPen(coordinatePen);
	painter.drawRect(coordinateRect);

	// horizontal lines: only the zero-line
	painter.drawLine(QPointF(xMarginLeft, yZeroLine), QPointF(width() - xMarginRight, yZeroLine));
	painter.restore();

	// -- draw curve
	if (m_poly.size() > 1)
	{
		const qreal xScale = qreal(width() - xMarginLeft - xMarginRight) / 1000000;		// 1 second (100000 usec) visible
		const qreal yScale = -1;

		painter.setClipRect(coordinateRect);
		painter.scale(xScale, yScale);
		painter.translate(-m_poly.first().x(), -yZeroLine);
		painter.setPen(QPen(QColor(230, 90, 0), 0, Qt::SolidLine));
		painter.drawPolyline(m_poly);
	}
}
