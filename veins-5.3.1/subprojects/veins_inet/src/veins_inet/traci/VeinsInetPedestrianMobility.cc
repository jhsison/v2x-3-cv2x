#include "veins_inet/traci/VeinsInetPedestrianMobility.h"
//#include "veins/base/utils/Heading.h"

using namespace veins;
using namespace inet;

Define_Module(veins::VeinsInetPedestrianMobility);

const simsignal_t VeinsInetPedestrianMobility::mobilityStateChangedSignal = registerSignal("mobilityStateChanged");
//const simsignal_t TraCIPedestrianMobility::mobilityStateChangedDetailedSignal = registerSignal("mobilityStateChangedDetailed");


void VeinsInetPedestrianMobility::initialize(int stage) {
    BaseMobility::initialize(stage);
    if (stage == 0) {
        roadPosition = Coord(0, 0, 0);
        speed = 0;
        angle = 0;
        isPreInitialized = false;

        lastPosition = inet::Coord::ZERO;
        lastVelocity = inet::Coord::ZERO;
        lastAcceleration = inet::Coord::ZERO;
        lastOrientation = inet::Quaternion();
        lastAngularVelocity = inet::Quaternion();
        lastAngularAcceleration = inet::Quaternion();
        constraintAreaMin = inet::Coord(0, 0, 0);
        constraintAreaMax = inet::Coord(1000, 1000, 0); // Example area
    }
}

void VeinsInetPedestrianMobility::finish() {
    BaseMobility::finish();
}

void VeinsInetPedestrianMobility::handleSelfMsg(cMessage* msg) {
    delete msg; // no self-messages needed for pedestrians
}

void VeinsInetPedestrianMobility::preInitialize(std::string external_id, const Coord& position, std::string road_id, double speed, double angle)
{
    this->external_id = external_id;
    this->roadPosition = position;
    this->road_id = road_id;
    this->speed = speed;
    this->angle = angle;
    this->isPreInitialized = true;

    isPreInitialized = true;
}

void VeinsInetPedestrianMobility::nextPosition(const Coord& position, std::string road_id, double speed, double angle)
{
    EV_DEBUG << "nextPosition " << roadPosition << " " << road_id << " " << speed << " " << angle << std::endl;
    isPreInitialized = false;
    this->roadPosition = position;
    this->road_id = road_id;
    this->speed = speed;
    this->angle = angle;

    changePosition();
}

void VeinsInetPedestrianMobility::changePosition()
{
    move.setStart(roadPosition);
    //move.setDirectionByVector(Heading::fromDegrees(angle).toCoord());
    //move.setOrientationByVector(Heading::fromDegrees(angle).toCoord());
    move.setSpeed(speed);

    updatePosition();
    emit(mobilityStateChangedSignal, this);
}

int VeinsInetPedestrianMobility::getId() const {
    // All OMNeT++ modules have this already
    return omnetpp::cModule::getId();
}

double VeinsInetPedestrianMobility::getMaxSpeed() const {
    return maxSpeed;
}

const inet::Coord& VeinsInetPedestrianMobility::getCurrentPosition() {
    return lastPosition;
}

const inet::Coord& VeinsInetPedestrianMobility::getCurrentVelocity() {
    return lastVelocity;
}

const inet::Coord& VeinsInetPedestrianMobility::getCurrentAcceleration() {
    return lastAcceleration;
}


const Quaternion& VeinsInetPedestrianMobility::getCurrentAngularPosition() {
    return lastOrientation;
}

const Quaternion& VeinsInetPedestrianMobility::getCurrentAngularVelocity() {
    return lastAngularVelocity;
}

const Quaternion& VeinsInetPedestrianMobility::getCurrentAngularAcceleration() {
    return lastAngularAcceleration;
}

const inet::Coord& VeinsInetPedestrianMobility::getConstraintAreaMax() const {
    return constraintAreaMax;
}

const inet::Coord& VeinsInetPedestrianMobility::getConstraintAreaMin() const {
    return constraintAreaMin;
}




/*
#include "veins/modules/mobility/traci/TraCIPedestrianMobility.h"

namespace veins {

Define_Module(veins::TraCIPedestrianMobility);

const simsignal_t TraCIPedestrianMobility::mobilityStateChangedSignal =
    cComponent::registerSignal("mobilityStateChanged");
const simsignal_t TraCIPedestrianMobility::mobilityStateChangedDetailedSignal =
    cComponent::registerSignal("mobilityStateChangedDetailed");

TraCIPedestrianMobility::TraCIPedestrianMobility()
    : lastPosition(Coord::ZERO),
      currentPosition(Coord::ZERO),
      currentAngle(0.0),
      currentSpeed(0.0) {}

TraCIPedestrianMobility::~TraCIPedestrianMobility() {}

void TraCIPedestrianMobility::nextPosition(const Coord& newPos, double angle, double speed) {
    EV_INFO << "{TraCIPedestrianMobility::nextPosition} Emitting mobilityStateChangedSignal for " << getFullPath() << endl;

    EV_TRACE << "[TraCIPedestrianMobility] nextPosition: "
                 << "pos=" << newPos
                 << " angle=" << angle
                 << " speed=" << speed << endl;
    lastPosition = currentPosition;
    currentPosition = newPos;
    currentAngle = angle;
    currentSpeed = speed;

    emit(mobilityStateChangedSignal, this);
    emit(mobilityStateChangedDetailedSignal, this);
}

} // namespace veins
*/
