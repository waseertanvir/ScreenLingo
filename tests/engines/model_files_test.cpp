#include "engines/bergamot/model_files.h"

#include <gtest/gtest.h>

#include <fstream>

namespace screenlingo::bergamot {
namespace {

class ModelCatalogTest : public ::testing::Test {
protected:
    void SetUp() override {
        root_ = std::filesystem::path{::testing::TempDir()} /
                ::testing::UnitTest::GetInstance()->current_test_info()->name();
        std::filesystem::remove_all(root_);
    }

    void TearDown() override { std::filesystem::remove_all(root_); }

    void createFile(const std::filesystem::path& relativePath) const {
        const auto path = root_ / relativePath;
        std::filesystem::create_directories(path.parent_path());
        std::ofstream{path} << "x";
    }

    void createCompleteModel(const std::string& folder, const std::string& pairCode) const {
        createFile(folder + "/model." + pairCode + ".intgemm.alphas.bin");
        createFile(folder + "/lex.50.50." + pairCode + ".s2t.bin");
        createFile(folder + "/vocab." + pairCode + ".spm");
    }

    [[nodiscard]] const std::filesystem::path& root() const { return root_; }

private:
    std::filesystem::path root_;
};

TEST_F(ModelCatalogTest, FindsTheFilesOfAnInstalledPair) {
    createCompleteModel("de-en", "deen");

    const auto files = ModelCatalog{root()}.find({.source = "de", .target = "en"});

    ASSERT_TRUE(files.has_value());
    EXPECT_EQ(files->model.filename(), "model.deen.intgemm.alphas.bin");
    EXPECT_EQ(files->shortlist.filename(), "lex.50.50.deen.s2t.bin");
    EXPECT_EQ(files->vocabulary.filename(), "vocab.deen.spm");
}

TEST_F(ModelCatalogTest, IgnoresIncompleteModelFolders) {
    createFile("fr-en/model.fren.intgemm.alphas.bin");

    EXPECT_FALSE(ModelCatalog{root()}.find({.source = "fr", .target = "en"}).has_value());
}

TEST_F(ModelCatalogTest, DoesNotOfferPairsThatAreNotInstalled) {
    createCompleteModel("de-en", "deen");

    EXPECT_FALSE(ModelCatalog{root()}.find({.source = "en", .target = "de"}).has_value());
}

TEST_F(ModelCatalogTest, AcceptsAMissingDirectory) {
    EXPECT_FALSE(ModelCatalog{root() / "absent"}.find({.source = "de", .target = "en"}));
}

}  // namespace
}  // namespace screenlingo::bergamot
