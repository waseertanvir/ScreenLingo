#include "engines/leptonica/image_file.h"

#include <leptonica/allheaders.h>

#include <memory>
#include <span>
#include <stdexcept>

namespace screenlingo::leptonica {

namespace {

constexpr std::uint8_t OPAQUE_ALPHA = 255;

struct PixDeleter {
    void operator()(Pix* pix) const { pixDestroy(&pix); }
};
using PixHandle = std::unique_ptr<Pix, PixDeleter>;

PixHandle readPix(const std::filesystem::path& path) {
    // Leptonica prints informational notes about format conversions; errors
    // surface as the exception below instead.
    setMsgSeverity(L_SEVERITY_ERROR);
    PixHandle pix{pixRead(path.string().c_str())};
    if (!pix) {
        throw std::runtime_error("cannot read image " + path.string());
    }
    return pix;
}

PixHandle convertToRgb(Pix& pix) {
    PixHandle rgb{pixConvertTo32(&pix)};
    if (!rgb) {
        throw std::runtime_error("cannot convert image to RGB");
    }
    return rgb;
}

Rgba toRgba(l_uint32 word) {
    l_int32 red = 0;
    l_int32 green = 0;
    l_int32 blue = 0;
    extractRGBValues(word, &red, &green, &blue);
    return Rgba{.red = static_cast<std::uint8_t>(red),
                .green = static_cast<std::uint8_t>(green),
                .blue = static_cast<std::uint8_t>(blue),
                .alpha = OPAQUE_ALPHA};
}

Image copyToImage(Pix& rgb) {
    const int width = pixGetWidth(&rgb);
    const int height = pixGetHeight(&rgb);
    const auto wordsPerLine = static_cast<std::size_t>(pixGetWpl(&rgb));
    const std::span<const l_uint32> words{pixGetData(&rgb),
                                          wordsPerLine * static_cast<std::size_t>(height)};
    Image image{width, height};
    for (int y = 0; y < height; ++y) {
        const auto line = words.subspan(static_cast<std::size_t>(y) * wordsPerLine);
        for (int x = 0; x < width; ++x) {
            image.setPixel(x, y, toRgba(line[static_cast<std::size_t>(x)]));
        }
    }
    return image;
}

}  // namespace

Image loadImageFile(const std::filesystem::path& path) {
    const auto pix = readPix(path);
    const auto rgb = convertToRgb(*pix);
    return copyToImage(*rgb);
}

}  // namespace screenlingo::leptonica
