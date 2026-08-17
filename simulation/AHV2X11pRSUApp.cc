#include "AHV2X11pRSUApp.h"

#include <cstring>

using namespace omnetpp;
using namespace veins;

Define_Module(AHV2X11pRSUApp);

void AHV2X11pRSUApp::initialize(int stage)
{
    DemoBaseApplLayer::initialize(stage);

    if (stage == 0) {
        receivedACM11p = 0;
        totalDelayACM11p = SIMTIME_ZERO;
    }
}

void AHV2X11pRSUApp::onWSM(BaseFrame1609_4* wsm)
{
    const std::string name = wsm->getName();
    const std::string prefix = "AHV2X-11p-ACM-";

    if (name.rfind(prefix, 0) != 0)
        return;

    receivedACM11p++;

    simtime_t delay =
        simTime() - wsm->getCreationTime();

    totalDelayACM11p += delay;

    // Extract vehicle index from:
    // AHV2X-11p-ACM-17
    const std::string indexText =
        name.substr(prefix.size());

    int nodeIndex = -1;

    try {
        nodeIndex = std::stoi(indexText);
    }
    catch (...) {
        throw cRuntimeError(
            "Invalid AHV2X 802.11p frame name: %s",
            name.c_str());
    }

    cModule *systemModule =
        getSimulation()->getSystemModule();

    cModule *node =
        systemModule->getSubmodule(
            "node",
            nodeIndex);

    if (node == nullptr) {
        throw cRuntimeError(
            "Cannot find node[%d] for 802.11p feedback",
            nodeIndex);
    }

    cModule *acm =
        node->getSubmodule("acm");

    if (acm == nullptr) {
        throw cRuntimeError(
            "Cannot find ACM in node[%d]",
            nodeIndex);
    }

    cGate *feedbackGate =
        acm->gate("feedbackIn");

    auto feedback =
        new cMessage("AHV2X-11P-SUCCESS");

    feedback->addPar("delay")
        .setDoubleValue(delay.dbl());

    sendDirect(
        feedback,
        feedbackGate);

    EV_INFO
        << "[AHV2X-RSU] ACM frame received"
        << " sourceNode=" << nodeIndex
        << " t=" << simTime()
        << " delay=" << delay
        << " totalReceived=" << receivedACM11p
        << "\n";
}

void AHV2X11pRSUApp::finish()
{
    double avgDelay = 0.0;

    if (receivedACM11p > 0) {
        avgDelay =
            totalDelayACM11p.dbl()
            / static_cast<double>(receivedACM11p);
    }

    recordScalar(
        "receivedACM11p",
        receivedACM11p);

    recordScalar(
        "avgDelayACM11p",
        avgDelay);

    EV_INFO
        << "[AHV2X-RSU] FINAL STATISTICS: "
        << "receivedACM11p=" << receivedACM11p
        << ", avgDelayACM11p=" << avgDelay
        << " s\n";

    DemoBaseApplLayer::finish();
}
