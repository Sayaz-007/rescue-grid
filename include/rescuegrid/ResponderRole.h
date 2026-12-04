#ifndef RESCUEGRID_RESPONDERROLE_H
#define RESCUEGRID_RESPONDERROLE_H

#include "rescuegrid/Incident.h"

#include <string>

namespace rescuegrid {

/** Abstract behavior shared by specialization-specific responder roles. */
class ResponderRole {
public:
    virtual ~ResponderRole() = default;
    virtual std::string getName() const = 0;
    virtual std::string respondTo(const Incident& incident) const = 0;
};

class FirefighterRole final : public ResponderRole {
public:
    std::string getName() const override;
    std::string respondTo(const Incident& incident) const override;
};

class ParamedicRole final : public ResponderRole {
public:
    std::string getName() const override;
    std::string respondTo(const Incident& incident) const override;
};

class RescueSpecialistRole final : public ResponderRole {
public:
    std::string getName() const override;
    std::string respondTo(const Incident& incident) const override;
};

} // namespace rescuegrid

#endif // RESCUEGRID_RESPONDERROLE_H
