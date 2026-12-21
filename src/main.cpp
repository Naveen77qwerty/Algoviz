#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <thread>

#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/loop.hpp>
#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/terminal.hpp>

#include "core/catalog.hpp"
#include "core/input.hpp"
#include "core/player.hpp"
#include "ui/screen.hpp"

int main() {
  using namespace ftxui;
  using namespace algoviz;
  using Clock = std::chrono::steady_clock;

  const auto catalog = LoadCatalog(ALGOVIZ_SOURCE_DIR);
  if (catalog.empty()) {
    std::fprintf(stderr, "algoviz: no source files found in %s\n", ALGOVIZ_SOURCE_DIR);
    return 1;
  }

  Player player;
  InputKind kind = InputKind::Random;
  Page page = Page::Home;
  int selected = 0, open = 0, size = 24, scroll = 0;
  bool help = false, searching = false;
  std::string query;
  std::vector<std::string> source;
  std::vector<Box> rows;
  std::random_device device;

  const auto reload = [&] {
    if (catalog[open].animation)
      player.Load(catalog[open].animation->record(MakeInput(kind, size, device())));
  };
  const auto show = [&](Page next) {
    page = next;
    scroll = 0;
    player.Pause();
    if (next == Page::CSource) source = ReadLines(catalog[open].c_file);
    if (next == Page::CppSource) source = ReadLines(catalog[open].cpp_file);
  };
  const auto open_selected = [&] {
    open = selected;
    searching = false;
    query.clear();
    reload();
    show(catalog[open].animation ? Page::Animation : Page::CSource);
  };
  const auto move = [&](int by) {  // past either end wraps around
    const auto shown = Matches(catalog, searching ? query : "");
    const int size_shown = static_cast<int>(shown.size());
    if (size_shown == 0) return;
    const auto at = std::find(shown.begin(), shown.end(), selected);
    const int from = at == shown.end() ? 0 : static_cast<int>(at - shown.begin());
    selected = shown[((from + by) % size_shown + size_shown) % size_shown];
  };
  const auto search = [&] {  // the query changed: jump to the first match
    const auto shown = Matches(catalog, query);
    if (!shown.empty()) selected = shown.front();
  };

  auto app = App::Fullscreen();
  auto component = Renderer([&] {
    const auto terminal = Terminal::Size();
    return RenderScreen({catalog, selected, open, page, player, kind, source, scroll, help,
                         searching, query},
                        terminal.dimx, terminal.dimy, &rows);
  });
  component |= CatchEvent([&](Event event) {
    const auto key = [&](const char* c) { return event == Event::Character(c); };
    const bool animating = page == Page::Animation;
    const bool reading = page == Page::CSource || page == Page::CppSource;
    const int page_lines = std::max(1, Terminal::Size().dimy - 5);  // code lines on screen
    const int last_line = std::max(0, static_cast<int>(source.size()) - page_lines);
    const auto scroll_by = [&](int by) { scroll = std::clamp(scroll + by, 0, last_line); };

    if (event.is_mouse()) {
      const auto& mouse = event.mouse();
      if (mouse.button == Mouse::WheelUp || mouse.button == Mouse::WheelDown) {
        const int way = mouse.button == Mouse::WheelUp ? -1 : 1;
        if (reading && mouse.x >= kSidebarWidth) scroll_by(3 * way);  // wheel over the code
        else move(way);
      }
      else if (mouse.button == Mouse::Left && mouse.motion == Mouse::Pressed) {
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
          if (!rows[i].Contain(mouse.x, mouse.y)) continue;
          selected = i;
          open_selected();
          break;
        }
      } else {
        return false;
      }
      return true;
    }

    if (searching) {  // every letter goes into the query, q and ? included
      if (event == Event::Escape) { searching = false; query.clear(); }
      else if (event == Event::Return) { if (!Matches(catalog, query).empty()) open_selected(); }
      else if (event == Event::ArrowUp) move(-1);
      else if (event == Event::ArrowDown) move(1);
      else if (event == Event::Backspace) {
        if (!query.empty()) query.pop_back();
        search();
      } else if (event.is_character()) {
        query += event.character();
        search();
      } else {
        return false;
      }
      return true;
    }

    if (key("q") || key("Q")) app.Exit();
    else if (key("?")) help = !help;
    else if (key("/") && page != Page::Home) {
      searching = true;
      help = false;
      player.Pause();
    }
    else if (event == Event::Escape) {
      if (help) help = false;
      else show(page == Page::Library ? Page::Home : Page::Library);
    }
    else if (page == Page::Home) {
      if (event != Event::Return) return false;
      show(Page::Library);
    }
    else if (event == Event::ArrowUp || key("w")) reading ? scroll_by(-1) : move(-1);
    else if (event == Event::ArrowDown || key("s")) reading ? scroll_by(1) : move(1);
    else if (event == Event::Return) open_selected();
    else if (event == Event::Tab) {
      if (page == Page::Library) open_selected();
      if (page == Page::Animation) show(Page::CSource);
      else if (page == Page::CSource) show(Page::CppSource);
      else show(catalog[open].animation ? Page::Animation : Page::CSource);
    }
    else if (key("k") && page != Page::Library && catalog[open].animation) show(Page::Animation);
    else if (event == Event::PageDown) scroll_by(page_lines);
    else if (event == Event::PageUp) scroll_by(-page_lines);
    else if (!animating) return false;
    else if (key(" ")) player.TogglePlay();
    else if (event == Event::ArrowRight || key("d")) { player.Pause(); player.Forward(); }
    else if (event == Event::ArrowLeft || key("a")) { player.Pause(); player.Back(); }
    else if (event == Event::Home) player.ToStart();
    else if (event == Event::End) player.ToEnd();
    else if (key("r")) reload();
    else if (key("R")) player.ToStart();
    else if (key("+") || key("=")) player.Faster();
    else if (key("-")) player.Slower();
    else if (key("[")) { size = std::max(4, size - 4); reload(); }
    else if (key("]")) { size = std::min(kMaxBars, size + 4); reload(); }
    else if (key("i")) { kind = static_cast<InputKind>((static_cast<int>(kind) + 1) % 4); reload(); }
    else return false;
    return true;
  });

  Loop loop(&app, component);
  auto last = Clock::now();
  while (!loop.HasQuitted()) {
    if (!player.Playing()) {
      loop.RunOnceBlocking();  // sleeps until input, so paused costs no CPU
      last = Clock::now();
      continue;
    }
    const auto now = Clock::now();
    if (player.Advance(std::chrono::duration<double>(now - last).count())) app.PostEvent(Event::Custom);
    last = now;
    loop.RunOnce();
    std::this_thread::sleep_for(std::chrono::milliseconds(4));
  }
}
