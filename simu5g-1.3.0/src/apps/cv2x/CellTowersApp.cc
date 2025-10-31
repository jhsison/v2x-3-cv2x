//
//                  Simu5G
//
// Authors: Giovanni Nardini, Giovanni Stea, Antonio Virdis (University of Pisa)
//
// This file is part of a software released under the license included in file
// "license.pdf". Please read LICENSE and README files before using it.
// The above files and the present reference are part of the software itself,
// and cannot be removed from it.
//

#include <cmath>
#include <inet/common/ModuleAccess.h>
#include <inet/common/TimeTag_m.h>

#include "apps/cv2x/CellTowersApp.h"

namespace simu5g {

#define round(x)    floor((x) + 0.5)

Define_Module(CellTowersApp);
using namespace inet;
using namespace std;

//sender
simsignal_t CellTowersApp::CellTowersAppGeneratedThroughputSignal_ = registerSignal("CellTowersAppGeneratedThroughput");
simsignal_t CellTowersApp::CellTowersAppGeneratedBytesSignal_ = registerSignal("CellTowersAppGeneratedBytes");
simsignal_t CellTowersApp::CellTowersAppSentPktSignal_ = registerSignal("CellTowersAppSentPkt");

//receiver
simsignal_t CellTowersApp::CellTowersAppFrameLossSignal_ = registerSignal("CellTowersAppFrameLoss");
simsignal_t CellTowersApp::CellTowersAppFrameDelaySignal_ = registerSignal("CellTowersAppFrameDelay");
//simsignal_t CarsApp::CarsAppJitterSignal_ = registerSignal("cbrJitter");
simsignal_t CellTowersApp::CellTowersAppReceivedThroughputSignal_ = registerSignal("CellTowersAppReceivedThroughput");
simsignal_t CellTowersApp::CellTowersAppReceivedBytesSignal_ = registerSignal("CellTowersAppReceivedBytes");
simsignal_t CellTowersApp::CellTowersAppRcvdPktSignal_ = registerSignal("CellTowersAppRcvdPkt");

CellTowersApp::~CellTowersApp()
{
    cancelAndDelete(selfSource_);
}

void CellTowersApp::initialize(int stage)
{
    EV << "CellTowersApp::initialize - stage " << stage << endl;

    cSimpleModule::initialize(stage);

    if (stage == INITSTAGE_LOCAL) {
        selfSource_ = new cMessage("selfSource");
        nframes_ = 0;
        nframesTmp_ = 0;
        iDframe_ = 0;
        timestamp_ = 0;
        size_ = par("packetSize");
        sampling_time = par("sampling_time");
        srcPort_ = par("srcPort");
        destPort_ = par("destPort");
        recvPort_ = par("recvPort");

        txBytes_ = 0;

        //  receiver
        mInit_ = true;
        numReceived_ = 0;
        recvBytes_ = 0;
    }
    else if (stage == INITSTAGE_APPLICATION_LAYER) {
        // calculating traffic starting time
        startTime_ = par("startTime");
        finishTime_ = par("finishTime");

        EV << " finish time " << finishTime_ << endl;
        nframes_ = (finishTime_ - startTime_) / sampling_time;

        initTraffic_ = new cMessage("initTraffic");
        initTraffic();

        // receiver
        int recvport = par("recvPort");
        EV << "CellTowersAppReceiver::initialize - binding to port: local:" << recvport << endl;
        if (recvport != -1) {
            recvSocket.setOutputGate(gate("socketOut"));
            recvSocket.bind(recvport);
        }

    }
}

void CellTowersApp::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage()) {
        if (msg == selfSource_) {
            EV << "CellTowersApp::handleMessage - now[" << simTime() << "] <= finish[" << finishTime_ << "]" << endl;
            //if (simTime() <= finishTime_ || finishTime_ == 0)
                //sendMessagePacket();
        }
        else{
            initTraffic();
        }
    }

    else {
        // receiving

        if (auto pPacket = dynamic_cast<inet::Packet *>(msg)){
            auto CellTowersAppHeader = pPacket->popAtFront<MessagePacket>();

            numReceived_++;
            totFrames_ = CellTowersAppHeader->getNframes(); // XXX this value can be written just once
            int pktSize = (int)CellTowersAppHeader->getPayloadSize();

            // just to make sure we do not update recvBytes AND we avoid dividing by 0
            if (simTime() > getSimulation()->getWarmupPeriod()) {
                recvBytes_ += pktSize;
                emit(CellTowersAppReceivedBytesSignal_, pktSize);
            }

            simtime_t delay = simTime() - CellTowersAppHeader->getPayloadTimestamp();
            emit(CellTowersAppFrameDelaySignal_, delay);

            EV << "CellTowersApp::handleMessage - Packet received: FRAME[" << CellTowersAppHeader->getIDframe() << "/" << CellTowersAppHeader->getNframes() << "] with delay[" << delay << "]" << endl;

            emit(CellTowersAppRcvdPktSignal_, (long)CellTowersAppHeader->getIDframe());

            const char *extid = CellTowersAppHeader->getExternalID();
            if (strcmp(extid, "jeep") == 0){ // true if name is jeep
                const char *rid = CellTowersAppHeader->getRoadID();
                //const char *extid = CellTowersAppHeader->getExternalID();
                JeepRoadID = rid;
                JeepExternalID = extid;
                JeepSpeed = CellTowersAppHeader->getSpeed();

                EV << "Updated jeep[" << JeepExternalID
                   << "] location to (" << JeepRoadID << ") and speed to (" << JeepSpeed << ")\n";

                //if (simTime() <= finishTime_ || finishTime_ == 0)
                    sendMessagePacket();
            }

            delete msg;
        }

        else if(auto ind = dynamic_cast<inet::Indication *>(msg)){
            EV_WARN << "CellTowersApp::handleMessage - Indication received: " << ind->getName() << endl;
            delete ind;
        }

        else {
            EV_ERROR << "CellTowersApp::handleMessage - Received unknown message type: " << msg->getClassName() << endl;
            delete msg;
        }

    }
}

void CellTowersApp::initTraffic()
{
    std::string destAddress = par("destAddress").stringValue();
    cModule *destModule = findModuleByPath(par("destAddress").stringValue());
    if (destModule == nullptr) {
        // this might happen when users are created dynamically
        EV << simTime() << "CellTowersApp::initTraffic - destination " << destAddress << " not found" << endl;

        simtime_t offset = 0.01; // TODO check value
        scheduleAt(simTime() + offset, initTraffic_);
        EV << simTime() << "CellTowersApp::initTraffic - the node will retry to initialize traffic in " << offset << " seconds " << endl;
    }
    else {
        delete initTraffic_;
        EV << "CellTowersApp::initTraffic - Destination: " << destAddress << ":" << destPort_ << endl;
        destAddress_ = inet::L3AddressResolver().resolve(par("destAddress").stringValue());
        sendSocket.setOutputGate(gate("socketOut"));
        sendSocket.bind(srcPort_);

        int tos = par("tos");
        if (tos != -1)
            sendSocket.setTos(tos);

        EV << simTime() << "CellTowersApp::initialize - binding to port: local:" << srcPort_ << " , dest: " << destAddress_.str() << ":" << destPort_ << endl;

        // calculating traffic starting time
        simtime_t startTime = par("startTime");

        scheduleAt(simTime() + startTime, selfSource_);
        EV << "\t starting traffic in " << startTime << " seconds " << endl;
    }
}

void CellTowersApp::sendMessagePacket()
{
    int numPeds = 144; // change for each scenario
    Packet *packet = new Packet("Message");

    auto message = makeShared<MessagePacket>();
    message->setNframes(nframes_);
    message->setIDframe(iDframe_++);
    message->setPayloadTimestamp(simTime());
    message->setPayloadSize(size_);
    message->setChunkLength(B(size_));
    message->addTag<CreationTimeTag>()->setCreationTime(simTime());

    message->setRoadID(JeepRoadID.c_str());
    message->setExternalID(JeepExternalID.c_str());
    message->setSpeed(JeepSpeed);

    packet->insertAtBack(message);

    EV << "CellTowersApp::sendMessagePacket - Sending message [""]\n";

    emit(CellTowersAppGeneratedBytesSignal_, size_);

    if (simTime() > getSimulation()->getWarmupPeriod()) {
        txBytes_ += size_;
    }

    sendSocket.sendTo(packet, destAddress_, destPort_); // sending to jeep

    // sending to all peds
    for (int i = 0; i < numPeds; i++){
        std::string destAddressNew = "ped[" + std::to_string(i) + "]";
        inet::L3Address destAddr = inet::L3AddressResolver().resolve(destAddressNew.c_str());
        Packet *pktCopy = packet->dup();               // clone the packet
        sendSocket.sendTo(pktCopy, destAddr, destPort_);
    }

    //scheduleAt(simTime() + sampling_time, selfSource_);

}

void CellTowersApp::finish()
{
    simtime_t elapsedTime = simTime() - getSimulation()->getWarmupPeriod();
    emit(CellTowersAppGeneratedThroughputSignal_, txBytes_ / elapsedTime.dbl());
    emit(CellTowersAppReceivedThroughputSignal_, recvBytes_ / elapsedTime.dbl());

    double lossRate = 0;
    if (totFrames_ > 0)
        lossRate = 1.0 - (numReceived_ / (totFrames_ * 1.0));

    emit(CellTowersAppFrameLossSignal_, lossRate);


}

} //namespace


