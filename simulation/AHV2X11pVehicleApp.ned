import org.car2x.veins.modules.application.ieee80211p.DemoBaseApplLayer;

simple AHV2X11pVehicleApp extends DemoBaseApplLayer
{
    parameters:
        double startTime @unit(s) = default(60s);
        double sendInterval @unit(s) = default(180s);

        @class(AHV2X11pVehicleApp);
}
