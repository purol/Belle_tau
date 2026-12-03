#ifndef BACKGROUNDCORRECTION_H
#define BACKGROUNDCORRECTION_H

#include <string>

#include "Loader.h"

inline void DefineBackgroundCategory(Loader& loader_, const std::string& control_sample_) {
    // use the same control decay modes as Control_splitter.cc
    std::string control_decay;
    if (control_sample_ == "CTRL") {
        control_decay = "((111.5 < tauPlusMCMode) && (tauPlusMCMode < 112.5)) || ((111.5 < tauMinusMCMode) && (tauMinusMCMode < 112.5))";
    }
    else if (control_sample_ == "CTRL_ALP") {
        control_decay = "((225.5 < tauPlusMCMode) && (tauPlusMCMode < 226.5)) || ((225.5 < tauMinusMCMode) && (tauMinusMCMode < 226.5))";
    }
    else {
        printf("Control sample should be CTRL or CTRL_ALP.\n");
        exit(1);
    }

    // 0: data or control MC, 1: background MC
    loader_.DefineNewVariable(("(MySampleType > 0.5) && (((21.5 < MyEventType) && (MyEventType < 22.5) && (" + control_decay + ")) < 0.5)").c_str(), "background_category");
}

#endif
