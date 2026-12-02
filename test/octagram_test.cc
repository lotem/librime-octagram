#include <algorithm>
#include <cstring>
#include <gtest/gtest.h>
#include <rime/config.h>
#include <rime/gear/grammar.h>
#include "gram_db.h"
#include "gram_encoding.h"
#include "rime_octagram_api.h"

namespace rime {
namespace {

constexpr char kLanguage[] = "octagram_exact_query_test";
constexpr char kLongKey[] = u8"你在那里等我一会儿";

const RimeOctagramApi* GetOctagramApi() {
  const auto* module = rime_get_api()->find_module("octagram");
  if (!RIME_PROVIDED(module, get_api))
    return nullptr;
  const auto* api = reinterpret_cast<RimeOctagramApi*>(module->get_api());
  return RIME_API_AVAILABLE(api, query_exact) ? api : nullptr;
}

class OctagramTest : public testing::Test {
 protected:
  void SetUp() override {
    RIME_STRUCT(RimeTraits, traits);
    traits.shared_data_dir = traits.user_data_dir = ".";
    RIME_MODULE_LIST(modules, "default", "octagram");
    traits.modules = modules;
    rime_get_api()->initialize(&traits);
    api_ = GetOctagramApi();
    ASSERT_TRUE(api_);

    vector<pair<string, double>> keys{
        {grammar::encode(u8"亏欠了我"), 1.0},
        {grammar::encode(u8"钱了我"), 50000.0},
        {grammar::encode(u8"你在那里"), 5000.0},
        {grammar::encode(kLongKey), 1000.0},
    };
    std::sort(keys.begin(), keys.end());
    GramDb db(path(string(kLanguage) + ".gram"));
    ASSERT_TRUE(db.Build(keys));
    ASSERT_TRUE(db.Save());
  }

  void TearDown() override { rime_get_api()->finalize(); }

  the<Grammar> LoadModel() {
    Config config;
    config.SetString("grammar/language", kLanguage);
    auto* component = Grammar::Require("grammar");
    return the<Grammar>(component ? component->Create(&config) : nullptr);
  }

  RimeOctagramExactResult Query(const char* text, double* weight = nullptr) {
    return api_->query_exact(kLanguage, text, std::strlen(text), weight);
  }

  const RimeOctagramApi* api_ = nullptr;
};

TEST_F(OctagramTest, ReportsWhetherTheModelIsLoaded) {
  double weight = -1.0;
  EXPECT_EQ(kRimeOctagramModelUnavailable, Query(u8"亏欠了我", &weight));
  EXPECT_EQ(-1.0, weight);
  const auto grammar = LoadModel();
  ASSERT_TRUE(grammar);
  EXPECT_EQ(kRimeOctagramMatch, Query(u8"亏欠了我", &weight));
  EXPECT_EQ(0.0, weight);
}

TEST_F(OctagramTest, RequiresTheWholeKey) {
  const auto grammar = LoadModel();
  ASSERT_TRUE(grammar);

  EXPECT_GT(grammar->Query(u8"亏钱", u8"了我", false), -12.0);
  EXPECT_EQ(kRimeOctagramMatch, Query(u8"钱了我"));
  double weight = -1.0;
  EXPECT_EQ(kRimeOctagramNoMatch, Query(u8"亏钱了我", &weight));
  EXPECT_EQ(-1.0, weight);
  EXPECT_EQ(kRimeOctagramNoMatch, Query(u8"你在那"));
  EXPECT_EQ(kRimeOctagramMatch, Query(u8"你在那里", &weight));
  EXPECT_DOUBLE_EQ(8.5171, weight);
  EXPECT_EQ(kRimeOctagramNoMatch, Query(u8"你在那里等我一会"));
  EXPECT_EQ(kRimeOctagramMatch, Query(kLongKey));
  EXPECT_EQ(kRimeOctagramNoMatch, Query(u8"你在那里等我一会儿吧"));
  EXPECT_EQ(kRimeOctagramNoMatch, Query(""));
  EXPECT_EQ(kRimeOctagramNoMatch, Query("\xe4\xbd"));
}

}  // namespace
}  // namespace rime

int main(int argc, char** argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
