#include "test_paths.h"

#include <cstdlib>

namespace screenlingo::test {

std::filesystem::path fixture(std::string_view name) {
    return std::filesystem::path{SCREENLINGO_TEST_DATA_DIR} / name;
}

std::filesystem::path modelDirectory() {
    const char* overridden =
        std::getenv("SCREENLINGO_MODELS_DIR");  // NOLINT(concurrency-mt-unsafe)
    return overridden != nullptr ? std::filesystem::path{overridden}
                                 : std::filesystem::path{SCREENLINGO_TEST_MODELS_DIR};
}

}  // namespace screenlingo::test
