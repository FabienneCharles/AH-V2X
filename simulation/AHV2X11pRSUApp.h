#pragma once

#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"

class AHV2X11pRSUApp : public veins::DemoBaseApplLayer
{
  protected:
    long receivedACM11p = 0;
    omnetpp::simtime_t totalDelayACM11p = omnetpp::SimTime(0);

    void initialize(int stage) override;
    void onWSM(veins::BaseFrame1609_4* wsm) override;
    void finish() override;
};
