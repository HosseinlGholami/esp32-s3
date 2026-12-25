#include "layout.h"
#include "board_fixture.h"
#include "wifi_draft.h"
#include "ota_draft.h"

// Exercises the real generated pages (components/service/ui/generated/layout.c), not a
// fixed test fixture, since the keyboard overlay and the Connection page's text-field
// splice are specific to that generated layout's widget order (see designed_ui.c's
// CONNECTION_PAGE/HOME_CHART_INDEX/SETTINGS_MENU_PAGE constants). Page order: Home(0),
// Settings menu(1), Connection(2), Update Rate(3), Diagnostics(4).

extern unsigned wifi_connect_calls;
extern char wifi_last_ssid[33];
extern char wifi_last_password[64];

// A left swipe: finger down, drag left past the threshold, release - distinct from
// press() which taps at one point.
static void swipe_left(int x, int y, int dx)
{
    poll(1, x, y);
    poll(1, x - dx, y);
    poll(0, 0, 0);
}

int main(void)
{
    core_fsm_init();
    assert(param_set_string(PARAM_WIFI_SSID, "Lab") == ESP_OK);
    assert(param_set_string(PARAM_WIFI_PASSWORD, "sample-key") == ESP_OK);
    front_user_init();
    poll(0, 0, 0);
    assert(core_fsm_page() == CORE_PAGE_HOME);

    // A short drag that doesn't cross the swipe threshold is just a cancelled tap.
    swipe_left(200, 100, 30);
    assert(core_fsm_page() == CORE_PAGE_HOME);

    // A left swipe past the threshold opens the Settings menu.
    swipe_left(200, 100, 80);
    assert(core_fsm_page() == CORE_PAGE_SETTINGS);

    // Settings menu -> Connection (button at x=10..230, y=80..144).
    press(100, 110);
    assert(core_fsm_page() == CORE_PAGE_CONNECTION);

    unsigned before_scan = commits;
    press(195, 72); // Scan, then refresh and select the strongest mixed-case name.
    press(208, 300);
    press(115, 59);
    assert(!strcmp(wifi_draft_get()->ssid, "MiXeD"));
    assert(!wifi_draft_get()->password[0]);
    press(195, 72);
    press(115, 104);
    assert(!strcmp(wifi_draft_get()->ssid, "Guest"));
    press(195, 72);
    press(24, 300); // Back preserves the draft.
    assert(!strcmp(wifi_draft_get()->ssid, "Guest"));
    assert(!wifi_connect_calls && commits == before_scan);
    press(60, 290); // Cancel restores saved fields.
    assert(!strcmp(wifi_draft_get()->ssid, "Lab"));
    assert(wifi_draft_get()->password[0]);

    // Tap the SSID placeholder (x=10..164, y=62..88) to open the keyboard. The field
    // preloads with the current value (test fixture "Lab"), so clear it with
    // Backspace before typing "aS". Absolute key coordinates are KEYBOARD_Y (164) +
    // the key's local y. Row 1 (a,s,d,f,g,h,j,k,l,-) is local y 24-48 -> absolute
    // 188-212, 'a' at x=0-24, 's' at x=24-48; shift is local y 96-128, x=0-48 ->
    // absolute 260-292; backspace is x=144-240, same row; Done is x=120-240,y=292-320.
    press(50, 75);
    press(192, 276); // backspace x3 to clear "Lab"
    press(192, 276);
    press(192, 276);
    press(12, 200);  // 'a', unshifted -> lowercase
    press(24, 270);  // shift toggle
    press(36, 200);  // 's', shifted -> uppercase
    press(180, 302); // DONE
    assert(strcmp(wifi_draft_get()->ssid, "aS") == 0);

    // Password placeholder (x=10..230, y=106..132); clear the preloaded default
    // ("sample-key", 10 chars), type one char, Done.
    press(50, 119);
    for (int i = 0; i < 10; ++i)
        press(192, 276);
    press(12, 200);
    press(180, 302);
    assert(strcmp(wifi_draft_get()->password, "a") == 0);

    // OTA URL placeholder (x=10..230, y=152..178); type one char, Done.
    press(50, 165);
    press(12, 200); // 'a'
    press(180, 302);
    assert(strcmp(ota_draft_get()->url, "a") == 0);

    // OTA server placeholder (x=10..230, y=198..224); type one char, Done.
    press(50, 211);
    press(12, 200); // 'a'
    press(180, 302);
    assert(strcmp(ota_draft_get()->server, "a") == 0);

    // Save (x=122..230, y=270..310): commits all four fields and starts a connect
    // attempt. The OTA fields have no connect/download side effect.
    unsigned commits_before = commits;
    press(176, 290);
    assert(commits >= commits_before + 4);
    assert(wifi_connect_calls == 1);
    assert(strcmp(wifi_last_ssid, "aS") == 0);
    assert(strcmp(wifi_last_password, "a") == 0);

    // Back to the Settings menu, back into Connection: both drafts reload from the
    // now-persisted values.
    press(35, 15); // "< BACK" (x=0..70, y=0..28)
    assert(core_fsm_page() == CORE_PAGE_SETTINGS);
    press(100, 110);
    assert(core_fsm_page() == CORE_PAGE_CONNECTION);
    assert(strcmp(wifi_draft_get()->ssid, "aS") == 0);
    assert(strcmp(ota_draft_get()->url, "a") == 0);
    assert(!wifi_draft_get()->dirty && !ota_draft_get()->dirty);

    // Edit again but Cancel: nothing is committed or connected, and re-entering the
    // page (which reloads both drafts) discards the unsaved edit.
    press(50, 75);
    press(12, 200); // 'a' -> appends to "aS", not yet saved
    press(180, 302);
    assert(strcmp(wifi_draft_get()->ssid, "aSa") == 0);
    unsigned commits_before_cancel = commits;
    press(60, 290); // CANCEL (x=10..118, y=270..310)
    assert(commits == commits_before_cancel);
    assert(wifi_connect_calls == 1); // no new connect attempt from Cancel
    press(35, 15);
    press(100, 110);
    assert(strcmp(wifi_draft_get()->ssid, "aS") == 0);

    press(195, 72);
    press(150, 300); // Next
    press(90, 300);  // Previous
    press(150, 300);
    press(115, 59);  // First row on page two
    assert(!strcmp(wifi_draft_get()->ssid, "Guest-2"));
    assert(wifi_connect_calls == 1);
    press(176, 290);
    assert(wifi_connect_calls == 2 && !strcmp(wifi_last_ssid, "Guest-2"));
    assert(!wifi_last_password[0]);

    // Settings menu -> Update Rate (button at x=10..230, y=152..216).
    press(35, 15); // back to Settings menu first
    press(100, 180);
    assert(core_fsm_page() == CORE_PAGE_UPDATE_RATE);

    // Default poll interval is 60s; step up and down by the 15s step (clamped 15..600).
    int16_t rate;
    assert(param_get_int16(PARAM_MARKET_POLL_S, &rate) == ESP_OK && rate == 60);
    press(203, 167); // + button (x=176..230, y=140..194)
    assert(param_get_int16(PARAM_MARKET_POLL_S, &rate) == ESP_OK && rate == 75);
    press(37, 167); // - button (x=10..64, y=140..194)
    press(37, 167);
    assert(param_get_int16(PARAM_MARKET_POLL_S, &rate) == ESP_OK && rate == 45);

    // Settings menu -> Diagnostics (button at x=10..230, y=224..288); its back button
    // returns to the Settings menu, not Home.
    press(50, 20); // "< BACK" on Update Rate (x=0..100, y=0..36)
    assert(core_fsm_page() == CORE_PAGE_SETTINGS);
    press(100, 250);
    assert(core_fsm_page() == CORE_PAGE_DIAGNOSTICS);
    press(120, 20); // "< SETTINGS" (x=48..192, y=0..44)
    assert(core_fsm_page() == CORE_PAGE_SETTINGS);

    puts("PASS: swipe-to-settings, menu navigation, Wi-Fi scan, paging, selection, cancel, save, connection fields, update rate, diagnostics");
}
