#pragma once

#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"

class AHV2X11pVehicleApp : public veins::DemoBaseApplLayer
{
  protected:
    omnetpp::cMessage* sendDataEvt = nullptr;
    omnetpp::simtime_t startTime;
    omnetpp::simtime_t sendInterval;

    long sent11p = 0;
    long received11p = 0;

    enum {
        SEND_AHV2X_DATA_EVT = 1001
    };

  protected:
    void initialize(int stage) override;
    void handleSelfMsg(omnetpp::cMessage* msg) override;

    void onWSM(veins::BaseFrame1609_4* wsm) override;

    void finish() override;

  public:
    /**
     * Entry point used by the Adaptive Communication Manager.
     * The ACM decides when IEEE 802.11p must be used; this
     * application remains responsible for injecting the frame
     * into the Veins 802.11p protocol stack.
     */
    void sendFromACM();

    ~AHV2X11pVehicleApp() override;
};
