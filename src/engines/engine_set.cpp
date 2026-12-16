#include "engines/engine_set.h"

#include "engines/bergamot/translator_factory.h"

namespace screenlingo {

EngineSet::EngineSet(const EngineSettings& settings)
    : ocr_({.directory = settings.modelDirectory / "tesseract", .name = settings.ocrModel}),
      translator_(bergamot::makeTranslator(settings.modelDirectory)),
      blockTranslator_(detector_, *translator_, settings.translation) {}

}  // namespace screenlingo
