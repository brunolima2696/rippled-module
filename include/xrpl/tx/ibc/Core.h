#pragma once

#include <xrpl/tx/ibc/Proto.h>

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace xrpl::ibc {

struct Store
{
    virtual ~Store() = default;
    virtual std::optional<std::string> get(std::string const& path) const = 0;
    virtual void put(std::string const& path, std::string const& value) = 0;
    virtual void erase(std::string const& path) = 0;
    virtual std::uint64_t timeNs() const = 0;
    virtual std::uint64_t height() const = 0;
};

struct ClientVerifier
{
    virtual ~ClientVerifier() = default;
    virtual void initialize(std::string const& state, std::string const& consensus) const = 0;
    virtual std::pair<std::string, std::string> update(
        std::string const& state, std::string const& header) const = 0;
    virtual void membership(
        std::string const& state,
        std::uint64_t height,
        std::string const& proof,
        std::string const& path,
        std::string const& value) const = 0;
    virtual void nonMembership(
        std::string const& state,
        std::uint64_t height,
        std::string const& proof,
        std::string const& path) const = 0;
    virtual std::uint64_t latest(std::string const& state) const = 0;
    virtual std::uint64_t timestamp(std::string const& consensus) const = 0;
};

// Transport core is deliberately independent of RPC and application callbacks.
// All writes happen through a transaction sandbox, rolled back on exception.
class Core
{
    Store& store_;
    ClientVerifier const& verifier_;
    std::function<std::string(std::string const&, std::string const&, std::string const&)> selfConsensus_;

public:
    Core(Store& store, ClientVerifier const& verifier,
        std::function<std::string(std::string const&, std::string const&, std::string const&)> self = {})
        : store_(store), verifier_(verifier), selfConsensus_(std::move(self))
    {
    }

    std::string execute(std::string const& messageAny);
    void bindPort(std::string const& port, std::string const& authority);
    std::string send(
        std::string const& authority,
        std::string const& port,
        std::string const& channel,
        std::string const& data,
        std::uint64_t timeoutNs);
    void acknowledge(
        std::string const& authority,
        std::string const& port,
        std::string const& channel,
        std::uint64_t sequence,
        std::string const& ack);

private:
    std::uint64_t next(std::string const& key);
    std::string require(std::string const& key) const;
    void proof(
        std::string const& client,
        std::string const& height,
        std::string const& proof,
        std::string const& path,
        std::string const& expected,
        bool absent = false,
        std::uint64_t delay = 0) const;
    std::string connection(std::string const& type, Proto const& msg);
    std::string channel(std::string const& type, Proto const& msg);
    std::string packet(std::string const& type, Proto const& msg);
};

}  // namespace xrpl::ibc
