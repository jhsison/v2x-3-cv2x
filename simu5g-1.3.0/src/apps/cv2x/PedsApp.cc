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
#include <veins/base/utils/FindModule.h>

#include "apps/cv2x/PedsApp.h"


namespace simu5g {

#define round(x)    floor((x) + 0.5)

Define_Module(PedsApp);
using namespace inet;
using namespace std;

//sender
simsignal_t PedsApp::PedsAppGeneratedThroughputSignal_ = registerSignal("PedsAppGeneratedThroughput");
simsignal_t PedsApp::PedsAppGeneratedBytesSignal_ = registerSignal("PedsAppGeneratedBytes");
simsignal_t PedsApp::PedsAppSentPktSignal_ = registerSignal("PedsAppSentPkt");

//receiver
simsignal_t PedsApp::PedsAppFrameLossSignal_ = registerSignal("PedsAppFrameLoss");
simsignal_t PedsApp::PedsAppFrameDelaySignal_ = registerSignal("PedsAppFrameDelay");
//simsignal_t CarsApp::CarsAppJitterSignal_ = registerSignal("cbrJitter");
simsignal_t PedsApp::PedsAppReceivedThroughputSignal_ = registerSignal("PedsAppReceivedThroughput");
simsignal_t PedsApp::PedsAppReceivedBytesSignal_ = registerSignal("PedsAppReceivedBytes");
simsignal_t PedsApp::PedsAppRcvdPktSignal_ = registerSignal("PedsAppRcvdPkt");

PedsApp::~PedsApp()
{
    cancelAndDelete(selfSource_);
}

void PedsApp::initialize(int stage)
{
    EV << "PedsApp::initialize - stage " << stage << endl;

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
        EV << "PedsAppReceiver::initialize - binding to port: local:" << recvport << endl;
        if (recvport != -1) {
            recvSocket.setOutputGate(gate("socketOut"));
            recvSocket.bind(recvport);
        }

    }
}

void PedsApp::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage()) {
        if (msg == selfSource_) {
            EV << "PedsApp::handleMessage - now[" << simTime() << "] <= finish[" << finishTime_ << "]" << endl;
            if (simTime() <= finishTime_ || finishTime_ == 0)
                sendMessagePacket();
        }
        else{
            initTraffic();
        }
    }

    else {
        // receiving
        if (auto pPacket = dynamic_cast<inet::Packet *>(msg)){
            auto PedsAppHeader = pPacket->popAtFront<MessagePacket>();

            numReceived_++;
            totFrames_ = PedsAppHeader->getNframes(); // XXX this value can be written just once
            int pktSize = (int)PedsAppHeader->getPayloadSize();

            // just to make sure we do not update recvBytes AND we avoid dividing by 0
            if (simTime() > getSimulation()->getWarmupPeriod()) {
                recvBytes_ += pktSize;
                emit(PedsAppReceivedBytesSignal_, pktSize);
            }

            simtime_t delay = simTime() - PedsAppHeader->getPayloadTimestamp();
            emit(PedsAppFrameDelaySignal_, delay);

            EV << "PedsApp::handleMessage - Packet received: FRAME[" << PedsAppHeader->getIDframe() << "/" << PedsAppHeader->getNframes() << "] with delay[" << delay << "]" << endl;

            emit(PedsAppRcvdPktSignal_, (long)PedsAppHeader->getIDframe());

            delete msg;
        }

        else if(auto ind = dynamic_cast<inet::Indication *>(msg)){
            EV_WARN << "PedsApp::handleMessage - Indication received: " << ind->getName() << endl;
            delete ind;
        }

        else {
            EV_ERROR << "PedsApp::handleMessage - Received unknown message type: " << msg->getClassName() << endl;
            delete msg;
        }


    }
}

void PedsApp::initTraffic()
{
    std::string destAddress = par("destAddress").stringValue();
    cModule *destModule = findModuleByPath(par("destAddress").stringValue());
    if (destModule == nullptr) {
        // this might happen when users are created dynamically
        EV << simTime() << "PedsApp::initTraffic - destination " << destAddress << " not found" << endl;

        simtime_t offset = 0.01; // TODO check value
        scheduleAt(simTime() + offset, initTraffic_);
        EV << simTime() << "PedsApp::initTraffic - the node will retry to initialize traffic in " << offset << " seconds " << endl;
    }
    else {
        delete initTraffic_;
        EV << "PedsApp::initTraffic - Destination: " << destAddress << ":" << destPort_ << endl;
        destAddress_ = inet::L3AddressResolver().resolve(par("destAddress").stringValue());
        sendSocket.setOutputGate(gate("socketOut"));
        sendSocket.bind(srcPort_);

        int tos = par("tos");
        if (tos != -1)
            sendSocket.setTos(tos);

        EV << simTime() << "PedsApp::initialize - binding to port: local:" << srcPort_ << " , dest: " << destAddress_.str() << ":" << destPort_ << endl;

        // calculating traffic starting time
        simtime_t startTime = par("startTime");

        scheduleAt(simTime() + startTime, selfSource_);
        EV << "\t starting traffic in " << startTime << " seconds " << endl;
    }
}

void PedsApp::sendMessagePacket()
{
    Packet *packet = new Packet("Message");
    auto message = makeShared<MessagePacket>();

    veins::VeinsInetPedMobility* mobility = veins::VeinsInetPedMobilityAccess().get(getParentModule());

    message->setNframes(nframes_);
    message->setIDframe(iDframe_++);
    message->setPayloadTimestamp(simTime());
    message->setPayloadSize(size_);
    message->setChunkLength(B(size_));
    message->addTag<CreationTimeTag>()->setCreationTime(simTime());
    message->setRoadID(mobility->getRoadId().c_str());
    message->setExternalID(mobility->getExternalId().c_str());
    message->setSpeed(mobility->getSpeed());

    packet->insertAtBack(message);

    EV << "PedsApp::sendMessagePacket - Sending message [""]\n";

    emit(PedsAppGeneratedBytesSignal_, size_);

    if (simTime() > getSimulation()->getWarmupPeriod()) {
        txBytes_ += size_;
    }

    sendSocket.sendTo(packet, destAddress_, destPort_);

    scheduleAt(simTime() + sampling_time, selfSource_);
}

void PedsApp::finish()
{
    simtime_t elapsedTime = simTime() - getSimulation()->getWarmupPeriod();
    emit(PedsAppGeneratedThroughputSignal_, txBytes_ / elapsedTime.dbl());
    emit(PedsAppReceivedThroughputSignal_, recvBytes_ / elapsedTime.dbl());

    double lossRate = 0;
    if (totFrames_ > 0)
        lossRate = 1.0 - (numReceived_ / (totFrames_ * 1.0));

    emit(PedsAppFrameLossSignal_, lossRate);


}

} //namespace

