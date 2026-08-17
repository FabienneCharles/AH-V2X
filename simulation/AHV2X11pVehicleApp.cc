#include "AHV2X11pVehicleApp.h"

using namespace omnetpp;
using namespace veins;

Define_Module(AHV2X11pVehicleApp);

void AHV2X11pVehicleApp::initialize(int stage)
{
    DemoBaseApplLayer::initialize(stage);

    if (stage == 0) {
        startTime = par("startTime");
        sendInterval = par("sendInterval");

        sent11p = 0;
        received11p = 0;

        sendDataEvt =
            new cMessage("sendAHV2X11pData",
                         SEND_AHV2X_DATA_EVT);

        /*
         * The periodic generator is retained for the existing
         * standalone IEEE 802.11p experiments.
         *
         * In the AH-V2X adaptive experiment it can be disabled
         * through the configuration, because the ACM will invoke
         * sendFromACM() directly.
         */
        if (startTime >= SIMTIME_ZERO) {
            scheduleAt(startTime, sendDataEvt);
        }
    }
}

void AHV2X11pVehicleApp::sendFromACM()
{
    /*
     * This method is invoked directly by the ACM, which is a
     * different OMNeT++ module. Enter the application module
     * context before accessing the Veins protocol stack.
     */
    Enter_Method("sendFromACM()");

    int nodeIndex = getParentModule()->getIndex();

    std::string frameName =
        "AHV2X-11p-ACM-" + std::to_string(nodeIndex);

    BaseFrame1609_4* wsm =
        new BaseFrame1609_4(frameName.c_str());

    populateWSM(wsm);

    sendDown(wsm);

    sent11p++;

    EV_INFO
        << "[AHV2X-11P] ACM transmission at t="
        << simTime()
        << "; sent11p="
        << sent11p
        << "\n";
}

void AHV2X11pVehicleApp::handleSelfMsg(cMessage* msg)
{
    if (msg == sendDataEvt) {

        BaseFrame1609_4* wsm =
            new BaseFrame1609_4("AHV2X-11p");

        populateWSM(wsm);

        sendDown(wsm);

        sent11p++;

        EV_INFO
            << "[AHV2X-11P] Periodic transmission at t="
            << simTime()
            << "; sent11p="
            << sent11p
            << "\n";

        scheduleAt(
            simTime() + sendInterval,
            sendDataEvt);

        return;
    }

    DemoBaseApplLayer::handleSelfMsg(msg);
}

void AHV2X11pVehicleApp::onWSM(BaseFrame1609_4* wsm)
{
    received11p++;

    EV_INFO
        << "[AHV2X-11P] Packet received at t="
        << simTime()
        << "; received11p="
        << received11p
        << "\n";

    /*
     * No application-level forwarding is required here.
     * The reception counter is recorded for experimental
     * statistics.
     */
}

void AHV2X11pVehicleApp::finish()
{
    recordScalar("sent11p", sent11p);
    recordScalar("received11p", received11p);

    double pdr11p = 0.0;

    if (sent11p > 0) {
        pdr11p =
            static_cast<double>(received11p)
            / static_cast<double>(sent11p);
    }

    recordScalar("PDR11p", pdr11p);

    EV_INFO
        << "[AHV2X-11P] FINAL STATISTICS: "
        << "sent11p=" << sent11p
        << ", received11p=" << received11p
        << ", PDR11p=" << pdr11p
        << "\n";

    DemoBaseApplLayer::finish();
}

AHV2X11pVehicleApp::~AHV2X11pVehicleApp()
{
    if (sendDataEvt != nullptr) {
        cancelAndDelete(sendDataEvt);
        sendDataEvt = nullptr;
    }
}
