#include "gram_db.h"
#include "octagram.h"
#include "rime_octagram_api.h"
#include <rime/common.h>
#include <rime/registry.h>
#include <rime/setup.h>  // for rime::LoadModules in RIME_REGISTER_MODULE_GROUP
#include <rime_api.h>

static void rime_grammar_initialize() {
  using namespace rime;

  LOG(INFO) << "registering components from module 'grammar'.";
  Registry& r = Registry::instance();
  r.Register("grammar", new OctagramComponent);
}

static void rime_grammar_finalize() {}

RIME_REGISTER_MODULE(grammar)

static void rime_octagram_initialize() {
  RIME_MODULE_LIST(modules, "grammar");
  rime::LoadModules(modules);
}

static void rime_octagram_finalize() {}

static RimeOctagramExactResult rime_octagram_query_exact(const char* language,
                                                        const char* text,
                                                        size_t length,
                                                        double* weight) {
  using namespace rime;
  auto* component =
      dynamic_cast<OctagramComponent*>(Registry::instance().Find("grammar"));
  const auto* db = component && language ? component->FindLoadedDb(language)
                                         : nullptr;
  if (!db)
    return kRimeOctagramModelUnavailable;
  const int value = db->LookupExact(text, length);
  if (value < 0)
    return kRimeOctagramNoMatch;
  if (weight)
    *weight = value / GramDb::kValueScale;
  return kRimeOctagramMatch;
}

static RimeCustomApi* rime_octagram_get_api() {
  static RimeOctagramApi api = [] {
    RIME_STRUCT(RimeOctagramApi, api);
    api.query_exact = rime_octagram_query_exact;
    return api;
  }();
  return reinterpret_cast<RimeCustomApi*>(&api);
}

RIME_REGISTER_CUSTOM_MODULE(octagram) {
  module->get_api = rime_octagram_get_api;
}
