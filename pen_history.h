#pragma once
#include "sensor.h"
#include <vector>

namespace sensor {
// GetPointerPenInfoHistory returns the newest item first, including the
// current sample. Do not emit the latter twice or splice two devices,
// pressure scales or coordinate systems into a stroke. Reject the batch
// as a unit if a driver returns inconsistent history.
inline bool replayHistory(std::vector<Event> &out,const std::vector<Event> &batch) {
    if(batch.size()<2 || batch.size()>256)return false;
    const auto &latest=batch.front();
    const auto point=[](const Event&e){return e.x>=0 && e.x<=1 && e.y>=0 && e.y<=1;};
    uint32_t newer=latest.time;
    for(const auto &e:batch) {
        if(!e.pen || e.penButtonsOnly || e.touch || e.cancelled ||
           e.pointerId!=latest.pointerId || e.raw!=latest.raw ||
           point(e)!=point(latest) || e.minimum!=latest.minimum ||
           e.maximum!=latest.maximum || newer-e.time>1000u)return false;
        newer=e.time;
    }
    out.insert(out.end(),batch.rbegin(),batch.rend());
    return true;
}
}
