#pragma once

#include <xrpl/tx/ibc/Core.h>

#include <cstdint>

namespace xrpl::ibc {

// Static MSP profile: member principals and arbitrary N-out-of signature
// policies, X.509 roots/intermediates/CRLs. MSP rotation requires a new client.
class FabricClient final : public ClientVerifier
{
    std::uint64_t timeNs_;

public:
    explicit FabricClient(std::uint64_t timeNs) : timeNs_(timeNs)
    {
    }
    void initialize(std::string const&, std::string const&) const override;
    std::pair<std::string, std::string> update(
        std::string const&, std::string const&) const override;
    void membership(std::string const&, std::uint64_t,
        std::string const&, std::string const&, std::string const&) const override;
    void nonMembership(std::string const&, std::uint64_t,
        std::string const&, std::string const&) const override;
    std::uint64_t latest(std::string const&) const override;
    std::uint64_t timestamp(std::string const&) const override;
};

}  // namespace xrpl::ibc
