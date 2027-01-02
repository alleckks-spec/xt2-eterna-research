/* SPDX-License-Identifier: GPL-2.0-only
 * X-T2 two-pass backup, experimental. Single owner calls backup_poll().
 * One outstanding request. Transport posts exactly one reply or stays silent.
 * The caller must not release the transfer buffer on a timeout.
 */
#ifndef XT2_BACKUP_PUMP_H
#define XT2_BACKUP_PUMP_H
#include <stdint.h>
enum { CHUNK_BYTES = 32768, CHUNKS = 2048, LIMIT_MS = 30000 };
enum task { PROBE, CREATE, TRANSFER, SEAL, CLEANUP, STOP };
enum outcome { ACTIVE, COPIED, EXISTS, OPEN_ERROR, BAD_HANDLE, READ_ERROR,
               WRITE_ERROR, SHORT_WRITE, CLOSE_ERROR, NO_RESPONSE, CANCELLED };
typedef struct {
    enum task task;
    enum outcome outcome;
    uint32_t pass, chunk, handle, started, waiting, error, count;
} Backup;
typedef struct { uint32_t ready, error, value; } Answer;
/* Transport contract: probe an existing path without modifying it.
 * A missing file reports 6. Only a fresh path may be created. */
typedef struct {
    void (*probe)(uint32_t pass);
    void (*create)(uint32_t pass);
    int (*prepare)(uint32_t pass, uint32_t offset);
    void (*send)(uint32_t handle);
    void (*close)(uint32_t handle);
} BackupOps;

static inline void stop_backup(Backup *s, enum outcome why) {
    if (s->outcome == ACTIVE) s->outcome = why;
    s->task = s->handle ? CLEANUP : STOP;
}

/* Return to the event loop after at most one new SD request.
 * Retire a late reply only to close its handle. Never retry a write. */
static inline void backup_poll(Backup *s, const BackupOps *ops,
                               uint32_t now, int cancel, Answer a) {
    if (s->task == STOP) return;
    if (s->outcome == ACTIVE) {
        if (cancel) s->outcome = CANCELLED;
        else if (s->waiting && now - s->started >= LIMIT_MS)
            s->outcome = NO_RESPONSE;
    }
    if (s->waiting) {
        if (!a.ready) return;
        s->waiting = 0;
        if (s->task != CLEANUP) {
            s->error = a.error;
            s->count = a.value;
        }
        switch (s->task) {
        case PROBE:
        case CREATE:
            if (s->task == PROBE && a.error == 6) {
                s->task = CREATE;
            } else if (a.error) {
                stop_backup(s, OPEN_ERROR);
            } else if (!a.value || a.value >= 0x10000000u) {
                stop_backup(s, BAD_HANDLE);
            } else {
                s->handle = a.value;
                if (s->task == PROBE) stop_backup(s, EXISTS);
                else s->task = TRANSFER;
            }
            break;
        case TRANSFER:
            if (a.error) stop_backup(s, WRITE_ERROR);
            else if (a.value != CHUNK_BYTES) stop_backup(s, SHORT_WRITE);
            else if (++s->chunk == CHUNKS) s->task = SEAL;
            break;
        case SEAL:
        case CLEANUP:
            s->handle = 0;
            if (s->task == CLEANUP || s->outcome != ACTIVE) s->task = STOP;
            else if (a.error) stop_backup(s, CLOSE_ERROR);
            else if (s->pass == 1) stop_backup(s, COPIED);
            else { s->pass = 1; s->chunk = 0; s->task = PROBE; }
            break;
        default: return;
        }
    }
    if (s->outcome != ACTIVE) stop_backup(s, s->outcome);
    if (s->task == STOP) return;
    if (s->task == TRANSFER && !ops->prepare(s->pass, s->chunk * CHUNK_BYTES))
        stop_backup(s, READ_ERROR);
    s->started = now;
    s->waiting = 1;
    switch (s->task) {
    case PROBE: ops->probe(s->pass); break;
    case CREATE: ops->create(s->pass); break;
    case TRANSFER: ops->send(s->handle); break;
    case SEAL:
    case CLEANUP: ops->close(s->handle); break;
    case STOP: break;
    }
}
#endif
