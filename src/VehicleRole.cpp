#include "rescuegrid/VehicleRole.h"

namespace rescuegrid {

std::string FireEngineRole::getName() const {
    return "FireEngine";
}

std::string FireEngineRole::respondTo(const Incident& incident) const {
    return "Fire engine deploying suppression equipment at " +
           incident.getPosition().toString() + ".";
}

std::string AmbulanceRole::getName() const {
    return "Ambulance";
}

std::string AmbulanceRole::respondTo(const Incident& incident) const {
    return "Ambulance providing patient care at " +
           incident.getPosition().toString() + ".";
}

std::string RescueVanRole::getName() const {
    return "RescueVan";
}

std::string RescueVanRole::respondTo(const Incident& incident) const {
    return "Rescue van delivering specialist equipment at " +
           incident.getPosition().toString() + ".";
}

} // namespace rescuegrid
