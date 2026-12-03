#ifndef QQBARCORRECTION_H
#define QQBARCORRECTION_H

#include "Loader.h"

inline void DefineQQbarCategory(Loader& loader_) {
    // 0: data or other MC, 1: UUBAR, DDBAR, SSBAR or CCBAR MC
    loader_.DefineNewVariable("(MySampleType > 0.5) && (2.5 < MyEventType) && (MyEventType < 6.5)", "qqbar_category");
}

#endif
