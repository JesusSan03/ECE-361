/* Project 6 unit tests. Run one group at a time so the test script can
 * count passes and failures, even when a test fails with an assert. */
#include "aux.h"
#include "calendar.h"
#include "fsm.h"
#include "iom361_r4.h"
#include "report.h"
#include "scenario.h"
#include "sensor.h"
#include "status.h"
#include "store.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static record_t make_record(time_t when, float temp, float humidity) {
    record_t r = {{when, temp, humidity}, IDLE, 0};
    return r;
}

static void test_sensor(void) {
    int rc = 1;
    uint32_t *base = iom361_initialize(2, 3, &rc);
    assert(base && rc == 0);
    reading_t reading;
    _iom361_set_sensor1(0, 90);
    assert(sensor_read(base, 12, &reading) == 0);
    assert(reading.timestamp == 12 && reading.temp_c == 0.0f && reading.humidity == 90.0f);
    _iom361_set_sensor1(100, 50);
    assert(sensor_read(base, 13, &reading) == 0);
    assert(reading.temp_c == 100.0f && reading.humidity == 50.0f);
    _iom361_set_sensor1(18, 89.9f);
    assert(sensor_read(base, 14, &reading) == 0 && reading.humidity == 89.9f);
    assert(sensor_read(NULL, 14, &reading) == -1);
    assert(sensor_read(base, 14, NULL) == -1);
}

static void test_fsm(void) {
    fsm_t f;
    fsm_init(&f);
    assert(f.state == IDLE && f.zone == 0);
    for (int state = 0; state < STATE_COUNT; ++state)
        for (int event = 0; event < EVENT_COUNT; ++event)
            assert(fsm_transition((state_t)state, (event_t)event) != NULL);
    assert(fsm_transition(STATE_COUNT, EVENT_NONE) == NULL);
    assert(fsm_choose_event(&f, 1000, 1, 1) == EVENT_NONE); /* rain beats START */
    assert(fsm_choose_event(&f, 1000, 1, 0) == EVENT_START);
    fsm_step(&f, EVENT_START, 1000);
    assert(f.state == ZONE_ACTIVE && f.zone == 1);
    assert(fsm_choose_event(&f, 1119, 0, 0) == EVENT_NONE);
    assert(fsm_choose_event(&f, 1119, 1, 0) == EVENT_NONE); /* ignore extra START */
    assert(fsm_choose_event(&f, 1120, 0, 1) == EVENT_RAIN_ON); /* rain beats timer */
    fsm_step(&f, EVENT_RAIN_ON, 1120);
    assert(f.state == RAIN_HOLD && f.resume_zone == 1);
    assert(fsm_choose_event(&f, 1130, 1, 1) == EVENT_NONE);
    assert(fsm_choose_event(&f, 1130, 0, 0) == EVENT_RAIN_OFF);
    fsm_step(&f, EVENT_RAIN_OFF, 1130);
    assert(f.state == ZONE_ACTIVE && f.zone == 1 && f.phase_start == 1130);
    assert(fsm_choose_event(&f, 1249, 0, 0) == EVENT_NONE);
    assert(fsm_choose_event(&f, 1250, 0, 0) == EVENT_WATER_DONE);
    fsm_step(&f, EVENT_WATER_DONE, 1250);
    assert(f.state == SOAK);
    assert(fsm_choose_event(&f, 1309, 0, 0) == EVENT_NONE);
    assert(fsm_choose_event(&f, 1310, 0, 0) == EVENT_SOAK_DONE);
    fsm_step(&f, EVENT_SOAK_DONE, 1310);
    assert(f.state == ZONE_ACTIVE && f.zone == 2);
    fsm_step(&f, EVENT_WATER_DONE, 1430);
    fsm_step(&f, EVENT_RAIN_ON, 1431); /* rain during soak starts next zone after rain */
    assert(f.state == RAIN_HOLD && f.resume_zone == 3);
    fsm_step(&f, EVENT_RAIN_OFF, 1440);
    assert(f.zone == 3 && f.phase_start == 1440);
    fsm_step(&f, EVENT_RAIN_ON, 1450);
    fsm_step(&f, EVENT_RAIN_OFF, 1460);
    assert(f.phase_start == 1460); /* repeated rain starts zone over */
    assert(fsm_choose_event(&f, 1580, 0, 0) == EVENT_LAST_ZONE_DONE);
    fsm_step(&f, EVENT_LAST_ZONE_DONE, 1580);
    assert(f.state == IDLE && f.zone == 0);
}

static void test_status(void) {
    for (unsigned s = 0; s < 4; ++s)
        for (unsigned z = 0; z < 4; ++z)
            for (unsigned leds = 0; leds < 8; ++leds) {
                uint32_t word = status_pack(s, leds, z);
                unsigned ds = 100, dl = 100, dz = 100;
                status_unpack(word, &ds, &dl, &dz);
                assert(ds == s && dl == leds && dz == z);
                assert((word & ~127u) == 0); /* no extra bits */
            }
    assert(get_field(0xffffffffu, 0, 32) == 0xffffffffu);
    assert(set_field(0, 0, 32, 0x12345678u) == 0x12345678u);
}

static void test_compare(void) {
    record_t a = make_record(10, 20, 60);
    record_t b = make_record(20, 20, 60);
    record_t c = make_record(10, 30, 90);
    assert(record_compare(&a, &b) < 0);
    assert(record_compare(&b, &a) > 0);
    assert(record_compare(&a, &c) == 0); /* key is only the timestamp */
}

static int visits;
static time_t last_key;
static void check_order(const record_t *r, void *arg) {
    (void)arg;
    if (visits) assert(r->reading.timestamp > last_key);
    last_key = r->reading.timestamp;
    ++visits;
}
static void test_store(void) {
    store_t *tree = store_create();
    assert(tree && store_count(tree) == 0 && store_height(tree) == 0);
    assert(store_find(tree, 10) == NULL);
    visits = 0;
    store_walk(tree, check_order, NULL);
    assert(visits == 0);
    record_t one = make_record(1, 20, 60);
    record_t two = make_record(2, 20, 60);
    assert(store_insert(tree, &one) == 0);
    assert(store_count(tree) == 1 && store_height(tree) == 1);
    assert(store_insert(tree, &two) == 0);
    assert(store_count(tree) == 2 && store_height(tree) == 2);
    assert(store_insert(tree, &one) == -1); /* no duplicate timestamps */
    for (int i = 3; i <= 100; ++i) {
        record_t r = make_record(i, 20, 60);
        assert(store_insert(tree, &r) == 0);
    }
    assert(store_count(tree) == 100);
    assert(store_height(tree) >= 7 && store_height(tree) <= 9); /* no long chain */
    for (int i = 1; i <= 100; ++i)
        assert(store_find(tree, (time_t)i)->reading.timestamp == i);
    assert(store_find(tree, 101) == NULL);
    visits = 0;
    store_walk(tree, check_order, NULL);
    assert(visits == 100);
    /* This is the HW8 problem: thousands of keys arriving in order. */
    for (int i = 101; i <= 2000; ++i) {
        record_t r = make_record(i, 20, 60);
        assert(store_insert(tree, &r) == 0);
    }
    assert(store_count(tree) == 2000 && store_height(tree) <= 16);
    assert(store_insert(NULL, &one) == -1 && store_insert(tree, NULL) == -1);
    store_destroy(tree);
    tree = store_create();
    assert(tree);
    store_destroy(tree); /* empty tree is safe */
    store_destroy(NULL);
}

static void test_aux(void) {
    aux_t *buffer = aux_create();
    assert(buffer && aux_count(buffer) == 0 && !aux_is_full(buffer));
    reading_t out;
    assert(aux_get_newest(buffer, 0, &out) == -1);
    for (int i = 0; i < 16; ++i) {
        reading_t r = {i, 18.0f, 60.0f};
        assert(aux_add(buffer, &r) == 0);
    }
    assert(aux_count(buffer) == 16 && aux_is_full(buffer));
    for (int i = 16; i < 20; ++i) {
        reading_t r = {i, 18.0f, 60.0f};
        assert(aux_add(buffer, &r) == 0);
    }
    assert(aux_count(buffer) == 16);
    for (size_t i = 0; i < 16; ++i) {
        assert(aux_get_newest(buffer, i, &out) == 0);
        assert(out.timestamp == (time_t)(19 - (int)i));
        /* Reading from oldest to newest still has the correct order. */
        assert(aux_get_newest(buffer, 15 - i, &out) == 0);
        assert(out.timestamp == (time_t)(i + 4));
    }
    assert(aux_get_newest(buffer, 16, &out) == -1);
    assert(aux_get_newest(NULL, 0, &out) == -1);
    assert(aux_add(buffer, NULL) == -1);
    aux_destroy(buffer);
    aux_destroy(NULL);
}

static void check_clock(time_t t, const char *expected) {
    char text[40];
    assert(clock_format_utc(t, text, sizeof(text)) == 0);
    assert(strcmp(text, expected) == 0);
}
static void test_clock(void) {
    check_clock(1791273600, "2026-10-06 08:00:00");
    check_clock(1791273659, "2026-10-06 08:00:59");
    check_clock(1791331199, "2026-10-06 23:59:59");
    check_clock(1791331200, "2026-10-07 00:00:00");
    check_clock(1803859199, "2027-02-28 23:59:59");
    check_clock(1803859200, "2027-03-01 00:00:00");
    char tiny[2];
    assert(clock_format_utc(0, tiny, sizeof(tiny)) == -1);
    assert(clock_format_utc(0, NULL, 0) == -1);
}

static void test_report(void) {
    store_t *tree = store_create();
    assert(tree);
    FILE *f = tmpfile();
    assert(f);
    record_t r = make_record(1000, 20, 60);
    assert(store_insert(tree, &r) == 0);
    assert(report_print(f, tree, 8.0f) == 0); /* one record */
    fflush(f);
    rewind(f);
    char text[256];
    assert(fgets(text, sizeof(text), f));
    assert(strcmp(text, "No humidity anomalies.\n") == 0);
    fclose(f);
    r = make_record(1001, 20, 68);
    assert(store_insert(tree, &r) == 0); /* exactly 8: not anomaly */
    r = make_record(1002, 20, 76.1f);
    assert(store_insert(tree, &r) == 0); /* +8.1: anomaly */
    r = make_record(1003, 20, 68.1f);
    assert(store_insert(tree, &r) == 0); /* -8.0: not anomaly */
    r = make_record(1004, 20, 59);
    assert(store_insert(tree, &r) == 0); /* -9.1: anomaly */
    f = tmpfile();
    assert(f && report_print(f, tree, 8.0f) == 0);
    rewind(f);
    assert(fgets(text, sizeof(text), f));
    assert(strstr(text, "tick=2") && strstr(text, "+8.1"));
    assert(fgets(text, sizeof(text), f));
    assert(strstr(text, "tick=4") && strstr(text, "-9.1"));
    assert(fgets(text, sizeof(text), f) == NULL);
    assert(report_print(f, tree, -1.f) == -1);
    assert(report_print(f, tree, NAN) == -1);
    assert(report_print(NULL, tree, 8.0f) == -1);
    assert(report_print(f, NULL, 8.0f) == -1);
    fclose(f);
    store_destroy(tree);
}

static void write_bad_scenario(const char *source) {
    /* Our tests use a temporary file, then clean it up right away. */
    const char *path = "tests/.bad_scenario.tmp";
    FILE *f = fopen(path, "w");
    assert(f);
    assert(fputs(source, f) >= 0 && fclose(f) == 0);
    scenario_t sc;
    assert(scenario_load(path, &sc) == -1);
    assert(remove(path) == 0);
}
static void test_scenario(void) {
    scenario_t sc;
    assert(scenario_load("scenarios/normal.txt", &sc) == 0);
    assert(sc.start == 1791273600 && sc.count == 4 && sc.last_tick == 482);
    scenario_free(&sc);
    assert(scenario_load("scenarios/report.txt", &sc) == 0);
    assert(sc.last_tick == 30);
    scenario_free(&sc);
    write_bad_scenario("start 1791273600\n0 20 60 0x0\n0 20 50 0x0\n");
    write_bad_scenario("start 1791273600\n0 20 nan 0x0\n");
    write_bad_scenario("start 1791273600\n0 20 101 0x0\n");
    write_bad_scenario("start 1791273600\n0 20 50 0x4\n");
    write_bad_scenario("start 1791273600\n1 20 50 0x0\n");
    write_bad_scenario("0 20 50 0x0\n");
}

static void test_io(void) {
    int rc;
    uint32_t *base = iom361_initialize(2, 3, &rc);
    assert(base && rc == 0);
    iom361_set_display(false);
    assert(iom361_writeReg(base, LEDS_REG, 5u, &rc) == 5u && rc == 0);
    assert(iom361_readReg(base, LEDS_REG, &rc) == 5u && rc == 0);
    _iom361_set_switches(3u);
    assert(iom361_readReg(base, SWITCHES_REG, &rc) == 3u && rc == 0);
    (void)iom361_writeReg(base, SWITCHES_REG, 0u, &rc);
    assert(rc == 0 && iom361_readReg(base, SWITCHES_REG, &rc) == 3u);
    assert(iom361_readReg(base, 0x21u, &rc) == 0xDEADBEEFu && rc == 2);
}

/* The test runner picks one named group so failures don't stop the rest. */
typedef struct { const char *name; void (*run)(void); } test_entry_t;
static const test_entry_t tests[] = {
    {"sensor", test_sensor}, {"fsm", test_fsm}, {"status", test_status},
    {"compare", test_compare}, {"store", test_store}, {"aux", test_aux},
    {"clock", test_clock}, {"report", test_report},
    {"scenario", test_scenario}, {"io", test_io}
};
int main(int argc, char **argv) {
    if (argc != 2) {
        fputs("Usage: ./unit_tests test_name\n", stderr);
        return 1;
    }
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        if (strcmp(argv[1], tests[i].name) == 0) {
            tests[i].run();
            printf("PASS unit: %s\n", tests[i].name);
            return 0;
        }
    }
    fprintf(stderr, "Unknown unit test: %s\n", argv[1]);
    return 1;
}
