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

#include "apps/cv2x/CarsApp.h"

namespace simu5g {

#define round(x)    floor((x) + 0.5)

Define_Module(CarsApp);
using namespace inet;
using namespace std;

//sender
simsignal_t CarsApp::CarsAppGeneratedThroughputSignal_ = registerSignal("CarsAppGeneratedThroughput");
simsignal_t CarsApp::CarsAppGeneratedBytesSignal_ = registerSignal("CarsAppGeneratedBytes");
simsignal_t CarsApp::CarsAppSentPktSignal_ = registerSignal("CarsAppSentPkt");

//receiver
simsignal_t CarsApp::CarsAppFrameLossSignal_ = registerSignal("CarsAppFrameLoss");
simsignal_t CarsApp::CarsAppFrameDelaySignal_ = registerSignal("CarsAppFrameDelay");
//simsignal_t CarsApp::CarsAppJitterSignal_ = registerSignal("cbrJitter");
simsignal_t CarsApp::CarsAppReceivedThroughputSignal_ = registerSignal("CarsAppReceivedThroughput");
simsignal_t CarsApp::CarsAppReceivedBytesSignal_ = registerSignal("CarsAppReceivedBytes");
simsignal_t CarsApp::CarsAppRcvdPktSignal_ = registerSignal("CarsAppRcvdPkt");

CarsApp::~CarsApp()
{
    cancelAndDelete(selfSource_);
}

void CarsApp::initialize(int stage)
{
    EV << "CarsApp::initialize - stage " << stage << endl;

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
        EV << "CarsAppReceiver::initialize - binding to port: local:" << recvport << endl;
        if (recvport != -1) {
            recvSocket.setOutputGate(gate("socketOut"));
            recvSocket.bind(recvport);
        }

    }
}

void CarsApp::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage()) {
        if (msg == selfSource_) {
            EV << "CarsApp::handleMessage - now[" << simTime() << "] <= finish[" << finishTime_ << "]" << endl;
            if (simTime() <= finishTime_ || finishTime_ == 0)
                sendMessagePacket();
        }
        else {
            initTraffic();
        }
    }

    else {
        // receiving
        if (auto pPacket = dynamic_cast<inet::Packet *>(msg)){
            auto CarsAppHeader = pPacket->popAtFront<MessagePacket>();

            numReceived_++;
            totFrames_ = CarsAppHeader->getNframes(); // XXX this value can be written just once
            int pktSize = (int)CarsAppHeader->getPayloadSize();

            // just to make sure we do not update recvBytes AND we avoid dividing by 0
            if (simTime() > getSimulation()->getWarmupPeriod()) {
                recvBytes_ += pktSize;
                emit(CarsAppReceivedBytesSignal_, pktSize);
            }

            simtime_t delay = simTime() - CarsAppHeader->getPayloadTimestamp();
            emit(CarsAppFrameDelaySignal_, delay);

            EV << "CarsApp::handleMessage - Packet received: FRAME[" << CarsAppHeader->getIDframe() << "/" << CarsAppHeader->getNframes() << "] with delay[" << delay << "]" << endl;

            emit(CarsAppRcvdPktSignal_, (long)CarsAppHeader->getIDframe());

            delete msg;
        }

        else if(auto ind = dynamic_cast<inet::Indication *>(msg)){
            EV_WARN << "CarsApp::handleMessage - Indication received: " << ind->getName() << endl;
            delete ind;
        }

        else {
            EV_ERROR << "CarsApp::handleMessage - Received unknown message type: " << msg->getClassName() << endl;
            delete msg;
        }
    }
}

void CarsApp::initTraffic()
{
    std::string destAddress = par("destAddress").stringValue();
    cModule *destModule = findModuleByPath(par("destAddress").stringValue());
    if (destModule == nullptr) {
        // this might happen when users are created dynamically
        EV << simTime() << "CarsApp::initTraffic - destination " << destAddress << " not found" << endl;

        simtime_t offset = 0.01; // TODO check value
        scheduleAt(simTime() + offset, initTraffic_);
        EV << simTime() << "CarsApp::initTraffic - the node will retry to initialize traffic in " << offset << " seconds " << endl;
    }
    else {
        delete initTraffic_;
        EV << "CarsApp::initTraffic - Destination: " << destAddress << ":" << destPort_ << endl;
        destAddress_ = inet::L3AddressResolver().resolve(par("destAddress").stringValue());
        sendSocket.setOutputGate(gate("socketOut"));
        sendSocket.bind(srcPort_);

        int tos = par("tos");
        if (tos != -1)
            sendSocket.setTos(tos);

        EV << simTime() << "CarsApp::initialize - binding to port: local:" << srcPort_ << " , dest: " << destAddress_.str() << ":" << destPort_ << endl;

        // calculating traffic starting time
        simtime_t startTime = par("startTime");

        scheduleAt(simTime() + startTime, selfSource_);
        EV << "\t starting traffic in " << startTime << " seconds " << endl;
    }
}

void CarsApp::sendMessagePacket()
{
    Packet *packet = new Packet("Message");
    auto message = makeShared<MessagePacket>();

    veins::VeinsInetMobility* mobility = veins::VeinsInetMobilityAccess().get(getParentModule());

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

    EV << "CarsApp::sendMessagePacket - Sending message [""]\n";

    emit(CarsAppGeneratedBytesSignal_, size_);

    if (simTime() > getSimulation()->getWarmupPeriod()) {
        txBytes_ += size_;
    }

    sendSocket.sendTo(packet, destAddress_, destPort_);

    scheduleAt(simTime() + sampling_time, selfSource_);

}

void CarsApp::finish()
{
    simtime_t elapsedTime = simTime() - getSimulation()->getWarmupPeriod();
    emit(CarsAppGeneratedThroughputSignal_, txBytes_ / elapsedTime.dbl());
    emit(CarsAppReceivedThroughputSignal_, recvBytes_ / elapsedTime.dbl());

    double lossRate = 0;
    if (totFrames_ > 0)
        lossRate = 1.0 - (numReceived_ / (totFrames_ * 1.0));

    emit(CarsAppFrameLossSignal_, lossRate);


}

} //namespace

