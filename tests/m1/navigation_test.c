#include "layout.h"
#include "board_fixture.h"

// Fixed test pages keep navigation tests independent of the current design. This test
// only exercises core_fsm's page-agnostic navigation mechanics (bounds checking,
// held-contact cancellation on an external event, display failure lockout), so a
// second page is just "not Home" - it is not meant to model the real Diagnostics page.
enum { SECOND_PAGE = 1 };
const uint8_t designed_font[128][5] = {{0}};
static const widget_t home[] = {
    {.kind = W_BUTTON,
     .w = 44,
     .h = 44,
     .scale = 1,
     .text = "",
     .param = -1,
     .event = -1,
     .target = SECOND_PAGE},
    {.kind = W_BUTTON,
     .x = 60,
     .w = 44,
     .h = 44,
     .scale = 1,
     .text = "",
     .param = -1,
     .event = -1,
     .target = 99},
};
static const widget_t second[] = {
    {.kind = W_BUTTON,
     .w = 44,
     .h = 44,
     .scale = 1,
     .text = "",
     .param = -1,
     .event = -1,
     .target = CORE_PAGE_HOME},
};
const page_t designed_pages[] = {{0x1234, 2, home}, {0x5678, 1, second}};
const unsigned designed_page_count = 2;

static esp_err_t navigate(unsigned page)
{
    return core_fsm_dispatch((core_event_t){.type = CORE_EVENT_NAVIGATE, .page = page});
}

int main(void)
{
    core_fsm_init();
    assert(navigate(CORE_PAGE_HOME) == ESP_ERR_INVALID_STATE);
    front_user_init();
    poll(0, 0, 0);
    assert(core_fsm_page() == CORE_PAGE_HOME && screen[100][100] == 0x1234);

    // Polling the service alone reports intent and must never commit a transition.
    unsigned destination = 99;
    point = (touch_point_t){.fingers = 1, .x = 15, .y = 15};
    assert(designed_ui_poll(&destination) == UI_NONE);
    point.fingers = 0;
    assert(designed_ui_poll(&destination) == UI_NAVIGATE);
    assert(destination == SECOND_PAGE && core_fsm_page() == CORE_PAGE_HOME);
    assert(screen[100][100] == 0x1234);

    press(70, 20);
    assert(core_fsm_page() == CORE_PAGE_HOME && screen[100][100] == 0x1234);
    press(20, 20);
    assert(core_fsm_page() == SECOND_PAGE && screen[100][100] == 0x5678);
    assert(navigate(99) == ESP_ERR_INVALID_ARG);
    assert(core_fsm_page() == SECOND_PAGE);
    press(20, 20);
    assert(core_fsm_page() == CORE_PAGE_HOME && screen[100][100] == 0x1234);

    // A core event during a press must cancel that contact.
    poll(1, 20, 20);
    assert(navigate(SECOND_PAGE) == ESP_OK);
    poll(0, 0, 0);
    assert(core_fsm_page() == SECOND_PAGE && screen[100][100] == 0x5678);
    assert(!commits && !commands);
    fail_spi = true;
    press(20, 20);
    assert(!param_diag_read().display_ok);
    assert(navigate(SECOND_PAGE) == ESP_ERR_INVALID_STATE);
    puts("PASS: core-owned navigation, rejected links, external events and held contact");
}
