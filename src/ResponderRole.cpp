#include "rescuegrid/ResponderRole.h"

namespace rescuegrid {

std::string FirefighterRole::getName() const {
    return "Firefighter";
}

std::string FirefighterRole::respondTo(const Incident& incident) const {
    return "Firefighter responding to " + incident.getTypeString() + " at " +
           incident.getPosition().toString() + ".";
}

std::string ParamedicRole::getName() const {
    return "Paramedic";
}

std::string ParamedicRole::respondTo(const Incident& incident) const {
    return "Paramedic providing medical support at " +
           incident.getPosition().toString() + ".";
}

std::string RescueSpecialistRole::getName() const {
    return "RescueSpecialist";
}

std::string RescueSpecialistRole::respondTo(const Incident& incident) const {
    return "Rescue specialist securing the scene at " +
           incident.getPosition().toString() + ".";
}

} // namespace rescuegrid
