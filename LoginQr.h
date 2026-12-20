#pragma once
#include <QImage>
// Only locate the three finder patterns. Never decode the sign-in ticket.
QImage loginQr(const QImage &frame,const QRectF &panel);
