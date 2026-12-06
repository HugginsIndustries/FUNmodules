#pragma once
// TablePublisher: hands tuning tables from the UI thread to process() with no lock or allocation on the
// audio thread. The UI thread publishes each new table; process() acquires the newest once per call and
// reads it until its next call. Since process() only ever moves on to newer tables, the UI thread frees
// every table older than the one process() last acquired.
#include "TuningTable.hpp"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace hi { namespace dsp {

class TablePublisher {
public:
    // `first` is the table process() acquires until another is published.
    explicit TablePublisher(TuningTable first);
    // Frees every table; no acquire() may run during or after it.
    ~TablePublisher();
    TablePublisher(const TablePublisher&) = delete;
    TablePublisher& operator=(const TablePublisher&) = delete;

    // UI thread: makes `table` the one process() acquires next, and frees the tables process() can no
    // longer be reading.
    void publish(TuningTable table);

    // Audio thread, once per process() call: the newest published table, valid until the next acquire().
    const TuningTable& acquire();

    // UI thread: the newest published table, as the status line reads it.
    const TuningTable& latest() const { return live.back()->table; }

    // UI thread: how many tables are held, the newest included.
    size_t held() const { return live.size(); }

private:
    struct Published {
        uint64_t seq;                          // publication order, from 1
        TuningTable table;
    };
    std::atomic<const Published*> newest;      // the table acquire() returns
    std::atomic<uint64_t> acquiredSeq;         // the seq of the table process() last acquired, 0 before any
    uint64_t lastSeq = 0;                      // UI thread: the newest table's seq
    std::vector<Published*> live;              // UI thread: every table not yet freed, oldest first
};

}} // namespace hi::dsp
