#include "rescuegrid/Responder.h"

#include <iostream>
#include <stdexcept>

namespace rescuegrid {

Responder::Responder(const std::string& id,
                     const std::string& name,
                     ResponderSpecialization specialization,
                     const Position& position,
                     bool isAvailable)
    : m_id(id),
      m_name(name),
      m_specialization(specialization),
      m_position(position),
      m_isAvailable(isAvailable) {
    if (m_id.empty()) {
        throw std::invalid_argument("Responder ID cannot be empty.");
    }
    if (m_name.empty()) {
        throw std::invalid_argument("Responder name cannot be empty.");
    }

    switch (m_specialization) {
        case ResponderSpecialization::Firefighter:
            m_role = std::make_shared<FirefighterRole>();
            break;
        case ResponderSpecialization::Paramedic:
            m_role = std::make_shared<ParamedicRole>();
            break;
        case ResponderSpecialization::RescueSpecialist:
            m_role = std::make_shared<RescueSpecialistRole>();
            break;
        default:
            throw std::invalid_argument("Unknown responder specialization.");
    }
}

const std::string& Responder::getId() const {
    return m_id;
}

const std::string& Responder::getName() const {
    return m_name;
}

ResponderSpecialization Responder::getSpecialization() const {
    return m_specialization;
}

const Position& Responder::getPosition() const {
    return m_position;
}

bool Responder::isAvailable() const {
    return m_isAvailable;
}

void Responder::setPosition(const Position& newPosition) {
    m_position = newPosition;
}

void Responder::setPosition(int x, int y) {
    setPosition(Position(x, y));
}

void Responder::setAvailability(bool available) {
    m_isAvailable = available;
}

std::string Responder::getSpecializationString() const {
    return m_role->getName();
}

std::string Responder::respondTo(const Incident& incident) const {
    return m_role->respondTo(incident);
}

std::string Responder::toString() const {
    return "Responder [ID: " + m_id +
           ", Name: " + m_name +
           ", Specialization: " + getSpecializationString() +
           ", Location: " + m_position.toString() +
           ", Available: " + (m_isAvailable ? "Yes" : "No") + "]";
}

void Responder::display() const {
    std::cout << toString() << "\n";
}

} // namespace rescuegrid
