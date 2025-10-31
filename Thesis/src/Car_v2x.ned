package thesis;

import simu5g.nodes.Ue;
import simu5g.stack.LteNicUe;
import simu5g.stack.NRNicUe;
import thesis.CbrVeinsApp;
import org.car2x.veins.modules.mobility.traci.TraCIMobility;
import thesis.TraCIMobilityCompat;


module Car_v2x extends Ue
{
    parameters:
        @display("i=vehicle/car");

        // Override mobility to use TraCI positions
        mobility.typename = default("TraCIMobilityCompat");

        // Application configuration
        numApps = default(1);
        app[0].typename = default("thesis.CbrVeinsApp");
        app[0].sendInterval = default(2s);
        app[0].packetSize = default(256B);
        app[0].localPort = default(4000);
        app[0].destPort = default(3000);

        // LTE NIC
        lteNic.phy.txPower = default(23dBm);
        lteNic.phy.noiseFigure = default(5dB);
        lteNic.phy.maxInterferenceDistance = default(500m);
        lteNic.phy.antennaGain = default(3dB);

        // NR NIC
        nrNic.phy.txPower = default(23dBm);
        nrNic.phy.noiseFigure = default(5dB);
        nrNic.phy.maxInterferenceDistance = default(500m);
        nrNic.phy.antennaGain = default(3dB);

}
