#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "engines/bergamot/translator_factory.h"
#include "test_paths.h"

namespace screenlingo::bergamot {
namespace {

const LanguagePair GERMAN_TO_ENGLISH{.source = "de", .target = "en"};

class TranslatorImplTest : public ::testing::Test {
protected:
    void SetUp() override {
        translator_ = makeTranslator(test::modelDirectory());
        if (!translator_->supports(GERMAN_TO_ENGLISH)) {
            GTEST_SKIP() << "German model missing; run scripts/setup_models.cmake -DONLY=de";
        }
    }

    Translator& translator() { return *translator_; }

private:
    std::unique_ptr<Translator> translator_;
};

TEST_F(TranslatorImplTest, TranslatesABatchInOrder) {
    const std::vector<std::string> texts{"Guten Morgen.", "Das Fenster ist geschlossen."};

    const auto translations = translator().translate(texts, GERMAN_TO_ENGLISH, std::stop_token{});

    ASSERT_EQ(translations.size(), 2U);
    EXPECT_EQ(translations[0], "Good morning.");
    EXPECT_EQ(translations[1], "The window is closed.");
}

TEST_F(TranslatorImplTest, DoesNotOfferPairsWithoutAModel) {
    EXPECT_FALSE(translator().supports({.source = "xx", .target = "en"}));
}

TEST_F(TranslatorImplTest, ReturnsNothingWhenStopWasRequested) {
    const std::vector<std::string> texts{"Guten Morgen."};
    std::stop_source stopSource;  // NOLINT(misc-const-correctness)
    stopSource.request_stop();

    EXPECT_TRUE(translator().translate(texts, GERMAN_TO_ENGLISH, stopSource.get_token()).empty());
}

}  // namespace
}  // namespace screenlingo::bergamot
