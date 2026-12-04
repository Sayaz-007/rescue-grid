#ifndef RESCUEGRID_VEHICLEROLE_H
#define RESCUEGRID_VEHICLEROLE_H

#include "rescuegrid/Incident.h"

#include <string>

namespace rescuegrid {

/** Abstract response behavior shared by specialized rescue vehicles. */
class VehicleRole {
public:
    virtual ~VehicleRole() = default;
    virtual std::string getName() const = 0;
    virtual std::string respondTo(const Incident& incident) const = 0;
};

class FireEngineRole final : public VehicleRole {
public:
    std::string getName() const override;
    std::string respondTo(const Incident& incident) const override;
};

class AmbulanceRole final : public VehicleRole {
public:
    std::string getName() const override;
    std::string respondTo(const Incident& incident) const override;
};

class RescueVanRole final : public VehicleRole {
public:
    std::string getName() const override;
    std::string respondTo(const Incident& incident) const override;
};

} // namespace rescuegrid

#endif // RESCUEGRID_VEHICLEROLE_H
