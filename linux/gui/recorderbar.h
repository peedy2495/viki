#pragma once
#include "messages.h"
#include <array>

// Non-activating controls keep the insertion target in the other application.
class RecorderBar final : public QWidget {
    struct Sample {
        float level;
        bool fullScale;
        QColor color() const {
            return fullScale ? QColor("#ef4444") : QColor("#d8d8d8");
        }
    };
    std::array<Sample, 30> history{};
    QString status;
    QPoint offset;
    bool manualMove = false;

    QToolButton *button(const QString &key) {
        auto b = new QToolButton(this);
        b->setFocusPolicy(Qt::NoFocus);
        b->setFixedSize(40, 40);
        b->setToolTip(message(key));
        b->setAccessibleName(message(key));
        b->setIconSize({26, 26});
        b->setStyleSheet("QToolButton { border:none; border-radius:20px; background:transparent; }"
                         "QToolButton:hover { background:rgba(255,255,255,28); }"
                         "QToolButton:pressed { background:rgba(0,0,0,60); }");
        return b;
    }
    enum Symbol { Mic, Gear, Close };
    static QIcon icon(Symbol symbol, bool active = false) {
        QPixmap pix(78, 78);
        pix.fill(Qt::transparent);
        QPainter p(&pix);
        p.scale(3, 3);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(active ? QColor("#ff514f") : QColor("#ffffff"), 2.1, Qt::SolidLine,
                      Qt::RoundCap, Qt::RoundJoin));
        if (symbol == Mic) {
            if (active)
                p.setBrush(p.pen().color());
            p.drawRoundedRect(QRectF(9, 2, 8, 14), 4, 4);
            p.drawArc(QRectF(5, 4, 16, 16), 180 * 16, 180 * 16);
            p.drawLine(13, 20, 13, 24);
        } else if (symbol == Gear) {
            p.translate(13, 13);
            QPainterPath tooth;
            tooth.moveTo(-4.25, -7.36);
            tooth.cubicTo(-2.2, -8.54, -3.7, -11.2, -1.6, -11.2);
            tooth.lineTo(1.6, -11.2);
            tooth.cubicTo(3.7, -11.2, 2.2, -8.54, 4.25, -7.36);
            QPainterPath gear;
            for (int i = 0; i < 6; ++i)
                gear.connectPath(QTransform().rotate(i * 60).map(tooth));
            gear.closeSubpath();
            p.drawPath(gear);
            p.drawEllipse(QPointF(0, 0), 3.6, 3.6);
        } else {
            p.drawLine(6, 6, 20, 20);
            p.drawLine(6, 20, 20, 6);
        }
        p.end();
        pix.setDevicePixelRatio(3);
        return QIcon(pix);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#c1c3c6"), 1.5));
        p.setBrush(QColor("#37383c"));
        p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 26, 26);
        QRect area(54, 5, width() - 150, 44);
        if (!status.isEmpty()) {
            p.setPen(QColor("#fafafa"));
            p.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, status);
            return;
        }
        if (!mic->isChecked())
            return;
        for (int i = 0; i < int(history.size()); ++i) {
            const auto x = area.x() + 3 + i * 6;
            const auto h = .25 + history[i].level * 15;
            p.setPen(QPen(history[i].color(), 3.8, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(x, 27 - h), QPointF(x, 27 + h));
        }
    }
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() != Qt::LeftButton)
            return;
        offset = e->globalPosition().toPoint() - pos();
        manualMove = !windowHandle()->startSystemMove();
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (manualMove && (e->buttons() & Qt::LeftButton))
            move(e->globalPosition().toPoint() - offset);
    }

  public:
    QToolButton *mic = button("gui.record"), *settings = button("gui.settings"),
                *quit = button("gui.quit");
    RecorderBar()
        : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
                               Qt::WindowDoesNotAcceptFocus) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setWindowTitle("VIKI");
        setFixedSize(330, 54);
        mic->move(7, 7);
        mic->setCheckable(true);
        settings->move(239, 7);
        settings->setIcon(icon(Gear));
        quit->move(281, 7);
        quit->setIcon(icon(Close));
        setActive(false);
        const auto bounds = screen()->availableGeometry();
        move(bounds.center().x() - width() / 2, bounds.top() + 24);
    }
    void setActive(bool on) {
        mic->setChecked(on);
        mic->setIcon(icon(Mic, on));
        mic->setAccessibleName(message(on ? "gui.stop" : "gui.record"));
        setStatus({});
    }
    void setStatus(const QString &key) {
        history.fill({});
        const auto detail = key.isEmpty() ? QString() : message(key);
        status = key == "gui.live-no-field" ? message("gui.live-paused") : detail;
        mic->setToolTip(detail.isEmpty() ? mic->accessibleName()
                                         : detail + " · " + mic->accessibleName());
        setAccessibleDescription(detail);
        update();
    }
    void sample(float level, bool fullScale) {
        if (!mic->isChecked() || !status.isEmpty())
            return;
        std::move(history.begin() + 1, history.end(), history.begin());
        history.back() = {level, fullScale};
        update();
    }
};
