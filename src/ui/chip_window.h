#pragma once

#include <QString>
#include <QWidget>

#include <cstdint>

#include "core/geometry.h"

namespace screenlingo::ui {

enum class ChipStyle : std::uint8_t {
    Full,    // the whole translation; clicks pass through
    Marker,  // a small dot that expands while the pointer is over it
};

// One frameless, translucent, always-on-top window showing a translation
// next to the text block it belongs to.
class ChipWindow final : public QWidget {
public:
    ChipWindow(QString translation, const Rect& textBlock, ChipStyle style);

    [[nodiscard]] const Rect& textBlock() const { return textBlock_; }
    [[nodiscard]] const QString& translation() const { return translation_; }

    void setStyle(ChipStyle style);

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void applyStyle(ChipStyle shownStyle);
    void setClickThrough(bool clickThrough);
    [[nodiscard]] QSize fullSize() const;
    [[nodiscard]] QRect screenArea() const;
    void paintFull();
    void paintMarker();

    QString translation_;
    Rect textBlock_;
    ChipStyle style_;
    ChipStyle shownStyle_;
};

}  // namespace screenlingo::ui
