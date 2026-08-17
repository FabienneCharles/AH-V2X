import org.car2x.veins.nodes.Car;
import inet.networklayer.common.InterfaceTable;

module AHV2XVehicle extends Car
{
    parameters:
        @networkNode();
        @display("i=vehicle/car");

    submodules:
        interfaceTable: InterfaceTable {
            @display("p=180,80");
        }

        inetMobility: AHV2XInetMobility {
            parameters:
                mobilityModule = "^.veinsmobility";
                @display("p=180,120");
        }

        acm: AdaptiveCommunicationManager {
            @display("p=180,170");
        }

        LoRaNic: AHV2XLoRaNic {
            parameters:
                @display("p=180,240");
                interfaceTableModule = absPath(".interfaceTable");
                energySourceModule = "";
                radio.radioMediumModule = "^.^.^.loraMedium";
        }

    connections allowunconnected:
        acm.loraOut --> LoRaNic.upperLayerIn;
        LoRaNic.upperLayerOut --> acm.loraIn;
}
