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

constexpr int FONT_PIXEL_SIZE = 16;
constexpr int PADDING = 8;
constexpr int MINIMUM_TEXT_WIDTH = 160;
constexpr int MAXIMUM_TEXT_WIDTH = 560;
constexpr int TALLEST_TEXT = 10000;
constexpr qreal CORNER_RADIUS = 8.0;
// No blur behind windows on GNOME, so the background is a dark, mostly opaque
// tint that keeps the text readable over anything.
const QColor BACKGROUND_COLOR{24, 24, 28, 225};
const QColor TEXT_COLOR{245, 245, 245};

constexpr int TEXT_FLAGS = Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop;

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
    QFont readable = font();
    readable.setPixelSize(FONT_PIXEL_SIZE);
    setFont(readable);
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
    background.addRoundedRect(QRectF{rect()}, CORNER_RADIUS, CORNER_RADIUS);
    painter.fillPath(background, BACKGROUND_COLOR);
    painter.setPen(TEXT_COLOR);
    painter.drawText(rect().adjusted(PADDING, PADDING, -PADDING, -PADDING), TEXT_FLAGS,
                     translation_);
}

QSize ChipWindow::sizeFor(const QString& translation) const {
    const int textWidth = std::clamp(textBlock_.width, MINIMUM_TEXT_WIDTH, MAXIMUM_TEXT_WIDTH);
    const QRect text = QFontMetrics{font()}.boundingRect(QRect{0, 0, textWidth, TALLEST_TEXT},
                                                         TEXT_FLAGS, translation);
    return QSize{text.width() + (2 * PADDING), text.height() + (2 * PADDING)};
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
