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

constexpr int FONT_PIXEL_SIZE = 21;
constexpr int PADDING = 8;
constexpr int MINIMUM_TEXT_WIDTH = 160;
constexpr int MAXIMUM_TEXT_WIDTH = 560;
constexpr int TALLEST_TEXT = 10000;
constexpr qreal CORNER_RADIUS = 8.0;
// Sizes above are for a monitor at 100 % scale. Qt usually scales for the
// monitor itself and reports 96 here; where its scaling is turned off (Windows)
// the real DPI comes through and the chip is scaled by hand.
constexpr qreal UNSCALED_DPI = 96.0;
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
    scaleFor(*QGuiApplication::primaryScreen());
}

void ChipWindow::showTranslation(const QString& translation, const Rect& textBlock) {
    translation_ = translation;
    textBlock_ = textBlock;
    const QScreen& screen = screenAround(textBlock);
    scaleFor(screen);
    const QSize size = sizeFor(translation);
    const auto placed = placeChip(textBlock, Size{.width = size.width(), .height = size.height()},
                                  toRect(screen.geometry()));
    setGeometry(placed.x, placed.y, placed.width, placed.height);
    update();
    show();
}

void ChipWindow::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter{this};
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath background;
    const qreal radius = CORNER_RADIUS * scale_;
    background.addRoundedRect(QRectF{rect()}, radius, radius);
    painter.fillPath(background, BACKGROUND_COLOR);
    painter.setPen(TEXT_COLOR);
    const int padding = scaled(PADDING);
    painter.drawText(rect().adjusted(padding, padding, -padding, -padding), TEXT_FLAGS,
                     translation_);
}

void ChipWindow::scaleFor(const QScreen& screen) {
    scale_ = std::max(1.0, screen.logicalDotsPerInch() / UNSCALED_DPI);
    QFont readable = font();
    readable.setPixelSize(scaled(FONT_PIXEL_SIZE));
    setFont(readable);
}

int ChipWindow::scaled(int pixels) const {
    return qRound(pixels * scale_);
}

QSize ChipWindow::sizeFor(const QString& translation) const {
    const int textWidth =
        std::clamp(textBlock_.width, scaled(MINIMUM_TEXT_WIDTH), scaled(MAXIMUM_TEXT_WIDTH));
    const QRect text = QFontMetrics{font()}.boundingRect(QRect{0, 0, textWidth, TALLEST_TEXT},
                                                         TEXT_FLAGS, translation);
    const int padding = scaled(PADDING);
    return QSize{text.width() + (2 * padding), text.height() + (2 * padding)};
}

const QScreen& ChipWindow::screenAround(const Rect& textBlock) {
    const QPoint center{textBlock.x + (textBlock.width / 2), textBlock.y + (textBlock.height / 2)};
    const QScreen* screen = QGuiApplication::screenAt(center);
    return screen != nullptr ? *screen : *QGuiApplication::primaryScreen();
}

}  // namespace screenlingo::ui
