import inet.linklayer.common.WirelessInterface;

module AHV2XLoRaNic extends WirelessInterface
{
    parameters:
        @display("i=block/ifcard");

        *.interfaceTableModule =
            default(absPath(this.interfaceTableModule));

        radio.typename = default("LoRaRadio");

        radio.antenna.mobilityModule = "^.^.^.inetMobility";

        radio.transmitter.typename = "LoRaTransmitter";
        radio.transmitter.headerLength = 0B;

        radio.receiver.typename = "LoRaReceiver";

        mac.typename = "LoRaMac";

        queue.typename = default("DropTailQueue");
        queue.packetCapacity = default(-1);
}
