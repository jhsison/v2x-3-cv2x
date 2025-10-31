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

#ifndef _LTE_PEDSAPP_H_
#define _LTE_PEDSAPP_H_

#include <string.h>
#include <omnetpp.h>

#include <inet/common/INETDefs.h>
#include <inet/transportlayer/contract/udp/UdpSocket.h>
#include <inet/networklayer/common/L3Address.h>
#include <inet/networklayer/common/L3AddressResolver.h>

#include "apps/cv2x/MessagePacket_m.h"

#include "veins_inet/pedestrians/VeinsInetPedMobility.h"
namespace simu5g {

using namespace omnetpp;

class PedsApp : public cSimpleModule
{
    inet::UdpSocket sendSocket;
    inet::UdpSocket recvSocket;
    //has the sender been initialized?
    bool initialized_ = false;

    cMessage *selfSource_ = nullptr;
    //sender
    int nframes_;
    int iDframe_;
    int nframesTmp_;
    int size_;
    simtime_t sampling_time;
    simtime_t startTime_;
    simtime_t finishTime_;

    static simsignal_t PedsAppGeneratedThroughputSignal_;
    static simsignal_t PedsAppGeneratedBytesSignal_;
    static simsignal_t PedsAppSentPktSignal_;

    int txBytes_;
    // ----------------------------

    cMessage *selfSender_ = nullptr;
    cMessage *initTraffic_ = nullptr;

    simtime_t timestamp_;
    int srcPort_;
    int destPort_;
    int recvPort_;
    inet::L3Address destAddress_;

    void initTraffic();
    void sendMessagePacket();

    //receiver
    int numReceived_;
    int totFrames_;
    int recvBytes_;

    bool mInit_;

    static simsignal_t PedsAppFrameLossSignal_;
    static simsignal_t PedsAppFrameDelaySignal_;
    //static simsignal_t CarsAppJitterSignal_;
    static simsignal_t PedsAppReceivedThroughputSignal_;
    static simsignal_t PedsAppReceivedBytesSignal_;
    static simsignal_t PedsAppRcvdPktSignal_;

  public:
    ~PedsApp() override;

  protected:

    int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    void initialize(int stage) override;
    void finish() override;
    void handleMessage(cMessage *msg) override;

    veins::VeinsInetPedMobility* mobility = nullptr;
    std::string externalId;
};

} //namespace

#endif

