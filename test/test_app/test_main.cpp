// Ablaufsteuerung (Dashboard): Start, Zeichnen und Abrufen mit Fake-Uhr/-Anzeige/-Abrufer.

#include <unity.h>

#include "../support/Fakes.h"
#include "app/Dashboard.h"
#include "ui/Screen.h"

using namespace dash;

void setUp() {}
void tearDown() {}

// Sa 21.11.2026 18:45:00 MEZ (= 17:45 UTC)
static const time_t T0 = 1795283100;
static const time_t kBootSeconds = 5;  // Uhr vor NTP: Sekunden seit Boot

struct App {
  explicit App(time_t start) : clock(start), sleeper(clock) {}
  fake::Clock clock;
  fake::Network network;
  fake::Fetcher fetcher;
  fake::Display display;
  fake::Sleeper sleeper;
  Screen screen;
  Dashboard dashboard{clock, network, fetcher, display, screen, sleeper, 5};

  int normalFetches() const {
    int n = 0;
    for (bool force : fetcher.calls)
      if (!force) n++;
    return n;
  }
};

// ====================================================================== start()

void test_start_without_network_does_not_wait_or_fetch() {
  App app(kBootSeconds);
  app.network.connected = false;
  app.dashboard.start();
  TEST_ASSERT_EQUAL(1, app.network.ensureCalls);
  TEST_ASSERT_EQUAL(0, (int)app.sleeper.totalMs);
  TEST_ASSERT_EQUAL(0, (int)app.fetcher.calls.size());
}

void test_start_waits_for_ntp_then_forces_fetch() {
  App app(kBootSeconds);
  int sleeps = 0;
  app.sleeper.onSleep = [&] {
    if (++sleeps == 3) app.clock.set(T0);  // NTP nach 750 ms
  };
  app.dashboard.start();
  TEST_ASSERT_EQUAL(750, (int)app.sleeper.totalMs);
  TEST_ASSERT_EQUAL(1, (int)app.fetcher.calls.size());
  TEST_ASSERT_TRUE(app.fetcher.calls[0]);  // force
}

void test_start_gives_up_waiting_after_ten_seconds() {
  App app(kBootSeconds);
  app.dashboard.start();
  TEST_ASSERT_EQUAL(10000, (int)app.sleeper.totalMs);
  TEST_ASSERT_EQUAL(1, (int)app.fetcher.calls.size());
  TEST_ASSERT_TRUE(app.fetcher.calls[0]);
}

void test_start_with_valid_time_does_not_wait() {
  App app(T0);
  app.dashboard.start();
  TEST_ASSERT_EQUAL(0, (int)app.sleeper.totalMs);
  TEST_ASSERT_EQUAL(1, (int)app.fetcher.calls.size());
}

// ====================================================================== tick(): Zeichnen

void test_first_tick_draws_even_without_valid_time() {
  App app(kBootSeconds);
  app.dashboard.tick();
  TEST_ASSERT_EQUAL(1, (int)app.display.shown.size());
  TEST_ASSERT_FALSE(app.display.shown[0].timeValid);
  app.clock.advance(1);
  app.dashboard.tick();
  TEST_ASSERT_EQUAL(1, (int)app.display.shown.size());
}

void test_redraws_as_soon_as_time_becomes_valid() {
  App app(kBootSeconds);
  app.dashboard.tick();
  app.clock.set(T0 + 2 * 60);  // 18:47, keine 5-Minuten-Marke
  app.dashboard.tick();
  TEST_ASSERT_EQUAL(2, (int)app.display.shown.size());
  TEST_ASSERT_TRUE(app.display.shown[1].timeValid);
  TEST_ASSERT_EQUAL(47, app.display.shown[1].local.tm_min);
}

void test_ntp_sync_during_first_refresh_still_triggers_redraw() {
  // Regression R1-01: Der Refresh dauert ~15-20 s; wird die Zeit waehrenddessen gueltig,
  // wurde trotzdem "Warte auf Zeit" gezeichnet und muss sofort ersetzt werden.
  App app(kBootSeconds);
  app.display.onShow = [&] {
    if (app.display.shown.size() == 1) app.clock.set(T0 + 2 * 60 + 18);
  };
  app.dashboard.tick();
  TEST_ASSERT_FALSE(app.display.shown[0].timeValid);
  app.clock.advance(1);
  app.dashboard.tick();
  TEST_ASSERT_EQUAL(2, (int)app.display.shown.size());
  TEST_ASSERT_TRUE(app.display.shown[1].timeValid);
  app.clock.advance(1);
  app.dashboard.tick();
  TEST_ASSERT_EQUAL(2, (int)app.display.shown.size());
}

void test_aligned_redraws_once_per_interval() {
  App app(T0);  // 18:45:00
  for (int s = 0; s < 16 * 60; s++) {  // 16 Minuten, loop() ca. jede Sekunde
    app.dashboard.tick();
    app.clock.advance(1);
  }
  TEST_ASSERT_EQUAL(4, (int)app.display.shown.size());
  const int expected[] = {45, 50, 55, 0};
  for (int i = 0; i < 4; i++) {
    TEST_ASSERT_EQUAL(expected[i], app.display.shown[i].local.tm_min);
    TEST_ASSERT_EQUAL(0, app.display.shown[i].local.tm_sec);
    TEST_ASSERT_TRUE(app.display.shown[i].timeValid);
  }
}

void test_draw_uses_local_time_of_tick() {
  App app(T0 + 3 * 60 + 7);  // 18:48:07
  app.dashboard.tick();
  TEST_ASSERT_EQUAL(18, app.display.shown[0].local.tm_hour);
  TEST_ASSERT_EQUAL(48, app.display.shown[0].local.tm_min);
}

// ====================================================================== tick(): Abrufen

void test_fetches_only_in_seconds_20_to_49() {
  App app(T0 + 60);  // 18:46:00
  for (int s = 0; s < 60; s++) {
    app.dashboard.tick();
    app.clock.advance(1);
  }
  TEST_ASSERT_EQUAL(30, app.normalFetches());
  TEST_ASSERT_EQUAL(30, (int)app.fetcher.calls.size());  // tick() erzwingt nie
}

void test_fetch_window_is_checked_after_the_refresh() {
  App app(T0 + 60);  // 18:46:00
  app.display.onShow = [&] { app.clock.advance(25); };  // Refresh dauert 25 s
  app.dashboard.tick();
  TEST_ASSERT_EQUAL(1, (int)app.display.shown.size());
  TEST_ASSERT_EQUAL(1, app.normalFetches());
}

void test_no_fetch_right_after_aligned_refresh_outside_window() {
  App app(T0 + 60 + 40);  // 18:46:40
  app.display.onShow = [&] { app.clock.advance(18); };  // endet 18:46:58
  app.dashboard.tick();
  TEST_ASSERT_EQUAL(0, app.normalFetches());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_start_without_network_does_not_wait_or_fetch);
  RUN_TEST(test_start_waits_for_ntp_then_forces_fetch);
  RUN_TEST(test_start_gives_up_waiting_after_ten_seconds);
  RUN_TEST(test_start_with_valid_time_does_not_wait);
  RUN_TEST(test_first_tick_draws_even_without_valid_time);
  RUN_TEST(test_redraws_as_soon_as_time_becomes_valid);
  RUN_TEST(test_ntp_sync_during_first_refresh_still_triggers_redraw);
  RUN_TEST(test_aligned_redraws_once_per_interval);
  RUN_TEST(test_draw_uses_local_time_of_tick);
  RUN_TEST(test_fetches_only_in_seconds_20_to_49);
  RUN_TEST(test_fetch_window_is_checked_after_the_refresh);
  RUN_TEST(test_no_fetch_right_after_aligned_refresh_outside_window);
  return UNITY_END();
}
