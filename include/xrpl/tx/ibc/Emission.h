#pragma once
#include <xrpl/protocol/AccountID.h>
#include <cstdint>
#include <string>

namespace xrpl {
class ApplyContext;
namespace ibc {
void
confirmEmission(ApplyContext&, AccountID const&, std::string const& channel,
    std::uint64_t sequence, std::string const& request, std::string const& ack);
}
}
