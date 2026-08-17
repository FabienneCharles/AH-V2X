import inet.mobility.base.MobilityBase;

simple AHV2XInetMobility extends MobilityBase
{
    parameters:
        @class(veins::VeinsInetTransparentMobility);
        @signal[mobilityStateChanged](type=inet::MobilityBase);

        bool initFromDisplayString = default(true);

        string mobilityModule;

        double offsetX @unit(m) = default(0m);
        double offsetY @unit(m) = default(0m);
        double offsetZ @unit(m) = default(0m);

        double offsetHeading @unit(deg) = default(0deg);
        double offsetElevation @unit(deg) = default(0deg);
        double offsetBank @unit(deg) = default(0deg);
}
