package thesis;

// For Drawing of Map
import org.car2x.veins.base.connectionManager.ConnectionManager;
import org.car2x.veins.base.modules.BaseWorldUtility;
import org.car2x.veins.modules.mobility.traci.TraCIScenarioManager*;
import org.car2x.veins.modules.obstacle.ObstacleControl;
import org.car2x.veins.modules.world.annotations.AnnotationManager;
import org.car2x.veins.visualizer.roads.RoadsCanvasVisualizer;

// Simu5G Connections
import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;
import simu5g.world.radio.LteChannelControl;
import simu5g.common.carrierAggregation.CarrierAggregation;
import simu5g.common.binder.Binder;
import org.car2x.veins.subprojects.veins_inet.VeinsInetManager;
import org.car2x.veins.subprojects.veins_inet.pedestrians.VeinsInetPedMobility;
// from MultiCell.ned
import inet.networklayer.ipv4.RoutingTableRecorder;
import inet.node.ethernet.Eth10G;
import inet.node.inet.Router;
import inet.node.inet.StandardHost;
import simu5g.nodes.ExtCell; // for neighboring cell towers (we dont need that)
import simu5g.nodes.PgwStandard;

// C-V2X Nodes
import simu5g.nodes.eNodeB;
import simu5g.nodes.NR.gNodeB;

// Car
import simu5g.nodes.cars.Car;
import simu5g.nodes.cars.Pedestrian;

network CellTowers
{
    parameters:
        double playgroundSizeX @unit(m); // x size of the area the nodes are in (in meters)
        double playgroundSizeY @unit(m); // y size of the area the nodes are in (in meters)
        double playgroundSizeZ @unit(m); // z size of the area the nodes are in (in meters)
        @display("bgb=dropUnit(7000),dropUnit(5000)");

    submodules:
		// TraCI and SUMO-related Modules

		//To allow drawing of the map to be included in the simulation background
        world: BaseWorldUtility {
            parameters:
                playgroundSizeX = veins_eval_by_version(veins_omnetpp_buildnum(), "playgroundSizeX", 1525, "parent.playgroundSizeX");
                playgroundSizeY = veins_eval_by_version(veins_omnetpp_buildnum(), "playgroundSizeY", 1525, "parent.playgroundSizeY");
                playgroundSizeZ = veins_eval_by_version(veins_omnetpp_buildnum(), "playgroundSizeZ", 1525, "parent.playgroundSizeZ");
                @display("p=100,50;i=misc/globe");
        }

        annotations: AnnotationManager {
            @display("p=200,50");
        }

        roadsCanvasVisualizer: RoadsCanvasVisualizer {
            @display("p=300,50");
        }

		// TO allow TraCI connection
        connectionManager: ConnectionManager {
            parameters:
                @display("p=400,50;i=abstract/multicast");
                sendDirect = false;
                maxInterfDist = 2600m;
        }

        // To allow obstacles from SUMO to be added
        obstacles: ObstacleControl {
            @display("p=500,50");
        }


		// For C-V2X Connections
        // Veins manager module
        veinsManager: VeinsInetManager {
            @display("p=600,50;is=s");
        }	
        	
		// Simu5G Module; keeps track of all LTE/NR radios in the simulation
		// Models path loss, fading, interference etc.
        channelControl: LteChannelControl {
            @display("p=700,50;i=misc/sun");
        }

        routingRecorder: RoutingTableRecorder {
            @display("p=800,50;is=s");
        }

      	// INET Module; automatically assigns IP Addresses and
		// routing tables to all nodes in network
        configurator: Ipv4NetworkConfigurator {
            @display("p=900,50");
        }

		// SIMU5G Module; keeps track of which UE is connected to which base station,
		// what resources are allocated, and who is in the system
        binder: Binder {
            @display("p=1000,50;i=block/table");
        }

        // Simu5G Module; defines available carriers and frequencies in simulation
        carrierAggregation: CarrierAggregation {
            @display("p=1100,50;i=block/table");
        }

        // C-V2X Connection Interfaces
        server: StandardHost {
            @display("p=212,250;is=n;i=device/server");
        }
        pgw: PgwStandard {
            @display("p=172,500;is=l");
        }
        router: Router {
            @display("p=321,375;i=device/smallrouter");
        }

		// Cell Tower Nodes
		// LTE Towers

        eNodeB1: eNodeB {
            @display("p=1578.5,343.3;is=l");
        }
        eNodeB2: eNodeB {
            @display("p=1576.6,517.2;is=l");
        }

        eNodeB3: eNodeB {
            @display("p=1763.3,677.7;is=l");
        }
        eNodeB4: eNodeB {
            @display("p=1688,1202.2;is=l");
        }

        eNodeB5: eNodeB {
            @display("p=1038.7,1001;is=l");
        }

        eNodeB6: eNodeB {
            @display("p=1721.5,1910;is=l");
        }

        eNodeB7: eNodeB {
            @display("p=215.7,1329;is=l");
        }

        eNodeB8: eNodeB {
            @display("p=258.2,1897.5;is=l");
        }

        eNodeB9: eNodeB {
            @display("p=291.4,2381.5;is=l");
        }

        ped[0]: Pedestrian{
        	@display("i=misc/person");
        }

        // Jeep Node
        //submodule vector to store all cars - will be filled dynamically during simulations
        jeep[0]: Car{
        	@display("i=misc/car");
        }

	// handling handovers between towers
    connections allowunconnected:
        server.pppg++ <--> Eth10G <--> router.pppg++;
        router.pppg++ <--> Eth10G <--> pgw.filterGate;

        // Packet Data Network Gateway (PDN Gateway) to all LTE Towers
        pgw.pppg++ <--> Eth10G <--> eNodeB1.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB2.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB3.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB4.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB5.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB6.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB7.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB8.ppp;
        pgw.pppg++ <--> Eth10G <--> eNodeB9.ppp;

        //# X2 connections
        eNodeB1.x2++ <--> Eth10G <--> eNodeB2.x2++;
        eNodeB1.x2++ <--> Eth10G <--> eNodeB3.x2++;
        eNodeB1.x2++ <--> Eth10G <--> eNodeB4.x2++;
        eNodeB1.x2++ <--> Eth10G <--> eNodeB5.x2++;
        eNodeB1.x2++ <--> Eth10G <--> eNodeB6.x2++;
        eNodeB1.x2++ <--> Eth10G <--> eNodeB7.x2++;
        eNodeB1.x2++ <--> Eth10G <--> eNodeB8.x2++;
        eNodeB1.x2++ <--> Eth10G <--> eNodeB9.x2++;

        eNodeB2.x2++ <--> Eth10G <--> eNodeB3.x2++;
        eNodeB2.x2++ <--> Eth10G <--> eNodeB4.x2++;
        eNodeB2.x2++ <--> Eth10G <--> eNodeB5.x2++;
        eNodeB2.x2++ <--> Eth10G <--> eNodeB6.x2++;
        eNodeB2.x2++ <--> Eth10G <--> eNodeB7.x2++;
        eNodeB2.x2++ <--> Eth10G <--> eNodeB8.x2++;
        eNodeB2.x2++ <--> Eth10G <--> eNodeB9.x2++;

        eNodeB3.x2++ <--> Eth10G <--> eNodeB4.x2++;
        eNodeB3.x2++ <--> Eth10G <--> eNodeB5.x2++;
        eNodeB3.x2++ <--> Eth10G <--> eNodeB6.x2++;
        eNodeB3.x2++ <--> Eth10G <--> eNodeB7.x2++;
        eNodeB3.x2++ <--> Eth10G <--> eNodeB8.x2++;
        eNodeB3.x2++ <--> Eth10G <--> eNodeB9.x2++;

        eNodeB4.x2++ <--> Eth10G <--> eNodeB5.x2++;
        eNodeB4.x2++ <--> Eth10G <--> eNodeB6.x2++;
        eNodeB4.x2++ <--> Eth10G <--> eNodeB7.x2++;
        eNodeB4.x2++ <--> Eth10G <--> eNodeB8.x2++;
        eNodeB4.x2++ <--> Eth10G <--> eNodeB9.x2++;

        eNodeB5.x2++ <--> Eth10G <--> eNodeB6.x2++;
        eNodeB5.x2++ <--> Eth10G <--> eNodeB7.x2++;
        eNodeB5.x2++ <--> Eth10G <--> eNodeB8.x2++;
        eNodeB5.x2++ <--> Eth10G <--> eNodeB9.x2++;

        eNodeB6.x2++ <--> Eth10G <--> eNodeB7.x2++;
        eNodeB6.x2++ <--> Eth10G <--> eNodeB8.x2++;
        eNodeB6.x2++ <--> Eth10G <--> eNodeB9.x2++;

        eNodeB7.x2++ <--> Eth10G <--> eNodeB8.x2++;
        eNodeB7.x2++ <--> Eth10G <--> eNodeB9.x2++;

        eNodeB8.x2++ <--> Eth10G <--> eNodeB9.x2++;


}
