#include "ui/chip_window.h"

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
constexpr int kTallestText = 10000;
constexpr qreal kCornerRadius = 8.0;
// No blur behind windows on GNOME, so the background is a dark, mostly opaque
// tint that keeps the text readable over anything.
const QColor kBackground{24, 24, 28, 225};
const QColor kText{245, 245, 245};

constexpr int kTextFlags = Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop;

Rect toRect(const QRect& rect) {
    return Rect{.x = rect.x(), .y = rect.y(), .width = rect.width(), .height = rect.height()};
}

}  // namespace

ChipWindow::ChipWindow()
    : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
                           Qt::WindowDoesNotAcceptFocus | Qt::X11BypassWindowManagerHint |
                           Qt::WindowTransparentForInput) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void ChipWindow::showTranslation(const QString& translation, const Rect& textBlock) {
    translation_ = translation;
    textBlock_ = textBlock;
    const QSize size = sizeFor(translation);
    const auto placed = placeChip(textBlock, Size{.width = size.width(), .height = size.height()},
                                  screenAround(textBlock));
    setGeometry(placed.x, placed.y, placed.width, placed.height);
    update();
    show();
}

void ChipWindow::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter{this};
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath background;
    background.addRoundedRect(QRectF{rect()}, kCornerRadius, kCornerRadius);
    painter.fillPath(background, kBackground);
    painter.setPen(kText);
    painter.drawText(rect().adjusted(kPadding, kPadding, -kPadding, -kPadding), kTextFlags,
                     translation_);
}

QSize ChipWindow::sizeFor(const QString& translation) const {
    const int textWidth = std::clamp(textBlock_.width, kMinimumTextWidth, kMaximumTextWidth);
    const QRect text = QFontMetrics{font()}.boundingRect(QRect{0, 0, textWidth, kTallestText},
                                                         kTextFlags, translation);
    return QSize{text.width() + (2 * kPadding), text.height() + (2 * kPadding)};
}

Rect ChipWindow::screenAround(const Rect& textBlock) {
    const QPoint center{textBlock.x + (textBlock.width / 2), textBlock.y + (textBlock.height / 2)};
    const QScreen* screen = QGuiApplication::screenAt(center);
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    return toRect(screen->geometry());
}

}  // namespace screenlingo::ui
