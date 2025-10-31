#pragma once

#include <string>

#include "veins/base/modules/BaseMobility.h"
#include "veins/base/utils/Heading.h"
#include "veins/base/utils/Coord.h"
#include "veins_inet/traci/VeinsInetPedestrianMobility.h"
#include "inet/mobility/contract/IMobility.h"

namespace veins {
    class VEINS_API VeinsInetPedestrianMobility : public BaseMobility, public inet::IMobility{
    public:
        static const simsignal_t mobilityStateChangedSignal;
        //static const simsignal_t mobilityStateChangedDetailedSignal;

        VeinsInetPedestrianMobility()
            : BaseMobility()
            , isPreInitialized(false)
            , speed(-1)
        {
        }
        ~VeinsInetPedestrianMobility() override
        {
        }
        void initialize(int stage) override;
        void finish() override;

        void handleSelfMsg(cMessage* msg) override;
        virtual void preInitialize(std::string external_id, const veins::Coord& position, std::string road_id = "", double speed = -1, double angle = 0);
        virtual void nextPosition(const veins::Coord& position, std::string road_id = "", double speed = -1, double angle = 0);
        virtual void changePosition();

        virtual void setExternalId(std::string external_id)
        {
            this->external_id = external_id;
        }
        virtual std::string getExternalId() const
        {
            if (external_id == "") throw cRuntimeError("VeinsInetPedestrianMobility::getExternalId called with no external_id set yet");
            return external_id;
        }

        virtual std::string getRoadId() const
        {
            if (road_id == "") throw cRuntimeError("VeinsInetPedestrianMobility::getRoadId called with no road_id set yet");
            return road_id;
        }
        virtual double getSpeed() const
        {
            if (speed == -1) throw cRuntimeError("VeinsInetPedestrianMobility::getSpeed called with no speed set yet");
            return speed;
        }
        virtual double getAngle() const
        {
            if (speed == -1) throw cRuntimeError("VeinsInetPedestrianMobility::getAngle called with no angle set yet");
            return angle;
        }
        virtual Coord getCurrentPosition() const
        {
            if (road_id == "") throw cRuntimeError("VeinsInetPedestrianMobility::getCurrentPosition called with no road_id set yet");
            return roadPosition;
        }

        // IMobility interface implementations
        virtual int getId() const override;
        virtual double getMaxSpeed() const override;
        virtual const inet::Coord& getCurrentPosition() override;
        virtual const inet::Coord& getCurrentVelocity()  override;
        virtual const inet::Coord& getCurrentAcceleration()  override;
        virtual const inet::Quaternion& getCurrentAngularPosition()  override;
        virtual const inet::Quaternion& getCurrentAngularVelocity()  override;
        virtual const inet::Quaternion& getCurrentAngularAcceleration()  override;
        const inet::Coord& getConstraintAreaMax() const override;
        const inet::Coord& getConstraintAreaMin() const override;

    protected:
        bool isPreInitialized;
        std::string external_id;
        std::string road_id;
        double speed;
        double angle;
        Coord roadPosition;
        inet::Coord lastPosition;
        inet::Coord lastVelocity;
        inet::Coord lastAcceleration;
        inet::Quaternion lastOrientation;
        inet::Quaternion lastAngularVelocity;
        inet::Quaternion lastAngularAcceleration;
        inet::Coord constraintAreaMin;
        inet::Coord constraintAreaMax;
        double maxSpeed = 1.5; // Example: 1.5 m/s walking speed

    };

}

/*
#include "veins/modules/mobility/traci/TraCIMobility.h"


namespace veins {

class VEINS_API TraCIPedestrianMobility : public TraCIMobility {
public:
    static const simsignal_t mobilityStateChangedSignal;
    static const simsignal_t mobilityStateChangedDetailedSignal;

    TraCIPedestrianMobility();
    virtual ~TraCIPedestrianMobility();

    // Called by ScenarioManager when SUMO sends new pedestrian data
    void nextPosition(const Coord& newPos, double angle, double speed);

    // Helpers for pedestrians
    Coord getPedPosition() const { return currentPosition; }
    double getPedSpeed() const { return currentSpeed; }
    double getPedAngle() const { return currentAngle; }

protected:
    Coord lastPosition;
    Coord currentPosition;
    double currentAngle;
    double currentSpeed;
};

} // namespace veins
*/
