#include "ui/chip_window.h"

#include <QEnterEvent>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>

#include <algorithm>

#include "core/chip_layout.h"

namespace screenlingo::ui {

namespace {

constexpr int kPadding = 8;
constexpr int kMinimumTextWidth = 160;
constexpr int kMaximumTextWidth = 560;
constexpr int kMarkerSize = 14;
constexpr qreal kCornerRadius = 8.0;
// No blur behind windows on GNOME, so the background is a dark, mostly opaque
// tint that keeps the text readable over anything.
const QColor kBackground{24, 24, 28, 225};
const QColor kText{245, 245, 245};
const QColor kMarker{70, 140, 255, 235};

constexpr int kTextFlags = Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop;

Size toSize(QSize size) {
    return Size{.width = size.width(), .height = size.height()};
}

}  // namespace

ChipWindow::ChipWindow(QString translation, const Rect& textBlock, ChipStyle style)
    : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
                           Qt::WindowDoesNotAcceptFocus | Qt::X11BypassWindowManagerHint),
      translation_(std::move(translation)),
      textBlock_(textBlock),
      style_(style),
      shownStyle_(style) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    applyStyle(style_);
}

void ChipWindow::setStyle(ChipStyle style) {
    style_ = style;
    applyStyle(style_);
}

void ChipWindow::paintEvent(QPaintEvent* /*event*/) {
    if (shownStyle_ == ChipStyle::Full) {
        paintFull();
    } else {
        paintMarker();
    }
}

void ChipWindow::enterEvent(QEnterEvent* /*event*/) {
    if (style_ == ChipStyle::Marker) {
        applyStyle(ChipStyle::Full);
    }
}

void ChipWindow::leaveEvent(QEvent* /*event*/) {
    if (style_ == ChipStyle::Marker) {
        applyStyle(ChipStyle::Marker);
    }
}

// A full chip lets clicks through to the window below; a marker has to take
// the pointer so it can expand on hover, and stays expanded until it leaves.
void ChipWindow::applyStyle(ChipStyle shownStyle) {
    shownStyle_ = shownStyle;
    setClickThrough(style_ == ChipStyle::Full);
    const QSize size = shownStyle == ChipStyle::Full ? fullSize() : QSize{kMarkerSize, kMarkerSize};
    const auto placed = placeChip(textBlock_, toSize(size),
                                  Rect{.x = screenArea().x(),
                                       .y = screenArea().y(),
                                       .width = screenArea().width(),
                                       .height = screenArea().height()});
    setGeometry(placed.x, placed.y, placed.width, placed.height);
    update();
}

// Changing a window flag hides a visible window, so it is shown again.
void ChipWindow::setClickThrough(bool clickThrough) {
    if (windowFlags().testFlag(Qt::WindowTransparentForInput) == clickThrough) {
        return;
    }
    const bool wasVisible = isVisible();
    setAttribute(Qt::WA_TransparentForMouseEvents, clickThrough);
    setWindowFlag(Qt::WindowTransparentForInput, clickThrough);
    if (wasVisible) {
        show();
    }
}

QSize ChipWindow::fullSize() const {
    const int textWidth = std::clamp(textBlock_.width, kMinimumTextWidth, kMaximumTextWidth);
    const QRect text =
        QFontMetrics{font()}.boundingRect(QRect{0, 0, textWidth, 10000}, kTextFlags, translation_);
    return QSize{text.width() + (2 * kPadding), text.height() + (2 * kPadding)};
}

QRect ChipWindow::screenArea() const {
    const QPoint center{textBlock_.x + (textBlock_.width / 2),
                        textBlock_.y + (textBlock_.height / 2)};
    const QScreen* screen = QGuiApplication::screenAt(center);
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    return screen->geometry();
}

void ChipWindow::paintFull() {
    QPainter painter{this};
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath background;
    background.addRoundedRect(QRectF{rect()}, kCornerRadius, kCornerRadius);
    painter.fillPath(background, kBackground);
    painter.setPen(kText);
    painter.drawText(rect().adjusted(kPadding, kPadding, -kPadding, -kPadding), kTextFlags,
                     translation_);
}

void ChipWindow::paintMarker() {
    QPainter painter{this};
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(kMarker);
    painter.drawEllipse(rect().adjusted(1, 1, -1, -1));
}

}  // namespace screenlingo::ui
