// TablePublisher: the UI thread publishes tuning tables and frees old ones; process() acquires the newest.
#include "TablePublisher.hpp"
#include <utility>

namespace hi { namespace dsp {

TablePublisher::TablePublisher(TuningTable first) : newest(nullptr), acquiredSeq(0) {
    publish(std::move(first));
}

TablePublisher::~TablePublisher() {
    for (Published* p : live) delete p;
}

void TablePublisher::publish(TuningTable table) {
    Published* p = new Published{++lastSeq, quantizerTables(std::move(table))};
    live.push_back(p);
    newest.store(p, std::memory_order_release);
    // process() last acquired table `inUse` and will only acquire it or newer ones from now on, so the
    // older ones are free. The acquire pairs with acquire()'s release, so its reads of them are done.
    const uint64_t inUse = acquiredSeq.load(std::memory_order_acquire);
    size_t kept = 0;
    for (Published* q : live) {
        if (q->seq < inUse) delete q;
        else live[kept++] = q;
    }
    live.resize(kept);
}

const QuantizerTables& TablePublisher::acquire() {
    const Published* p = newest.load(std::memory_order_acquire);
    acquiredSeq.store(p->seq, std::memory_order_release);
    return p->tables;
}

}} // namespace hi::dsp
