#include "cli/command_line.h"

#include <gtest/gtest.h>

#include <vector>

namespace screenlingo::cli {
namespace {

const std::filesystem::path kDefaultModels{"/default/models"};

Options parse(const std::vector<std::string_view>& arguments) {
    Options defaults;
    defaults.modelDirectory = kDefaultModels;
    defaults.targetLanguage = "de";
    return parseCommandLine(arguments, defaults);
}

TEST(CommandLineTest, UsesDefaultsWhenOnlyAnImageIsGiven) {
    const auto options = parse({"page.png"});

    EXPECT_EQ(options.image, "page.png");
    EXPECT_EQ(options.modelDirectory, kDefaultModels);
    EXPECT_EQ(options.ocrModel, "script/Latin");
    EXPECT_EQ(options.targetLanguage, "de");
}

TEST(CommandLineTest, AcceptsOptionsBeforeOrAfterTheImage) {
    const auto options =
        parse({"--models", "/m", "page.png", "--ocr-model", "script/Greek", "--target", "fr"});

    EXPECT_EQ(options.image, "page.png");
    EXPECT_EQ(options.modelDirectory, "/m");
    EXPECT_EQ(options.ocrModel, "script/Greek");
    EXPECT_EQ(options.targetLanguage, "fr");
}

TEST(CommandLineTest, RejectsMissingImage) {
    EXPECT_THROW((void)parse({"--models", "/m"}), UsageError);
}

TEST(CommandLineTest, RejectsSecondImage) {
    EXPECT_THROW((void)parse({"a.png", "b.png"}), UsageError);
}

TEST(CommandLineTest, RejectsOptionWithoutValue) {
    EXPECT_THROW((void)parse({"page.png", "--models"}), UsageError);
}

TEST(CommandLineTest, RejectsUnknownOption) {
    EXPECT_THROW((void)parse({"--colour", "page.png"}), UsageError);
}

TEST(CommandLineTest, RecognizesBothHelpSpellings) {
    const std::vector<std::string_view> shortForm{"-h"};
    const std::vector<std::string_view> longForm{"page.png", "--help"};
    const std::vector<std::string_view> neither{"page.png"};

    EXPECT_TRUE(wantsHelp(shortForm));
    EXPECT_TRUE(wantsHelp(longForm));
    EXPECT_FALSE(wantsHelp(neither));
}

}  // namespace
}  // namespace screenlingo::cli
