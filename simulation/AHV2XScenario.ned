import flora.LoRaPhy.LoRaMedium;
import flora.LoraNode.LoRaGW;

import inet.node.inet.StandardHost;
import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;
import inet.node.ethernet.Eth1G;

network AHV2XScenario extends RSUExampleScenario
{
    submodules:

        loraMedium: LoRaMedium {
            @display("p=450,100");
        }

        loRaGW: LoRaGW {
            @display("p=450,250;is=s");
        }

        networkServer: StandardHost {
            @display("p=150,250");
        }

        configurator: Ipv4NetworkConfigurator {
            parameters:
                assignDisjunctSubnetAddresses = false;
            @display("p=300,100");
        }

    connections:

        loRaGW.ethg++ <--> Eth1G <--> networkServer.ethg++;
}
