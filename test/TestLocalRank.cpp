// Only use a disposable user directory. The test selects words and commits them.
#include <windows.h>
#include <rime_api.h>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

int main(int argc, char** argv) {
  if (argc < 4 || !std::filesystem::exists(std::filesystem::path(argv[2]) / ".test-only"))
    return 2;
  auto api = rime_get_api();
  RIME_STRUCT(RimeTraits, traits);
  traits.shared_data_dir = argv[1];
  traits.prebuilt_data_dir = argv[1];
  traits.user_data_dir = argv[2];
  traits.distribution_code_name = "Weasel";
  traits.distribution_version = "0.18.0.0";
  traits.app_name = "rime.weasel.localtest";
  traits.log_dir = argv[2];
  traits.min_log_level = 2;
  api->setup(&traits);
  api->initialize(nullptr);
  printf("Rime %s\n", api->get_version());
  if (std::string(argv[3]) == "deploy") {
    api->deployer_initialize(&traits);
    bool ok = api->deploy();
    api->finalize();
    return ok ? 0 : 3;
  }
  auto id = api->create_session();
  if (!id || !api->select_schema(id, "luna_pinyin_simp"))
    return 4;
  api->set_option(id, "ascii_mode", false);
  auto lookup = [&](std::string keys, std::string select = "") {
    api->clear_composition(id);
    for (char ch : keys)
      api->process_key(id, ch, 0);
    RimeCandidateListIterator it = {};
    std::vector<std::string> results;
    if (api->candidate_list_begin(id, &it)) {
      while (results.size() < (select=="好" ? 1u : 40u) && api->candidate_list_next(&it))
        results.emplace_back(it.candidate.text);
      api->candidate_list_end(&it);
    }
    if (select.empty()) {
      printf("%s:", keys.c_str());
      for(size_t i=0; i<std::min<size_t>(results.size(), 7); ++i)
        printf(" %s", results[i].c_str());
      puts("");
    } else {
      auto pos = std::find(results.begin(), results.end(), select);
      if(pos == results.end() || !api->select_candidate(id, pos-results.begin()))
        exit(5);
      RIME_STRUCT(RimeCommit, commit);
      if(!api->get_commit(id, &commit) || commit.text != select)
        exit(6);
      api->free_commit(&commit);
    }
    return results;
  };
  if (std::string(argv[3]) == "learn") {
    auto words=lookup("shishi");
    if(words.size()<4)return 7;
    std::string common=words[2], recent=words[3];
    for(int i=0;i<5;++i)lookup("shishi", common);
    // Let the default time decay outweigh the older choices.
    for(int i=0;i<420;++i)lookup("hao", "好");
    lookup("shishi",recent);
    printf("5x %s vs 1x %s\n",common.c_str(),recent.c_str());
    auto sorted=lookup("shishi");
    if(sorted.size()<2 || sorted[0]!=common || sorted[1]!=recent) {
      api->destroy_session(id);
      api->finalize();
      return 8;
    }
  } else {
    for(int n=3;n<argc;n++)lookup(argv[n]);
  }
  api->clear_composition(id);
  api->destroy_session(id);
  api->finalize();
  return 0;
}
