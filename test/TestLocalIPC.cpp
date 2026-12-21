#include <windows.h>
#include <WeaselIPC.h>
#include <ResponseParser.h>
#include <cstdio>
#include <string>
int main() {
  weasel::Client client;
  if (!client.Connect()) return 1;
  client.StartSession();
  weasel::Status status;
  weasel::UIStyle style;
  weasel::ResponseParser first(nullptr, nullptr, &status, nullptr, &style);
  auto ok = client.GetResponseData(std::ref(first));
  printf("initial response=%d horizontal=%d max_width=%d\n", ok,
         style.layout_type==weasel::UIStyle::LAYOUT_HORIZONTAL, style.max_width);
  if (!client.Echo()) return 2;
  for (int i=0; i<100; ++i)
    if (!client.Echo()) return 3;
  // A separate TSF session, never emit physical keys or commit test words.
  if (!status.ascii_mode) {
    weasel::Context ctx;
    for(char ch:std::string("dayuyanmoxing")) {
      if (!client.ProcessKeyEvent(weasel::KeyEvent(ch,0))) return 4;
      ctx.clear();
      weasel::ResponseParser response(nullptr,&ctx,&status,nullptr,&style);
      if (!client.GetResponseData(std::ref(response))) return 5;
    }
    printf("candidates=%zu first_is_expected=%d\n", ctx.cinfo.candies.size(),
           !ctx.cinfo.candies.empty() && ctx.cinfo.candies.front().str==L"大语言模型");
    client.ClearComposition();
  }
  client.Disconnect();
  return ok ? 0 : 6;
}
