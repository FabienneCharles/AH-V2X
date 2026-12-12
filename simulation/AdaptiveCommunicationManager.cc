#include "omnetpp/cconfiguration.h"
#include "inet/common/packet/Packet.h"
#include "inet/common/packet/chunk/BytesChunk.h"

#include "LoRa/LoRaTagInfo_m.h"
#include "inet/mobility/contract/IMobility.h"
#include <cmath>
#include <fstream>
#include <deque>
#include "LoRa/LoRaRadio.h"
#include "LoRa/LoRaMac.h"
#include "AHV2X11pVehicleApp.h"

using namespace omnetpp;
using namespace inet;
using namespace flora;


class AdaptiveCommunicationManager : public cSimpleModule
{
  private:
    cMessage *sendTimer = nullptr;

      cMessage *timeout11p = nullptr;
      cMessage *timeoutLoRa = nullptr;

      bool pending11p = false;
      bool pendingLoRa = false;
      bool exp01DiagnosticsEnabled = false;

      // ============================================================
      // Requirement Satisfaction Ratio (RSR)
      // A generated message is satisfied when at least one selected
      // communication technology successfully delivers it.
      // ============================================================
      long satisfiedMessages = 0;

      bool currentMessageSatisfied = false;
      bool currentMessageUses11p = false;
      bool currentMessageUsesLoRa = false;

      // Requirements of the currently generated application message.
      bool currentMessageIsCritical = false;
      double currentRequiredReliability = 0.90;
      simtime_t currentRequiredLatency = SimTime(1.0);

      long generatedCritical = 0;
      long generatedTelemetry = 0;
      long satisfiedCritical = 0;
      long satisfiedTelemetry = 0;

      long critical11pDeadlineSuccess = 0;
      long critical11pDeadlineMiss = 0;
      long telemetry11pDeadlineSuccess = 0;
      long telemetry11pDeadlineMiss = 0;

      long criticalLoRaDeadlineSuccess = 0;
      long criticalLoRaDeadlineMiss = 0;
      long telemetryLoRaDeadlineSuccess = 0;
      long telemetryLoRaDeadlineMiss = 0;


      simtime_t reliabilityTimeout11p;
      simtime_t reliabilityTimeoutLoRa;

      // IEEE 802.11p application controlled by the ACM.
      AHV2X11pVehicleApp *app11p = nullptr;

      long sent11p = 0;
      long sentDual = 0;

      long selected11p = 0;
      long selectedLoRa = 0;
      long selectedDual = 0;

      // Transmission-mode decisions by application-message class.
      long criticalSelected11p = 0;
      long criticalSelectedLoRa = 0;
      long criticalSelectedDual = 0;

      long telemetrySelected11p = 0;
      long telemetrySelectedLoRa = 0;
      long telemetrySelectedDual = 0;

      // Utility-aware strategy diagnostics
      long utilityComparisons = 0;
      long utility11pWins = 0;
      long utilityLoRaWins = 0;

      long learningDecisionCounter = 0;
      int learningDecisionLimit = 10;

      long adaptiveDecisionCounter = 0;
      int explorationPeriod = 10;

      // ============================================================
      // AH-V2X link reliability estimation
      // ============================================================

      size_t reliabilityWindow = 10;

      // Aggregate reliability histories retained for diagnostics.
      std::deque<bool> history11p;
      std::deque<bool> historyLoRa;

      double q11p = 1.0;
      double qLoRa = 1.0;

      // Message-class-specific reliability histories.
      std::deque<bool> history11pCritical;
      std::deque<bool> history11pTelemetry;
      std::deque<bool> historyLoRaCritical;
      std::deque<bool> historyLoRaTelemetry;

      double q11pCritical = 1.0;
      double q11pTelemetry = 1.0;
      double qLoRaCritical = 1.0;
      double qLoRaTelemetry = 1.0;

      simtime_t lastDelay11p = SIMTIME_ZERO;
      simtime_t lastDelayLoRa = SIMTIME_ZERO;

      bool hasDelay11p = false;
      bool hasDelayLoRa = false;

      simtime_t accumulatedDelay11p = SIMTIME_ZERO;
      simtime_t accumulatedDelayLoRa = SIMTIME_ZERO;

      long successful11p = 0;
      long successfulLoRa = 0;

      std::string ownLoRaAddress;

      void updateReliability(
          std::deque<bool>& history,
          bool success,
          double& q)
      {
          history.push_back(success);

          if (history.size() > reliabilityWindow) {
              history.pop_front();
          }

          long successful = 0;

          for (bool result : history) {
              if (result) {
                  successful++;
              }
          }

          if (!history.empty()) {
              q =
                  static_cast<double>(successful)
                  / static_cast<double>(history.size());
          }
      }

      void report11pResult(bool success)
      {
          // Aggregate estimate.
          updateReliability(
              history11p,
              success,
              q11p);

          // Message-class-specific estimate.
          if (currentMessageIsCritical) {
              updateReliability(
                  history11pCritical,
                  success,
                  q11pCritical);
          }
          else {
              updateReliability(
                  history11pTelemetry,
                  success,
                  q11pTelemetry);
          }

          EV_INFO
              << "[AHV2X-ACM] q11p="
              << q11p
              << " q11pCurrent="
              << (currentMessageIsCritical
                  ? q11pCritical
                  : q11pTelemetry)
              << " class="
              << (currentMessageIsCritical
                  ? "CRITICAL"
                  : "TELEMETRY")
              << " window="
              << history11p.size()
              << "\n";
      }

      void reportLoRaResult(bool success)
      {
          // Aggregate estimate.
          updateReliability(
              historyLoRa,
              success,
              qLoRa);

          // Message-class-specific estimate.
          if (currentMessageIsCritical) {
              updateReliability(
                  historyLoRaCritical,
                  success,
                  qLoRaCritical);
          }
          else {
              updateReliability(
                  historyLoRaTelemetry,
                  success,
                  qLoRaTelemetry);
          }

          EV_INFO
              << "[AHV2X-ACM] qLoRa="
              << qLoRa
              << " qLoRaCurrent="
              << (currentMessageIsCritical
                  ? qLoRaCritical
                  : qLoRaTelemetry)
              << " class="
              << (currentMessageIsCritical
                  ? "CRITICAL"
                  : "TELEMETRY")
              << " window="
              << historyLoRa.size()
              << "\n";
      }

    simtime_t messageInterval;
    int payloadBytes = 50;

      int spreadingFactor = 12;
    long generated = 0;
    long sentLoRa = 0;
    long receivedLoRa = 0;

    simtime_t totalDelay = SIMTIME_ZERO;


  public:
    void notify11pResult(bool success)
    {
        Enter_Method("notify11pResult()");
        report11pResult(success);
    }

    void notifyLoRaResult(bool success)
    {
        Enter_Method("notifyLoRaResult()");
        reportLoRaResult(success);
    }

  protected:

    virtual void initialize() override
    {
        // ============================================================
        // Parameters
        // ============================================================

        exp01DiagnosticsEnabled =
            par("exp01DiagnosticsEnabled").boolValue();

        messageInterval = par("messageInterval");
        payloadBytes = par("payloadBytes");

        const double criticalMessageProbability =
            par("criticalMessageProbability").doubleValue();

        if (criticalMessageProbability < 0.0 ||
            criticalMessageProbability > 1.0) {
            throw cRuntimeError(
                "criticalMessageProbability must be in [0,1]");
        }

        reliabilityWindow =
            static_cast<size_t>(par("observationWindow").intValue());

        learningDecisionLimit =
            par("learningDecisionLimit").intValue();

        explorationPeriod =
            par("explorationPeriod").intValue();

        if (reliabilityWindow == 0)
            throw cRuntimeError("observationWindow must be > 0");

        if (learningDecisionLimit <= 0)
            throw cRuntimeError("learningDecisionLimit must be > 0");

        if (explorationPeriod <= 0)
            throw cRuntimeError("explorationPeriod must be > 0");

        spreadingFactor = par("spreadingFactor");
        reliabilityTimeout11p =
            par("reliabilityTimeout11p");

        reliabilityTimeoutLoRa =
            par("reliabilityTimeoutLoRa");

          // Locate the IEEE 802.11p application inherited from Car.
          cModule *applModule =
              getParentModule()->getSubmodule("appl");

          if (applModule != nullptr) {
              app11p =
                  dynamic_cast<AHV2X11pVehicleApp *>(applModule);

              if (app11p != nullptr) {
                  EV_INFO
                      << "[AHV2X-ACM] IEEE 802.11p application connected: "
                      << app11p->getFullPath()
                      << "\n";
              }
              else {
                  EV_INFO
                      << "[AHV2X-ACM] ACM 802.11p control disabled; "
                      << "application is not AHV2X11pVehicleApp."
                      << "\n";
              }
          }


        // ============================================================
        // Configure LoRa radio used by this AH-V2X vehicle
        // ============================================================

        cModule *nic = getParentModule()->getSubmodule("LoRaNic");

        if (nic == nullptr) {
            throw cRuntimeError(
                "AdaptiveCommunicationManager: LoRaNic not found in %s",
                getParentModule()->getFullPath().c_str());
        }

        cModule *radioModule = nic->getSubmodule("radio");

        if (radioModule == nullptr) {
            throw cRuntimeError(
                "AdaptiveCommunicationManager: LoRaNic.radio not found in %s",
                getParentModule()->getFullPath().c_str());
        }

        auto radio =
            check_and_cast<LoRaRadio *>(radioModule);

        // Same physical configuration used by the generated packets.
        radio->loRaBW = Hz(125000);
        radio->loRaCF = Hz(868000000);
        radio->loRaTP = 14;
        radio->loRaSF = spreadingFactor;
        radio->loRaCR = 1;
        radio->loRaUseHeader = true;

        if (exp01DiagnosticsEnabled) {
            const std::string strategyMode =
                par("strategyMode").stdstringValue();

            const std::string trafficMode =
                par("trafficMode").stdstringValue();

            const simtime_t criticalLatency =
                par("criticalLatency");

            const simtime_t telemetryLatency =
                par("telemetryLatency");

            cConfigurationEx *config =
                dynamic_cast<cConfigurationEx *>(
                    getEnvir()->getConfig());

            const char *runIdentifierValue =
                config != nullptr
                ? config->getVariable(CFGVAR_RUNID)
                : nullptr;

            const std::string runIdentifier =
                runIdentifierValue != nullptr &&
                runIdentifierValue[0] != '\0'
                ? runIdentifierValue
                : "unavailable";

            const char *configNameValue =
                config != nullptr
                ? config->getActiveConfigName()
                : nullptr;

            const std::string configName =
                configNameValue != nullptr &&
                configNameValue[0] != '\0'
                ? configNameValue
                : "unavailable";

            const int runNumber =
                config != nullptr
                ? config->getActiveRunNumber()
                : -1;

            const char *seedSetValue =
                config != nullptr
                ? config->getVariable(CFGVAR_SEEDSET)
                : nullptr;

            const std::string seedSet =
                seedSetValue != nullptr &&
                seedSetValue[0] != '\0'
                ? seedSetValue
                : "unavailable";

            EV_INFO
                << "[EXP01_CONFIG]"
                << " runIdentifier=" << runIdentifier
                << " configName=" << configName
                << " runNumber=" << runNumber
                << " seedSet=" << seedSet
                << " acmModuleId=" << getId()
                << " acmModulePath=" << getFullPath()
                << " vehicleIdentifier=" << getParentModule()->getFullName()
                << " initTime=" << simTime()
                << " initTimeUnit=s"
                << " strategyMode=" << strategyMode
                << " trafficMode=" << trafficMode
                << " observationWindow=" << reliabilityWindow
                << " learningDecisionLimit=" << learningDecisionLimit
                << " explorationPeriod=" << explorationPeriod
                << " criticalReliability=" << par("criticalReliability").doubleValue()
                << " criticalLatency=" << criticalLatency.dbl()
                << " criticalLatencyUnit=s"
                << " telemetryReliability=" << par("telemetryReliability").doubleValue()
                << " telemetryLatency=" << telemetryLatency.dbl()
                << " telemetryLatencyUnit=s"
                << " criticalMessageProbability=" << criticalMessageProbability
                << " messageInterval=" << messageInterval.dbl()
                << " messageIntervalUnit=s"
                << " payloadBytes=" << payloadBytes
                << " payloadUnit=bytes"
                << " acmConfiguredSpreadingFactor=" << spreadingFactor
                << " reliabilityTimeout11p=" << reliabilityTimeout11p.dbl()
                << " reliabilityTimeout11pUnit=s"
                << " reliabilityTimeoutLoRa=" << reliabilityTimeoutLoRa.dbl()
                << " reliabilityTimeoutLoRaUnit=s"
                << " utilityWeightReliability=" << par("utilityWeightReliability").doubleValue()
                << " utilityWeightLatency=" << par("utilityWeightLatency").doubleValue()
                << " utilityWeightCost=" << par("utilityWeightCost").doubleValue()
                << " utilityCost11p=" << par("utilityCost11p").doubleValue()
                << " utilityCostLoRa=" << par("utilityCostLoRa").doubleValue()
                << " radioConfiguredSpreadingFactor=" << radio->loRaSF
                << "\n";
        }


        // ============================================================
        // Packet generation timer
        // ============================================================

        sendTimer = new cMessage("sendLoRaPacket");

        timeout11p =
            new cMessage("AHV2X-11P-TIMEOUT");

        timeoutLoRa =
            new cMessage("AHV2X-LORA-TIMEOUT");

        /*
         * IMPORTANT:
         *
         * Previously every vehicle transmitted exactly 10 seconds
         * after being inserted into the SUMO scenario. Vehicles entering
         * close together therefore remained approximately synchronized
         * for the entire simulation.
         *
         * We randomize ONLY the initial transmission phase.
         *
         * After this first packet, every vehicle still transmits using
         * messageInterval (10 s in omnetpp.ini).
         */

        double initialJitter =
            uniform(0.0, messageInterval.dbl());

        simtime_t sendTime =
            simTime() + SimTime(initialJitter);

        EV_INFO
            << "[AHV2X-ACM] Initialized at t="
            << simTime()
            << "; initial jitter="
            << initialJitter
            << " s; first LoRa transmission at t="
            << sendTime
            << "\n";

        scheduleAt(sendTime, sendTimer);
    }


    virtual void handleMessage(cMessage *msg) override
    {
        // ============================================================
        // Generate a new LoRa message
        // ============================================================

        if (msg == timeout11p) {

            if (exp01DiagnosticsEnabled) {
                EV_INFO
                    << "[EXP01_FEEDBACK]"
                    << " acmModuleId=" << getId()
                    << " acmModulePath=" << getFullPath()
                    << " simulationTime=" << simTime()
                    << " simulationTimeUnit=s"
                    << " interface=IEEE80211P"
                    << " eventType=TIMEOUT"
                    << " outcome=" << (pending11p ? "TIMEOUT_APPLIED" : "IGNORED_NO_PENDING")
                    << " contextGenerated=" << generated
                    << " contextMessageClass=" << (currentMessageIsCritical ? "CRITICAL" : "TELEMETRY")
                    << " pendingBefore=" << (pending11p ? 1 : 0)
                    << " correlation=UNVERIFIED"
                    << "\n";
            }

            if (pending11p) {
                pending11p = false;
                report11pResult(false);

                EV_INFO
                    << "[AHV2X-ACM] 802.11p timeout"
                    << " q11p=" << q11p
                    << " window=" << history11p.size()
                    << "\n";
            }

            return;
        }

        if (msg == timeoutLoRa) {

            if (exp01DiagnosticsEnabled) {
                EV_INFO
                    << "[EXP01_FEEDBACK]"
                    << " acmModuleId=" << getId()
                    << " acmModulePath=" << getFullPath()
                    << " simulationTime=" << simTime()
                    << " simulationTimeUnit=s"
                    << " interface=LORA"
                    << " eventType=TIMEOUT"
                    << " outcome=" << (pendingLoRa ? "TIMEOUT_APPLIED" : "IGNORED_NO_PENDING")
                    << " contextGenerated=" << generated
                    << " contextMessageClass=" << (currentMessageIsCritical ? "CRITICAL" : "TELEMETRY")
                    << " pendingBefore=" << (pendingLoRa ? 1 : 0)
                    << " correlation=UNVERIFIED"
                    << "\n";
            }

            if (pendingLoRa) {
                pendingLoRa = false;
                reportLoRaResult(false);

                EV_INFO
                    << "[AHV2X-ACM] LoRa timeout"
                    << " qLoRa=" << qLoRa
                    << " window=" << historyLoRa.size()
                    << "\n";
            }

            return;
        }

        if (msg == sendTimer) {

            // Resolve LoRa MAC address lazily, after all submodules
            // have completed initialization.
            if (ownLoRaAddress.empty()) {

                cModule *nic =
                    getParentModule()->getSubmodule("LoRaNic");

                if (nic == nullptr)
                    throw cRuntimeError(
                        "AdaptiveCommunicationManager: LoRaNic not found");

                cModule *macModule =
                    nic->getSubmodule("mac");

                if (macModule == nullptr)
                    throw cRuntimeError(
                        "AdaptiveCommunicationManager: LoRaNic.mac not found");

                auto loraMac =
                    check_and_cast<LoRaMac *>(macModule);

                ownLoRaAddress =
                    loraMac->getAddress().str();

                EV_INFO
                    << "[AHV2X-ACM] ownLoRaAddress="
                    << ownLoRaAddress
                    << "\n";
            }

            if (exp01DiagnosticsEnabled && (pending11p || pendingLoRa)) {
                EV_INFO
                    << "[EXP01_PENDING]"
                    << " acmModuleId=" << getId()
                    << " acmModulePath=" << getFullPath()
                    << " simulationTime=" << simTime()
                    << " simulationTimeUnit=s"
                    << " eventType=NEW_GENERATION_WITH_PENDING"
                    << " contextGenerated=" << generated
                    << " contextMessageClass=" << (currentMessageIsCritical ? "CRITICAL" : "TELEMETRY")
                    << " pending11p=" << (pending11p ? 1 : 0)
                    << " pendingLoRa=" << (pendingLoRa ? 1 : 0)
                    << " correlation=UNVERIFIED"
                    << "\n";
            }

            generated++;

            // ========================================================
            // Determine application-message class and requirements
            // ========================================================

            const std::string trafficMode =
                par("trafficMode").stdstringValue();

            if (trafficMode == "TELEMETRY_ONLY") {
                currentMessageIsCritical = false;
            }
            else if (trafficMode == "CRITICAL_ONLY") {
                currentMessageIsCritical = true;
            }
            else if (trafficMode == "MIXED") {

                const double pCritical =
                    par("criticalMessageProbability").doubleValue();

                currentMessageIsCritical =
                    uniform(0.0, 1.0, 1) < pCritical;
            }
            else {
                throw cRuntimeError(
                    "AdaptiveCommunicationManager: "
                    "invalid trafficMode='%s'",
                    trafficMode.c_str());
            }

            if (currentMessageIsCritical) {

                currentRequiredReliability =
                    par("criticalReliability").doubleValue();

                currentRequiredLatency =
                    par("criticalLatency");

                generatedCritical++;
            }
            else {

                currentRequiredReliability =
                    par("telemetryReliability").doubleValue();

                currentRequiredLatency =
                    par("telemetryLatency");

                generatedTelemetry++;
            }

            // Start RSR accounting for the newly generated message.
            currentMessageSatisfied = false;
            currentMessageUses11p = false;
            currentMessageUsesLoRa = false;

            EV_INFO
                << "[AHV2X-TRAFFIC] class="
                << (currentMessageIsCritical
                    ? "CRITICAL"
                    : "TELEMETRY")
                << " r_m=" << currentRequiredReliability
                << " tau_m=" << currentRequiredLatency
                << " generated=" << generated
                << "\n";


            // ========================================================
            // Create INET packet
            // ========================================================

            auto packet =
                new Packet(
                    currentMessageIsCritical
                    ? "AHV2X-LoRa-Critical"
                    : "AHV2X-LoRa-Telemetry");

            /*
             * Store generation time in the packet creation time.
             * This can later be used to estimate end-to-end delay
             * when a packet is delivered back to this module.
             */


            // ========================================================
            // Payload
            // ========================================================

            const auto& payload =
                makeShared<BytesChunk>(
                    std::vector<uint8_t>(
                        payloadBytes,
                        0x01));

            packet->insertAtBack(payload);


            // ========================================================
            // LoRa physical parameters
            // ========================================================

            auto loraTag =
                packet->addTagIfAbsent<LoRaTag>();

            // LoRa bandwidth: 125 kHz
            loraTag->setBandwidth(
                Hz(125000));

            // Carrier frequency: 868 MHz
            loraTag->setCenterFrequency(
                Hz(868000000));

            // Spreading Factor
            loraTag->setSpreadFactor(spreadingFactor);

            // FLoRa representation of coding rate 4/5
            loraTag->setCodeRendundance(1);

            // 14 dBm ≈ 25.1189 mW
            loraTag->setPower(
                mW(25.1189));

            loraTag->setUseHeader(true);


            // ========================================================
            // Send through LoRa interface
            // ========================================================

            // ========================================================
            // Distance from vehicle to LoRa gateway
            // ========================================================

            auto mobilityModule =
                getParentModule()->getSubmodule("inetMobility");

            auto mobility =
                check_and_cast<IMobility *>(mobilityModule);

            Coord vehiclePos =
                mobility->getCurrentPosition();

            const double gatewayX = 2000.0;
            const double gatewayY = 0.0;

            const double dx =
                vehiclePos.x - gatewayX;

            const double dy =
                vehiclePos.y - gatewayY;

            const double distanceToGateway =
                std::sqrt(dx * dx + dy * dy);

            EV_INFO
                << "[AHV2X-DIST] "
                << "t=" << simTime()
                << ", node="
                << getParentModule()->getFullName()
                << ", x=" << vehiclePos.x
                << ", y=" << vehiclePos.y
                << ", distance="
                << distanceToGateway
                << " m"
                << ", sf="
                << loraTag->getSpreadFactor()
                << "\n";

            std::ofstream distanceFile(
                "distance_tx.csv",
                std::ios::app);

            distanceFile
                << simTime().dbl() << ","
                << getParentModule()->getFullName() << ","
                << vehiclePos.x << ","
                << vehiclePos.y << ","
                << distanceToGateway << ","
                << loraTag->getSpreadFactor()
                << "\n";

            distanceFile.close();

            // ========================================================
            // AH-V2X Adaptive Communication Manager
            // ========================================================

            const double requiredReliability =
                currentRequiredReliability;

            const double q11pCurrent =
                currentMessageIsCritical
                ? q11pCritical
                : q11pTelemetry;

            const double qLoRaCurrent =
                currentMessageIsCritical
                ? qLoRaCritical
                : qLoRaTelemetry;

            bool use11p = false;
            bool useLoRa = false;
            const char *decisionReason = "UNCLASSIFIED";

            const std::string strategyMode =
                par("strategyMode").stdstringValue();

            if (strategyMode == "11P_ONLY") {

                use11p = true;
                selected11p++;

                if (exp01DiagnosticsEnabled)
                    decisionReason = "FIXED_STRATEGY";
                EV_INFO
                    << "[AHV2X-ACM] decision=11P"
                    << " reason=FIXED_STRATEGY"
                    << "\n";
            }
            else if (strategyMode == "LORA_ONLY") {

                useLoRa = true;
                selectedLoRa++;

                if (exp01DiagnosticsEnabled)
                    decisionReason = "FIXED_STRATEGY";
                EV_INFO
                    << "[AHV2X-ACM] decision=LORA"
                    << " reason=FIXED_STRATEGY"
                    << "\n";
            }
            else if (strategyMode == "STATIC_HYBRID") {

                use11p = true;
                useLoRa = true;
                selectedDual++;

                if (exp01DiagnosticsEnabled)
                    decisionReason = "STATIC_HYBRID";
                EV_INFO
                    << "[AHV2X-ACM] decision=DUAL"
                    << " reason=STATIC_HYBRID"
                    << "\n";
            }
            else if (strategyMode == "UTILITY_ADAPTIVE") {

                /*
                 * Requirement-aware utility strategy.
                 *
                 * The feasibility test remains unchanged. Utility is used
                 * only when both physical interfaces individually satisfy
                 * the current message requirements.
                 */

                const bool learningPhase =
                    learningDecisionCounter < learningDecisionLimit;

                if (learningPhase) {

                    learningDecisionCounter++;

                    use11p = true;
                    useLoRa = true;
                    selectedDual++;

                    if (exp01DiagnosticsEnabled)
                        decisionReason = "LEARNING";
                    EV_INFO
                        << "[AHV2X-UTILITY] decision=DUAL"
                        << " reason=LEARNING"
                        << " learning=" << learningDecisionCounter
                        << "/" << learningDecisionLimit
                        << " q11p=" << q11p
                        << " qLoRa=" << qLoRa
                        << "\n";
                }
                else {

                    adaptiveDecisionCounter++;

                    const bool explorationDecision =
                        (adaptiveDecisionCounter % explorationPeriod) == 0;

                    const simtime_t requiredLatency =
                        currentRequiredLatency;

                    const bool valid11p =
                        q11pCurrent >= requiredReliability &&
                        hasDelay11p &&
                        lastDelay11p <= requiredLatency;

                    const bool validLoRa =
                        qLoRaCurrent >= requiredReliability &&
                        hasDelayLoRa &&
                        lastDelayLoRa <= requiredLatency;

                    if (explorationDecision) {

                        use11p = true;
                        useLoRa = true;
                        selectedDual++;

                        if (exp01DiagnosticsEnabled)
                            decisionReason = "EXPLORATION";
                        EV_INFO
                            << "[AHV2X-UTILITY] decision=DUAL"
                            << " reason=EXPLORATION"
                            << " counter=" << adaptiveDecisionCounter
                            << " q11p=" << q11p
                            << " qLoRa=" << qLoRa
                            << "\n";
                    }
                    else if (valid11p && validLoRa) {

                        /*
                         * Both interfaces are feasible. Unlike the original
                         * ADAPTIVE strategy, which selects the lower-delay
                         * interface, UTILITY_ADAPTIVE considers:
                         *
                         *   1) reliability margin above r_m,
                         *   2) latency margin below tau_m, and
                         *   3) normalized radio-use cost.
                         */

                        const double wReliability =
                            par("utilityWeightReliability").doubleValue();

                        const double wLatency =
                            par("utilityWeightLatency").doubleValue();

                        const double wCost =
                            par("utilityWeightCost").doubleValue();

                        const double cost11p =
                            par("utilityCost11p").doubleValue();

                        const double costLoRa =
                            par("utilityCostLoRa").doubleValue();

                        const double reliabilityDenominator =
                            1.0 - requiredReliability;

                        if (reliabilityDenominator <= 0.0) {
                            throw cRuntimeError(
                                "UTILITY_ADAPTIVE requires "
                                "requiredReliability < 1.0");
                        }

                        const double latencyLimit =
                            requiredLatency.dbl();

                        if (latencyLimit <= 0.0) {
                            throw cRuntimeError(
                                "UTILITY_ADAPTIVE requires "
                                "requiredLatency > 0");
                        }

                        const double reliabilityMargin11p =
                            (q11pCurrent - requiredReliability) /
                            reliabilityDenominator;

                        const double reliabilityMarginLoRa =
                            (qLoRaCurrent - requiredReliability) /
                            reliabilityDenominator;

                        const double latencyMargin11p =
                            (latencyLimit - lastDelay11p.dbl()) /
                            latencyLimit;

                        const double latencyMarginLoRa =
                            (latencyLimit - lastDelayLoRa.dbl()) /
                            latencyLimit;

                        const double utility11p =
                            wReliability * reliabilityMargin11p +
                            wLatency * latencyMargin11p -
                            wCost * cost11p;

                        const double utilityLoRa =
                            wReliability * reliabilityMarginLoRa +
                            wLatency * latencyMarginLoRa -
                            wCost * costLoRa;

                        utilityComparisons++;

                        if (utility11p >= utilityLoRa) {

                            use11p = true;
                            selected11p++;
                            utility11pWins++;

                            if (exp01DiagnosticsEnabled)
                                decisionReason = "MAX_UTILITY";
                            EV_INFO
                                << "[AHV2X-UTILITY] decision=11P"
                                << " reason=MAX_UTILITY"
                                << " U11p=" << utility11p
                                << " ULoRa=" << utilityLoRa
                                << " q11p=" << q11p
                                << " qLoRa=" << qLoRa
                                << " d11p=" << lastDelay11p
                                << " dLoRa=" << lastDelayLoRa
                                << "\n";
                        }
                        else {

                            useLoRa = true;
                            selectedLoRa++;
                            utilityLoRaWins++;

                            if (exp01DiagnosticsEnabled)
                                decisionReason = "MAX_UTILITY";
                            EV_INFO
                                << "[AHV2X-UTILITY] decision=LORA"
                                << " reason=MAX_UTILITY"
                                << " U11p=" << utility11p
                                << " ULoRa=" << utilityLoRa
                                << " q11p=" << q11p
                                << " qLoRa=" << qLoRa
                                << " d11p=" << lastDelay11p
                                << " dLoRa=" << lastDelayLoRa
                                << "\n";
                        }
                    }
                    else if (valid11p) {

                        use11p = true;
                        selected11p++;

                        if (exp01DiagnosticsEnabled)
                            decisionReason = "ONLY_FEASIBLE";
                        EV_INFO
                            << "[AHV2X-UTILITY] decision=11P"
                            << " reason=ONLY_FEASIBLE"
                            << " q11p=" << q11p
                            << " qLoRa=" << qLoRa
                            << "\n";
                    }
                    else if (validLoRa) {

                        useLoRa = true;
                        selectedLoRa++;

                        if (exp01DiagnosticsEnabled)
                            decisionReason = "ONLY_FEASIBLE";
                        EV_INFO
                            << "[AHV2X-UTILITY] decision=LORA"
                            << " reason=ONLY_FEASIBLE"
                            << " q11p=" << q11p
                            << " qLoRa=" << qLoRa
                            << "\n";
                    }
                    else {

                        /*
                         * Neither physical interface currently satisfies
                         * the message-specific feasibility criterion.
                         * Dual remains a redundancy fallback.
                         */

                        use11p = true;
                        useLoRa = true;
                        selectedDual++;

                        if (exp01DiagnosticsEnabled)
                            decisionReason = "NO_SINGLE_FEASIBLE";
                        EV_INFO
                            << "[AHV2X-UTILITY] decision=DUAL"
                            << " reason=NO_SINGLE_FEASIBLE"
                            << " q11p=" << q11p
                            << " qLoRa=" << qLoRa
                            << " required=" << requiredReliability
                            << "\n";
                    }
                }
            }

            else if (strategyMode == "BEST_LINK_ADAPTIVE") {

                /*
                 * Link-aware adaptive baseline.
                 *
                 * This strategy deliberately ignores application-specific
                 * reliability and latency requirements. It selects the
                 * interface with the highest aggregate observed reliability.
                 * Delay is used only as a tie-breaker.
                 *
                 * Unlike AH-V2X UTILITY_ADAPTIVE, this baseline does not use
                 * currentRequiredReliability, currentRequiredLatency, or
                 * class-specific reliability estimates for selection.
                 */

                const bool learningPhase =
                    learningDecisionCounter < learningDecisionLimit;

                if (learningPhase) {

                    learningDecisionCounter++;

                    use11p = true;
                    useLoRa = true;
                    selectedDual++;

                    if (exp01DiagnosticsEnabled)
                        decisionReason = "LEARNING";
                    EV_INFO
                        << "[AHV2X-BESTLINK] decision=DUAL"
                        << " reason=LEARNING"
                        << " learning=" << learningDecisionCounter
                        << "/" << learningDecisionLimit
                        << " q11p=" << q11p
                        << " qLoRa=" << qLoRa
                        << "\n";
                }
                else {

                    adaptiveDecisionCounter++;

                    const bool explorationDecision =
                        (adaptiveDecisionCounter % explorationPeriod) == 0;

                    if (explorationDecision) {

                        use11p = true;
                        useLoRa = true;
                        selectedDual++;

                        if (exp01DiagnosticsEnabled)
                            decisionReason = "EXPLORATION";
                        EV_INFO
                            << "[AHV2X-BESTLINK] decision=DUAL"
                            << " reason=EXPLORATION"
                            << " q11p=" << q11p
                            << " qLoRa=" << qLoRa
                            << "\n";
                    }
                    else {

                        bool choose11p = false;

                        if (q11p > qLoRa) {
                            choose11p = true;
                        }
                        else if (qLoRa > q11p) {
                            choose11p = false;
                        }
                        else {
                            /*
                             * Equal reliability: use observed delay only
                             * as a link-level tie-breaker.
                             */
                            if (hasDelay11p && hasDelayLoRa) {
                                choose11p =
                                    lastDelay11p <= lastDelayLoRa;
                            }
                            else if (hasDelay11p) {
                                choose11p = true;
                            }
                            else if (hasDelayLoRa) {
                                choose11p = false;
                            }
                            else {
                                /*
                                 * Deterministic tie-break before delay
                                 * observations are available.
                                 */
                                choose11p = true;
                            }
                        }

                        if (choose11p) {

                            use11p = true;
                            selected11p++;

                            if (exp01DiagnosticsEnabled)
                                decisionReason = "BEST_LINK";
                            EV_INFO
                                << "[AHV2X-BESTLINK] decision=11P"
                                << " reason=BEST_LINK"
                                << " q11p=" << q11p
                                << " qLoRa=" << qLoRa
                                << " d11p=" << lastDelay11p
                                << " dLoRa=" << lastDelayLoRa
                                << "\n";
                        }
                        else {

                            useLoRa = true;
                            selectedLoRa++;

                            if (exp01DiagnosticsEnabled)
                                decisionReason = "BEST_LINK";
                            EV_INFO
                                << "[AHV2X-BESTLINK] decision=LORA"
                                << " reason=BEST_LINK"
                                << " q11p=" << q11p
                                << " qLoRa=" << qLoRa
                                << " d11p=" << lastDelay11p
                                << " dLoRa=" << lastDelayLoRa
                                << "\n";
                        }
                    }
                }
            }

            else if (strategyMode == "ADAPTIVE") {

                /*
                 * Exploration phase.
                 *
                 * Until both interfaces have produced enough observations,
                 * transmit redundantly so that the ACM can estimate q11p
                 * and qLoRa without starving either technology.
                 */
                const bool learningPhase =
                    learningDecisionCounter < learningDecisionLimit;

                if (learningPhase) {

                    learningDecisionCounter++;

                    use11p = true;
                    useLoRa = true;
                    selectedDual++;

                    if (exp01DiagnosticsEnabled)
                        decisionReason = "LEARNING";
                    EV_INFO
                        << "[AHV2X-ACM] decision=DUAL"
                        << " reason=LEARNING"
                        << " learning=" << learningDecisionCounter
                        << "/" << learningDecisionLimit
                        << " q11p=" << q11p
                        << " qLoRa=" << qLoRa
                        << " w11p=" << history11p.size()
                        << " wLoRa=" << historyLoRa.size()
                        << "\n";
                }
                else {

                    adaptiveDecisionCounter++;

                    const bool explorationDecision =
                        (adaptiveDecisionCounter % explorationPeriod) == 0;

                    const simtime_t requiredLatency =
                        currentRequiredLatency;

                    const bool valid11p =
                        q11pCurrent >= requiredReliability &&
                        hasDelay11p &&
                        lastDelay11p <= requiredLatency;

                    const bool validLoRa =
                        qLoRaCurrent >= requiredReliability &&
                        hasDelayLoRa &&
                        lastDelayLoRa <= requiredLatency;

                    if (explorationDecision) {

                        use11p = true;
                        useLoRa = true;
                        selectedDual++;

                        if (exp01DiagnosticsEnabled)
                            decisionReason = "EXPLORATION";
                        EV_INFO
                            << "[AHV2X-ACM] decision=DUAL"
                            << " reason=EXPLORATION"
                            << " counter=" << adaptiveDecisionCounter
                            << " q11p=" << q11p
                            << " qLoRa=" << qLoRa
                            << "\n";
                    }
                    else if (valid11p && validLoRa) {

                        /*
                         * Both interfaces satisfy the message-specific
                         * reliability and latency requirements.
                         *
                         * Select the feasible interface with the lowest
                         * recently observed communication delay instead of
                         * imposing a fixed IEEE 802.11p preference.
                         */
                        if (lastDelay11p <= lastDelayLoRa) {

                            use11p = true;
                            selected11p++;

                            if (exp01DiagnosticsEnabled)
                                decisionReason = "LOWER_DELAY";
                            EV_INFO
                                << "[AHV2X-ACM] decision=11P"
                                << " reason=LOWER_DELAY"
                                << " q11p=" << q11p
                                << " qLoRa=" << qLoRa
                                << " d11p=" << lastDelay11p
                                << " dLoRa=" << lastDelayLoRa
                                << "\n";
                        }
                        else {

                            useLoRa = true;
                            selectedLoRa++;

                            if (exp01DiagnosticsEnabled)
                                decisionReason = "LOWER_DELAY";
                            EV_INFO
                                << "[AHV2X-ACM] decision=LORA"
                                << " reason=LOWER_DELAY"
                                << " q11p=" << q11p
                                << " qLoRa=" << qLoRa
                                << " d11p=" << lastDelay11p
                                << " dLoRa=" << lastDelayLoRa
                                << "\n";
                        }
                    }
                    else if (valid11p) {

                        use11p = true;
                        selected11p++;

                        if (exp01DiagnosticsEnabled)
                            decisionReason = "ONLY_FEASIBLE";
                        EV_INFO
                            << "[AHV2X-ACM] decision=11P"
                            << " reason=ONLY_FEASIBLE"
                            << " q11p=" << q11p
                            << " qLoRa=" << qLoRa
                            << "\n";
                    }
                    else if (validLoRa) {

                        useLoRa = true;
                        selectedLoRa++;

                        if (exp01DiagnosticsEnabled)
                            decisionReason = "ONLY_FEASIBLE";
                        EV_INFO
                            << "[AHV2X-ACM] decision=LORA"
                            << " reason=ONLY_FEASIBLE"
                            << " q11p=" << q11p
                            << " qLoRa=" << qLoRa
                            << "\n";
                    }
                    else {

                        /*
                         * Neither individual interface currently satisfies
                         * the operational envelope. Dual transmission is used
                         * as a redundancy fallback; it is not assumed to
                         * mathematically guarantee the required reliability.
                         */
                        use11p = true;
                        useLoRa = true;
                        selectedDual++;

                        if (exp01DiagnosticsEnabled)
                            decisionReason = "NO_SINGLE_FEASIBLE";
                        EV_INFO
                            << "[AHV2X-ACM] decision=DUAL"
                            << " reason=NO_SINGLE_FEASIBLE"
                            << " q11p=" << q11p
                            << " qLoRa=" << qLoRa
                            << " required=" << requiredReliability
                            << "\n";
                    }
                }
            }
            else {
                throw cRuntimeError(
                    "AdaptiveCommunicationManager: invalid strategyMode='%s'",
                    strategyMode.c_str());
            }

            // ========================================================
            // RSR: store technologies selected for this message
            // ========================================================

            currentMessageUses11p = use11p;
            currentMessageUsesLoRa = useLoRa;

            // Record the selected mode according to message class.
            if (currentMessageIsCritical) {

                if (use11p && useLoRa)
                    criticalSelectedDual++;
                else if (use11p)
                    criticalSelected11p++;
                else if (useLoRa)
                    criticalSelectedLoRa++;
            }
            else {

                if (use11p && useLoRa)
                    telemetrySelectedDual++;
                else if (use11p)
                    telemetrySelected11p++;
                else if (useLoRa)
                    telemetrySelectedLoRa++;
            }


            // EXP01 decision-level diagnostics.
            if (exp01DiagnosticsEnabled) {
                const long decisionIndex =
                    selected11p + selectedLoRa + selectedDual;

                const char *selectedInterface =
                    use11p && useLoRa ? "DUAL" :
                    use11p ? "IEEE80211P" :
                    useLoRa ? "LORA" : "NONE";

                EV_INFO
                    << "[EXP01_DECISION]"
                    << " decisionIndex=" << decisionIndex
                    << " simulationTime=" << simTime()
                    << " simulationTimeUnit=s"
                    << " acmModuleId=" << getId()
                    << " acmModulePath=" << getFullPath()
                    << " vehicleIdentifier=" << getParentModule()->getFullName()
                    << " strategyMode=" << strategyMode
                    << " messageClass="
                    << (currentMessageIsCritical ? "CRITICAL" : "TELEMETRY")
                    << " selectedInterface=" << selectedInterface
                    << " decisionReason=" << decisionReason
                    << " learningDecisionCounter="
                    << learningDecisionCounter
                    << " adaptiveDecisionCounter="
                    << adaptiveDecisionCounter
                    << " messageIdentifier=unavailable"
                    << "\n";
            }

            // ========================================================
            // IEEE 802.11p transmission
            // ========================================================

            const long exp01Sent11pBefore = sent11p;
            const long exp01SentLoRaBefore = sentLoRa;

            if (use11p && app11p != nullptr) {

                app11p->sendFromACM();

                sent11p++;

                pending11p = true;

                if (timeout11p->isScheduled())
                    cancelEvent(timeout11p);

                scheduleAt(
                    simTime() + reliabilityTimeout11p,
                    timeout11p);

                EV_INFO
                    << "[AHV2X-ACM] selected IEEE 802.11p"
                    << " sent11p=" << sent11p
                    << "\n";
            }

            // ========================================================
            // LoRa transmission
            // ========================================================

            if (useLoRa) {

                send(packet, "loraOut");

                packet = nullptr;

                sentLoRa++;

                pendingLoRa = true;

                if (timeoutLoRa->isScheduled())
                    cancelEvent(timeoutLoRa);

                scheduleAt(
                    simTime() + reliabilityTimeoutLoRa,
                    timeoutLoRa);

                EV_INFO
                    << "[AHV2X-ACM] selected LoRa"
                    << " sentLoRa=" << sentLoRa
                    << "\n";
            }

            /*
             * The packet object belongs to the ACM only when LoRa was
             * not selected. send() transfers ownership to OMNeT++.
             */
            if (packet != nullptr) {
                delete packet;
                packet = nullptr;
            }


            if (exp01DiagnosticsEnabled) {
                const long requested11p = sent11p - exp01Sent11pBefore;
                const long requestedLoRa = sentLoRa - exp01SentLoRaBefore;
                EV_INFO
                    << "[EXP01_TX]"
                    << " acmModuleId=" << getId()
                    << " acmModulePath=" << getFullPath()
                    << " decisionIndex=" << (selected11p + selectedLoRa + selectedDual)
                    << " simulationTime=" << simTime()
                    << " simulationTimeUnit=s"
                    << " selected11p=" << (use11p ? 1 : 0)
                    << " selectedLoRa=" << (useLoRa ? 1 : 0)
                    << " app11pAvailable=" << (app11p != nullptr ? 1 : 0)
                    << " sent11pBefore=" << exp01Sent11pBefore
                    << " sent11pAfter=" << sent11p
                    << " sentLoRaBefore=" << exp01SentLoRaBefore
                    << " sentLoRaAfter=" << sentLoRa
                    << " requested11p=" << requested11p
                    << " requestedLoRa=" << requestedLoRa
                    << " totalRequests=" << (requested11p + requestedLoRa)
                    << " selectionMatchesRequests="
                    << ((requested11p == (use11p ? 1 : 0) &&
                         requestedLoRa == (useLoRa ? 1 : 0)) ? 1 : 0)
                    << "\n";
            }

            // ========================================================
            // Next periodic transmission
            // ========================================================

            /*
             * DO NOT randomize this interval.
             *
             * The random phase was introduced only for the first
             * transmission. The experimental message generation rate
             * remains exactly messageInterval afterwards.
             */

            scheduleAt(
                simTime() + messageInterval,
                sendTimer);

            return;
        }


        // ============================================================
        // Packet received from LoRa interface
        // ============================================================

        // ============================================================
        // Infrastructure feedback
        // ============================================================

// ============================================================
// Infrastructure feedback
// ============================================================

if (msg->arrivedOn("feedbackIn")) {

    if (std::string(msg->getName()) == "AHV2X-11P-SUCCESS") {

        if (!pending11p) {
            if (exp01DiagnosticsEnabled) {
                EV_INFO
                    << "[EXP01_FEEDBACK]"
                    << " acmModuleId=" << getId()
                    << " acmModulePath=" << getFullPath()
                    << " simulationTime=" << simTime()
                    << " simulationTimeUnit=s"
                    << " interface=IEEE80211P eventType=SUCCESS_FEEDBACK"
                    << " outcome=IGNORED_NO_PENDING"
                    << " contextGenerated=" << generated
                    << " contextMessageClass=" << (currentMessageIsCritical ? "CRITICAL" : "TELEMETRY")
                    << " pendingBefore=0 correlation=UNVERIFIED"
                    << "\n";
            }
            delete msg;
            return;
        }

        pending11p = false;

        if (timeout11p->isScheduled())
            cancelEvent(timeout11p);

        lastDelay11p =
            SimTime(msg->par("delay").doubleValue());

        const simtime_t requiredLatency =
            currentRequiredLatency;

        const bool deliveredWithinDeadline11p =
            lastDelay11p <= requiredLatency;

        if (exp01DiagnosticsEnabled) {
            EV_INFO
                << "[EXP01_FEEDBACK]"
                << " acmModuleId=" << getId()
                << " acmModulePath=" << getFullPath()
                << " simulationTime=" << simTime()
                << " simulationTimeUnit=s"
                << " interface=IEEE80211P eventType=SUCCESS_FEEDBACK"
                << " outcome=ACCEPTED_FEEDBACK"
                << " contextGenerated=" << generated
                << " contextMessageClass=" << (currentMessageIsCritical ? "CRITICAL" : "TELEMETRY")
                << " pendingBefore=1"
                << " feedbackDelay=" << lastDelay11p
                << " requiredLatency=" << requiredLatency
                << " delayUnit=s"
                << " deadlineSatisfied=" << (deliveredWithinDeadline11p ? 1 : 0)
                << " correlation=UNVERIFIED"
                << "\n";
        }

        if (currentMessageIsCritical) {
            if (deliveredWithinDeadline11p)
                critical11pDeadlineSuccess++;
            else
                critical11pDeadlineMiss++;
        }
        else {
            if (deliveredWithinDeadline11p)
                telemetry11pDeadlineSuccess++;
            else
                telemetry11pDeadlineMiss++;
        }

        report11pResult(deliveredWithinDeadline11p);

        if (currentMessageUses11p &&
            !currentMessageSatisfied &&
            deliveredWithinDeadline11p) {

            currentMessageSatisfied = true;
            satisfiedMessages++;

            if (currentMessageIsCritical)
                satisfiedCritical++;
            else
                satisfiedTelemetry++;

            EV_INFO
                << "[AHV2X-RSR] message satisfied by 802.11p"
                << " delay=" << lastDelay11p
                << " requirement=" << requiredLatency
                << " satisfied=" << satisfiedMessages
                << " generated=" << generated
                << "\n";
        }

        accumulatedDelay11p += lastDelay11p;
        successful11p++;
        hasDelay11p = true;

        EV_INFO
            << "[AHV2X-ACM] 802.11p success feedback received"
            << " delay=" << lastDelay11p
            << " q11p=" << q11p
            << " window=" << history11p.size()
            << "\n";
    }

    else if (std::string(msg->getName()) == "AHV2X-LORA-SUCCESS") {

        const char *address =
            msg->par("address").stringValue();

        if (exp01DiagnosticsEnabled && !(ownLoRaAddress == address && pendingLoRa)) {
            EV_INFO
                << "[EXP01_FEEDBACK]"
                << " acmModuleId=" << getId()
                << " acmModulePath=" << getFullPath()
                << " simulationTime=" << simTime()
                << " simulationTimeUnit=s"
                << " interface=LORA eventType=SUCCESS_FEEDBACK"
                << " outcome=" << (ownLoRaAddress == address ? "IGNORED_NO_PENDING" : "IGNORED_ADDRESS_MISMATCH")
                << " contextGenerated=" << generated
                << " contextMessageClass=" << (currentMessageIsCritical ? "CRITICAL" : "TELEMETRY")
                << " pendingBefore=" << (pendingLoRa ? 1 : 0)
                << " addressMatches=" << (ownLoRaAddress == address ? 1 : 0)
                << " correlation=UNVERIFIED"
                << "\n";
        }

        if (ownLoRaAddress == address && pendingLoRa) {

            pendingLoRa = false;

            if (timeoutLoRa->isScheduled())
                cancelEvent(timeoutLoRa);

            lastDelayLoRa =
                SimTime(msg->par("delay").doubleValue());

            const simtime_t requiredLatency =
                currentRequiredLatency;

            const bool deliveredWithinDeadlineLoRa =
                lastDelayLoRa <= requiredLatency;

            if (exp01DiagnosticsEnabled) {
                EV_INFO
                    << "[EXP01_FEEDBACK]"
                    << " acmModuleId=" << getId()
                    << " acmModulePath=" << getFullPath()
                    << " simulationTime=" << simTime()
                    << " simulationTimeUnit=s"
                    << " interface=LORA eventType=SUCCESS_FEEDBACK"
                    << " outcome=ACCEPTED_FEEDBACK"
                    << " contextGenerated=" << generated
                    << " contextMessageClass=" << (currentMessageIsCritical ? "CRITICAL" : "TELEMETRY")
                    << " pendingBefore=1"
                    << " feedbackDelay=" << lastDelayLoRa
                    << " requiredLatency=" << requiredLatency
                    << " delayUnit=s"
                    << " deadlineSatisfied=" << (deliveredWithinDeadlineLoRa ? 1 : 0)
                    << " correlation=UNVERIFIED"
                    << "\n";
            }

            if (currentMessageIsCritical) {
                if (deliveredWithinDeadlineLoRa)
                    criticalLoRaDeadlineSuccess++;
                else
                    criticalLoRaDeadlineMiss++;
            }
            else {
                if (deliveredWithinDeadlineLoRa)
                    telemetryLoRaDeadlineSuccess++;
                else
                    telemetryLoRaDeadlineMiss++;
            }

            reportLoRaResult(deliveredWithinDeadlineLoRa);

            if (currentMessageUsesLoRa &&
                !currentMessageSatisfied &&
                deliveredWithinDeadlineLoRa) {

                currentMessageSatisfied = true;
                satisfiedMessages++;

                if (currentMessageIsCritical)
                    satisfiedCritical++;
                else
                    satisfiedTelemetry++;

                EV_INFO
                    << "[AHV2X-RSR] message satisfied by LoRa"
                    << " delay=" << lastDelayLoRa
                    << " requirement=" << requiredLatency
                    << " satisfied=" << satisfiedMessages
                    << " generated=" << generated
                    << "\n";
            }

            accumulatedDelayLoRa += lastDelayLoRa;
            successfulLoRa++;
            hasDelayLoRa = true;

            EV_INFO
                << "[AHV2X-ACM] LoRa success feedback received"
                << " delay=" << lastDelayLoRa
                << " address=" << ownLoRaAddress
                << " qLoRa=" << qLoRa
                << " window=" << historyLoRa.size()
                << "\n";
        }
    }

    delete msg;
    return;
}


        // ============================================================
        // Unexpected message
        // ============================================================

        EV_WARN
            << "[AHV2X-ACM] Unexpected message "
            << msg->getName()
            << " received on "
            << (msg->getArrivalGate()
                    ? msg->getArrivalGate()->getFullName()
                    : "unknown gate")
            << "\n";

        delete msg;
    }


    virtual void finish() override
    {
        if (exp01DiagnosticsEnabled) {
            EV_INFO
                << "[EXP01_TERMINATION]"
                << " acmModuleId=" << getId()
                << " acmModulePath=" << getFullPath()
                << " simulationTime=" << simTime()
                << " simulationTimeUnit=s"
                << " eventType=FINISH"
                << " generated=" << generated
                << " selected11p=" << selected11p
                << " selectedLoRa=" << selectedLoRa
                << " selectedDual=" << selectedDual
                << " sent11p=" << sent11p
                << " sentLoRa=" << sentLoRa
                << " successful11p=" << successful11p
                << " successfulLoRa=" << successfulLoRa
                << " satisfiedMessages=" << satisfiedMessages
                << " pending11p=" << (pending11p ? 1 : 0)
                << " pendingLoRa=" << (pendingLoRa ? 1 : 0)
                << "\n";
        }

        double pdr = 0.0;
        double avgDelay = 0.0;

        if (sentLoRa > 0) {
            pdr =
                static_cast<double>(receivedLoRa)
                / static_cast<double>(sentLoRa);
        }

        if (receivedLoRa > 0) {
            avgDelay =
                totalDelay.dbl()
                / static_cast<double>(receivedLoRa);
        }


        // ============================================================
        // Scalars
        // ============================================================

        recordScalar(
            "generated",
            generated);

        const double requirementSatisfactionRatio =
            generated > 0
            ? static_cast<double>(satisfiedMessages)
              / static_cast<double>(generated)
            : 0.0;

        recordScalar(
            "satisfiedMessages",
            satisfiedMessages);

        recordScalar(
            "generatedCritical",
            generatedCritical);

        recordScalar(
            "generatedTelemetry",
            generatedTelemetry);

        recordScalar(
            "satisfiedCritical",
            satisfiedCritical);

        recordScalar(
            "satisfiedTelemetry",
            satisfiedTelemetry);

        const double criticalRSR =
            generatedCritical > 0
            ? static_cast<double>(satisfiedCritical)
              / static_cast<double>(generatedCritical)
            : 0.0;

        const double telemetryRSR =
            generatedTelemetry > 0
            ? static_cast<double>(satisfiedTelemetry)
              / static_cast<double>(generatedTelemetry)
            : 0.0;

        recordScalar(
            "criticalRSR",
            criticalRSR);

        recordScalar(
            "telemetryRSR",
            telemetryRSR);

        recordScalar(
            "requirementSatisfactionRatio",
            requirementSatisfactionRatio);

        recordScalar(
            "sent11p",
            sent11p);

        recordScalar(
            "sentLoRa",
            sentLoRa);

        recordScalar(
            "selected11p",
            selected11p);

        recordScalar(
            "selectedLoRa",
            selectedLoRa);

        recordScalar(
            "selectedDual",
            selectedDual);

        recordScalar(
            "criticalSelected11p",
            criticalSelected11p);

        recordScalar(
            "criticalSelectedLoRa",
            criticalSelectedLoRa);

        recordScalar(
            "criticalSelectedDual",
            criticalSelectedDual);

        recordScalar(
            "telemetrySelected11p",
            telemetrySelected11p);

        recordScalar(
            "telemetrySelectedLoRa",
            telemetrySelectedLoRa);

        recordScalar(
            "telemetrySelectedDual",
            telemetrySelectedDual);

        recordScalar(
            "utilityComparisons",
            utilityComparisons);

        recordScalar(
            "utility11pWins",
            utility11pWins);

        recordScalar(
            "utilityLoRaWins",
            utilityLoRaWins);

        recordScalar(
            "critical11pDeadlineSuccess",
            critical11pDeadlineSuccess);

        recordScalar(
            "critical11pDeadlineMiss",
            critical11pDeadlineMiss);

        recordScalar(
            "telemetry11pDeadlineSuccess",
            telemetry11pDeadlineSuccess);

        recordScalar(
            "telemetry11pDeadlineMiss",
            telemetry11pDeadlineMiss);

        recordScalar(
            "criticalLoRaDeadlineSuccess",
            criticalLoRaDeadlineSuccess);

        recordScalar(
            "criticalLoRaDeadlineMiss",
            criticalLoRaDeadlineMiss);

        recordScalar(
            "telemetryLoRaDeadlineSuccess",
            telemetryLoRaDeadlineSuccess);

        recordScalar(
            "telemetryLoRaDeadlineMiss",
            telemetryLoRaDeadlineMiss);

        recordScalar(
            "finalQ11p",
            q11p);

        recordScalar(
            "finalQLoRa",
            qLoRa);

        recordScalar(
            "finalQ11pCritical",
            q11pCritical);

        recordScalar(
            "finalQ11pTelemetry",
            q11pTelemetry);

        recordScalar(
            "finalQLoRaCritical",
            qLoRaCritical);

        recordScalar(
            "finalQLoRaTelemetry",
            qLoRaTelemetry);

        const double avgDelay11p =
            successful11p > 0
            ? accumulatedDelay11p.dbl()
              / static_cast<double>(successful11p)
            : 0.0;

        const double avgDelayLoRa =
            successfulLoRa > 0
            ? accumulatedDelayLoRa.dbl()
              / static_cast<double>(successfulLoRa)
            : 0.0;

        recordScalar(
            "successful11p",
            successful11p);

        recordScalar(
            "successfulLoRa",
            successfulLoRa);

        recordScalar(
            "avgDelay11p",
            avgDelay11p);

        recordScalar(
            "avgDelayLoRa",
            avgDelayLoRa);

        recordScalar(
            "receivedLoRa",
            receivedLoRa);

        recordScalar(
            "PDR",
            pdr);

        recordScalar(
            "avgDelay",
            avgDelay);


        EV_INFO
            << "[AHV2X-ACM] FINAL STATISTICS: "
            << "generated="
            << generated
            << ", sentLoRa="
            << sentLoRa
            << ", receivedLoRa="
            << receivedLoRa
            << ", PDR="
            << pdr
            << ", avgDelay="
            << avgDelay
            << " s\n";
    }


    virtual ~AdaptiveCommunicationManager()
    {
        if (timeout11p != nullptr) {
            cancelAndDelete(timeout11p);
            timeout11p = nullptr;
        }

        if (timeoutLoRa != nullptr) {
            cancelAndDelete(timeoutLoRa);
            timeoutLoRa = nullptr;
        }

        if (sendTimer != nullptr) {
            cancelAndDelete(sendTimer);
            sendTimer = nullptr;
        }
    }
};


Define_Module(AdaptiveCommunicationManager);
