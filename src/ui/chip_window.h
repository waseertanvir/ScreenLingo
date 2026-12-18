#pragma once

#include <QScreen>
#include <QString>
#include <QWidget>

#include "core/geometry.h"

namespace screenlingo::ui {

// A frameless, translucent, always-on-top window showing one translation next
// to the text block it belongs to. Clicks pass through it.
class ChipWindow final : public QWidget {
public:
    ChipWindow();

    // Shows the translation of the given block, moving the chip next to it.
    void showTranslation(const QString& translation, const Rect& textBlock);

    [[nodiscard]] const Rect& textBlock() const { return textBlock_; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void scaleFor(const QScreen& screen);
    [[nodiscard]] int scaled(int pixels) const;
    [[nodiscard]] QSize sizeFor(const QString& translation) const;
    [[nodiscard]] static const QScreen& screenAround(const Rect& textBlock);

    QString translation_;
    Rect textBlock_;
    qreal scale_ = 1.0;
};

}  // namespace screenlingo::ui
