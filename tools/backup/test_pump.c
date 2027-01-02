/* SPDX-License-Identifier: GPL-2.0-only
 * Host-only. No files, firmware or removable devices are accessed. */
#include "backup_pump.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned asks, probes, creates, reads, writes, closes, fail_read;
static Backup job;

static void probe(unsigned p) { assert(p == probes++); asks++; }
static void create(unsigned p) { assert(p == creates++); asks++; }
static int prepare(unsigned p, unsigned off) {
    assert(p == reads / CHUNKS && off == (reads % CHUNKS) * CHUNK_BYTES);
    return ++reads != fail_read;
}
static void send_data(unsigned h) { assert(h == 7); writes++; asks++; }
static void close_handle(unsigned h) { assert(h == 7); closes++; asks++; }
static const BackupOps api = { probe, create, prepare, send_data, close_handle };
static uint32_t now;
static const Answer pending = {0,0,0}, opened = {1,0,7}, missing = {1,6,0},
    full = {1,0,CHUNK_BYTES}, done = {1,0,0}, failed = {1,5,0};

static void poll(int cancel, Answer a) {
    unsigned before = asks;
    backup_poll(&job, &api, now, cancel, a);
    assert(asks - before <= 1);
}
static void start(void) {
    memset(&job, 0, sizeof job);
    probes = creates = reads = writes = closes = asks = fail_read = 0;
    now = UINT32_MAX - 100;
    poll(0,pending);
    assert(probes == 1 && job.waiting);
}
static void finish(enum outcome expected) {
    unsigned n = asks;
    assert(job.task == STOP && !job.waiting && !job.handle);
    poll(0,full);
    assert(job.outcome == expected && asks == n);
}
static void begin_pass(void) {
    assert(job.task == PROBE);
    poll(0,missing);
    poll(0,opened);
    assert(job.task == TRANSFER);
}
static void delayed_write(int cancel) {
    start();
    begin_pass();
    for (unsigned i = 0; i < 98; i++) poll(0,full);
    assert(writes == 99 && reads == 99 && job.chunk == 98);
    now += LIMIT_MS - 1;
    poll(0,pending);
    assert(job.outcome == ACTIVE);
    now++;
    poll(cancel,pending);
    enum outcome why = cancel ? CANCELLED : NO_RESPONSE;
    assert(job.outcome == why);
    for (unsigned i = 0; i < 1000; i++) { now++; poll(0,pending); }
    assert(reads == 99 && writes == 99 && !closes && job.waiting);
    poll(0,full);
    assert(closes == 1 && writes == 99 && job.outcome == why);
    poll(0,failed);
    finish(why);
}
int main(void) {
    start();
    for (unsigned pass = 0; pass < 2; pass++) {
        begin_pass();
        for (unsigned i = 0; i < CHUNKS; i++) {
            poll(0,pending);
            now += 10;
            poll(0,full);
        }
        assert(job.task == SEAL && job.outcome == ACTIVE);
        poll(0,done);
    }
    finish(COPIED);
    assert(creates == 2 && closes == 2 && writes == 4096 && reads == writes);
    delayed_write(0);
    delayed_write(1);
    start(); poll(0,opened); poll(0,done); finish(EXISTS);
    assert(!creates && !writes);
    start(); poll(0,failed); finish(OPEN_ERROR);
    start(); poll(0,missing); poll(0,failed); finish(OPEN_ERROR);
    start(); poll(0,missing); poll(0,done); finish(BAD_HANDLE);
    start(); poll(0,(Answer){1,0,0x10000000}); finish(BAD_HANDLE);
    start(); fail_read = 99; begin_pass();
    for (unsigned i = 0; i < 98; i++) poll(0,full);
    assert(writes == 98); poll(0,done); finish(READ_ERROR);
    start(); begin_pass(); poll(0,failed); poll(0,done); finish(WRITE_ERROR);
    start(); begin_pass(); poll(0,(Answer){1,0,CHUNK_BYTES-1});
    poll(0,done); finish(SHORT_WRITE);
    start(); begin_pass();
    for (unsigned i = 0; i < CHUNKS; i++) poll(0,full);
    poll(0,failed); finish(CLOSE_ERROR);
    assert(probes == 1);
    start(); poll(0,missing); now += LIMIT_MS; poll(0,opened);
    assert(closes == 1 && !writes); poll(0,done); finish(NO_RESPONSE);
    start(); now += LIMIT_MS; poll(0,missing); finish(NO_RESPONSE);
    assert(!creates);
    puts("PASS: both passes, fail-stop, delayed callbacks and timer wrap");
}
