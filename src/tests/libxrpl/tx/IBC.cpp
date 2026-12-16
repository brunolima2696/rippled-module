#include <xrpl/tx/ibc/Core.h>

#include <gtest/gtest.h>

#include <map>
#include <stdexcept>

namespace xrpl::ibc::test {
namespace {
using P = Proto;

struct Memory final : Store
{
    std::map<std::string, std::string> values;
    std::optional<std::string> get(std::string const& k) const override
    {
        auto i = values.find(k);
        return i == values.end() ? std::nullopt : std::optional(i->second);
    }
    void put(std::string const& k, std::string const& v) override { values[k] = v; }
    void erase(std::string const& k) override { values.erase(k); }
    std::uint64_t timeNs() const override { return 100000000000ULL; }
    std::uint64_t height() const override { return 10; }
};

// Test double only. The native transactor always constructs FabricClient.
struct Verifier final : ClientVerifier
{
    void initialize(std::string const&, std::string const&) const override {}
    std::pair<std::string, std::string> update(std::string const&, std::string const&) const override
    { return {"new-state", "new-consensus"}; }
    void membership(std::string const&, std::uint64_t, std::string const& proof,
        std::string const&, std::string const&) const override
    { if (proof != "verified") throw std::runtime_error("invalid proof"); }
    void nonMembership(std::string const&, std::uint64_t, std::string const& proof,
        std::string const&) const override
    { if (proof != "verified") throw std::runtime_error("invalid absence proof"); }
    std::uint64_t latest(std::string const&) const override { return 1; }
    std::uint64_t timestamp(std::string const&) const override { return 90000000000ULL; }
};

std::string
end()
{
    return P::number(1, 3) + P::number(2, 1) +
        P::bytes(3, P::bytes(1, "emissao") + P::bytes(2, "channel-1")) +
        P::bytes(4, "connection-0") + P::bytes(5, "detran-emissao-1");
}
}  // namespace

TEST(IBCProto, RejectsTruncationAndDuplicateSingular)
{
    EXPECT_THROW(P(std::string("\x12\xff", 2)), std::runtime_error);
    P const duplicate(P::number(1, 1) + P::number(1, 2));
    EXPECT_THROW(duplicate.n(1), std::runtime_error);
}

TEST(IBCCore, MonotonicClientIdentifiers)
{
    Memory store;
    Verifier verifier;
    Core core(store, verifier);
    auto const create = any("/ibc.core.client.v1.MsgCreateClient",
        P::bytes(1, "state") + P::bytes(2, "consensus"));
    EXPECT_EQ(core.execute(create), "client:fabric-msp-0");
    EXPECT_EQ(core.execute(create), "client:fabric-msp-1");
}

TEST(IBCCore, PortAuthorityAndTimeout)
{
    Memory store;
    Verifier verifier;
    Core core(store, verifier);
    core.bindPort("emissao", "issuer");
    EXPECT_THROW(core.bindPort("emissao", "attacker"), std::runtime_error);
    store.put("channelEnds/ports/emissao/channels/channel-0", end());
    store.put("nextSequenceSend/ports/emissao/channels/channel-0",
        std::string(7, '\0') + '\1');
    EXPECT_THROW(core.send("attacker", "emissao", "channel-0", "payload", 200000000000ULL),
        std::runtime_error);
    EXPECT_THROW(core.send("issuer", "emissao", "channel-0", "payload", 100000000000ULL),
        std::runtime_error);
    auto const packet = core.send("issuer", "emissao", "channel-0", "payload", 200000000000ULL);
    EXPECT_EQ(P(packet).n(1), 1);
    EXPECT_EQ(P(packet).b(5), "channel-1");
    EXPECT_TRUE(store.get("commitments/ports/emissao/channels/channel-0/sequences/1"));
    auto const second = core.send("issuer", "emissao", "channel-0", "other", 200000000000ULL);
    EXPECT_EQ(P(second).n(1), 2);
}

TEST(IBCCore, AckRequiresReceiptAndCannotBeOverwritten)
{
    Memory store;
    Verifier verifier;
    Core core(store, verifier);
    core.bindPort("emissao", "issuer");
    EXPECT_THROW(core.acknowledge("issuer", "emissao", "channel-0", 1, "ack"), std::runtime_error);
    store.put("receipts/ports/emissao/channels/channel-0/sequences/1", "1");
    EXPECT_THROW(core.acknowledge("attacker", "emissao", "channel-0", 1, "ack"), std::runtime_error);
    core.acknowledge("issuer", "emissao", "channel-0", 1, "ack");
    EXPECT_THROW(core.acknowledge("issuer", "emissao", "channel-0", 1, "other"), std::runtime_error);
}
}  // namespace xrpl::ibc::test
