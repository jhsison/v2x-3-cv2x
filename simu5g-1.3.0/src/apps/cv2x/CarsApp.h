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

#ifndef _LTE_CARSAPP_H_
#define _LTE_CARSAPP_H_

#include <string.h>
#include <omnetpp.h>

#include <inet/common/INETDefs.h>
#include <inet/transportlayer/contract/udp/UdpSocket.h>
#include <inet/networklayer/common/L3Address.h>
#include <inet/networklayer/common/L3AddressResolver.h>

#include "apps/cv2x/MessagePacket_m.h"

// include mobility from veins_inet
#include "veins_inet/VeinsInetMobility.h"

namespace simu5g {

using namespace omnetpp;

class CarsApp : public cSimpleModule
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

    static simsignal_t CarsAppGeneratedThroughputSignal_;
    static simsignal_t CarsAppGeneratedBytesSignal_;
    static simsignal_t CarsAppSentPktSignal_;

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

    static simsignal_t CarsAppFrameLossSignal_;
    static simsignal_t CarsAppFrameDelaySignal_;
    //static simsignal_t CarsAppJitterSignal_;
    static simsignal_t CarsAppReceivedThroughputSignal_;
    static simsignal_t CarsAppReceivedBytesSignal_;
    static simsignal_t CarsAppRcvdPktSignal_;


  public:
    ~CarsApp() override;

  protected:

    int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    void initialize(int stage) override;
    void finish() override;
    void handleMessage(cMessage *msg) override;

    veins::VeinsInetMobility* mobility = nullptr;
};

} //namespace

#endif

