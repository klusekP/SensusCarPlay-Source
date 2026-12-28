"""The app's icon: a play sign in an open ring, with a plus. Drawn here, no file of Apple's is used."""
from PySide6.QtCore import QPointF, QRectF, Qt
from PySide6.QtGui import QColor, QImage, QLinearGradient, QPainter, QPainterPath, QPen

# The part of the picture that is drawn on, as in Homebrew's icons (122 of 176, edges included). The rest is clear.
SHARE = 120/176


def draw(size):
    n = 1024
    image = QImage(n, n, QImage.Format_ARGB32_Premultiplied)
    image.fill(0)
    p = QPainter(image)
    p.setRenderHint(QPainter.Antialiasing)
    p.translate(n/2, n/2)
    p.scale(n*SHARE/100, n*SHARE/100)          # from here on the icon is -50 to 50
    # Dark and calm, as the car's own tiles are: a light green square shone at night. Only the plus has a colour.
    ground = QLinearGradient(0, -50, 0, 50)
    ground.setColorAt(0, QColor('#36424b'))
    ground.setColorAt(1, QColor('#1c242a'))
    p.setPen(QPen(QColor(255, 255, 255, 38), 1.4))
    p.setBrush(ground)
    p.drawRoundedRect(QRectF(-49.3, -49.3, 98.6, 98.6), 24, 24)
    light = QColor('#d3dce1')
    # the ring, open where the plus is
    p.setBrush(Qt.NoBrush)
    p.setPen(QPen(light, 6, Qt.SolidLine, Qt.RoundCap))
    p.drawArc(QRectF(-34, -34, 64, 64), 0, 270*16)
    play = QPainterPath(QPointF(-10, -13.5))
    play.lineTo(12.5, -2)
    play.lineTo(-10, 9.5)
    play.closeSubpath()
    p.setPen(QPen(light, 5, Qt.SolidLine, Qt.RoundCap, Qt.RoundJoin))
    p.setBrush(light)
    p.drawPath(play)
    p.setPen(QPen(QColor('#62b89b'), 7, Qt.SolidLine, Qt.RoundCap))
    p.drawLine(QPointF(25, 14), QPointF(25, 36))
    p.drawLine(QPointF(14, 25), QPointF(36, 25))
    p.end()
    # in halves, so that small sizes stay smooth
    while image.width() >= 2*size:
        image = image.scaled(image.width()//2, image.width()//2, Qt.IgnoreAspectRatio, Qt.SmoothTransformation)
    return image.scaled(size, size, Qt.IgnoreAspectRatio, Qt.SmoothTransformation).convertToFormat(QImage.Format_ARGB32)
