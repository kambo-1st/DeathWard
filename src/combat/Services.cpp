#include "combat/Simulation.hpp"

namespace dw {
// Retain the legacy API/serialized identities, but never restore retired custom
// services through stale room state, an injected modal or a direct purchase.
ServiceOffer Simulation::serviceOffer(int) const { return {}; }
std::string Simulation::serviceUnavailable(int) const { return "TRADE CLOSED"; }
bool Simulation::buyService(int) { return false; }
} // namespace dw
