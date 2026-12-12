simple AdaptiveCommunicationManager
{
    parameters:
        @display("i=block/switch");

        double criticalReliability = default(0.95);
        double criticalLatency @unit(s) = default(100ms);

        double telemetryReliability = default(0.90);
        double telemetryLatency @unit(s) = default(1s);

        // Application-message traffic profile:
        // "TELEMETRY_ONLY", "CRITICAL_ONLY", or "MIXED"
        string trafficMode = default("TELEMETRY_ONLY");

        // Used only when trafficMode = "MIXED".
        // Probability that a generated application message is critical.
        double criticalMessageProbability = default(0.30);

        int observationWindow = default(20);
        int learningDecisionLimit = default(20);
        int explorationPeriod = default(10);
        bool exp01DiagnosticsEnabled = default(false);

        // Utility-aware interface-selection parameters
        double utilityWeightReliability = default(0.5);
        double utilityWeightLatency = default(0.3);
        double utilityWeightCost = default(0.2);

        // Normalized radio-use cost.
        // These values represent communication-resource use,
        // not measured physical energy consumption.
        double utilityCost11p = default(0.5);
        double utilityCostLoRa = default(0.5);

        double reliabilityTimeout11p @unit(s) = default(100ms);
        double reliabilityTimeoutLoRa @unit(s) = default(3s);

        double messageInterval @unit(s) = default(1s);
        int payloadBytes = default(50);

        int spreadingFactor = default(12);

        // Experimental communication strategy:
        // "11P_ONLY", "LORA_ONLY", "STATIC_HYBRID",
        // "ADAPTIVE", or "UTILITY_ADAPTIVE"
        string strategyMode = default("ADAPTIVE");

    gates:
        input loraIn;
        input feedbackIn;
        output loraOut;
}

