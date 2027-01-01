#pragma once

#include <optional>

#include "esp_http_server.h"
#include "stackchan/domain/provisioning_scope.hpp"

// Gathering the facts about where a request came from (internal to this
// component).
//
// The decision belongs to domain::provisioning_allowed, in core, where it
// is tested. This only extracts the facts from the socket and the network
// interface.

namespace stackchan::deviceapi {

// The two ends of the connection a request came in on, each nullopt if it
// could not be determined.
//
// IPv6 is enabled, so the listener is AF_INET6 and IPv4 connections appear
// as v4-mapped addresses, with the four bytes in the last part of the
// address in network order.
[[nodiscard]] domain::RequestOrigin request_origin(httpd_req_t* request);

// The access point as it is now. Looked up each time rather than cached, so
// nothing has to track it as the access point comes and goes.
[[nodiscard]] domain::AccessPoint access_point();

// Whether a configuration route may be entered: gather the facts and hand
// them to the decision in core.
[[nodiscard]] bool provisioning_request_allowed(httpd_req_t* request);

}  // namespace stackchan::deviceapi
