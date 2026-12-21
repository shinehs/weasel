#include <windows.h>
#include <rime_api.h>
#include <rime_levers_api.h>
#include <cstdio>
#include <filesystem>
#include <set>
#include <string>
#include <RimeWithWeasel.h>
#include <WeaselStyleColor.h>

int main(int argc, char** argv) {
  if (argc < 3 ||
      !std::filesystem::exists(std::filesystem::path(argv[2]) / ".test-only"))
    return 2;
  auto api = rime_get_api();
  RIME_STRUCT(RimeTraits, traits);
  traits.shared_data_dir = argv[1];
  traits.prebuilt_data_dir = argv[1];
  traits.user_data_dir = argv[2];
  traits.app_name = "rime.weasel.themestest";
  traits.log_dir = argv[2];
  traits.min_log_level = 2;
  api->setup(&traits);
  api->deployer_initialize(&traits);
  if (!api->deploy_config_file("weasel.yaml", "config_version"))
    return 3;
  auto module = api->find_module("levers");
  if (!module || !module->get_api)
    return 4;
  auto levers = reinterpret_cast<RimeLeversApi*>(module->get_api());
  if (!levers)
    return 4;
  auto settings =
      levers->custom_settings_init("weasel", "Weasel::UIStyleSettings");
  if (!settings || !levers->load_settings(settings))
    return 4;
  RimeConfig config{};
  if (!levers->settings_get_config(settings, &config))
    return 5;
  RimeConfigIterator it{};
  if (!api->config_begin_map(&it, &config, "preset_color_schemes"))
    return 6;
  int total = 0, added = 0;
  std::set<std::string> names;
  while (api->config_next(&it)) {
    std::string path(it.path);
    auto value = [&](const char* key) {
      const char* p =
          api->config_get_cstring(&config, (path + "/" + key).c_str());
      return std::string(p ? p : "");
    };
    if (!value("name").empty())
      ++total;
    if (std::string(it.key).find("shine_") != 0)
      continue;
    if (value("color_format") != "argb" || value("name").empty())
      return 7;
    ++added;
    names.insert(value("name"));
    weasel::UIStyle preview;
    LoadWeaselUIStyle(&config, preview, true, it.key);
    int fields = 0;
    for (auto key : weasel::GetColorKeys()) {
      const auto s = value(key);
      unsigned int color;
      if (s.empty())
        continue;
      ++fields;
      auto actual = weasel::GetStyleColorField(preview, key);
      if (!weasel::ParseColorValue(s, weasel::COLOR_ARGB, &color) || !actual ||
          static_cast<unsigned int>(*actual) != color) {
        printf("invalid preview: %s/%s\n", it.key, key);
        return 8;
      }
    }
    if (fields != 14)
      return 8;
    printf("%s %s %s\n", it.key, value("name").c_str(),
           value("hilited_candidate_back_color").c_str());
  }
  api->config_end(&it);
  const auto active = api->config_get_cstring(&config, "style/color_scheme");
  printf("total=%d new=%zu active=%s\n", total, names.size(),
         active ? active : "");
  if (argc == 4) {
    if (!levers->customize_string(settings, "style/color_scheme", argv[3]) ||
        !levers->save_settings(settings))
      return 9;
  }
  levers->custom_settings_destroy(settings);
  api->finalize();
  return added == 16 && names.size() == 16 && total >= 52 ? 0 : 10;
}
