#include <xrpl/tx/ibc/Core.h>

#include <openssl/sha.h>

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace xrpl::ibc {
namespace {
using P = Proto;

void
check(bool condition, char const* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

std::string
hash(std::string_view data)
{
    unsigned char out[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<unsigned char const*>(data.data()), data.size(), out);
    return {reinterpret_cast<char const*>(out), sizeof(out)};
}

std::string
u64(std::uint64_t value)
{
    std::string out(8, '\0');
    for (int i = 7; i >= 0; --i)
    {
        out[i] = static_cast<char>(value & 255);
        value >>= 8;
    }
    return out;
}

std::uint64_t
integer(std::string_view value)
{
    check(value.size() == 8, "invalid sequence encoding");
    std::uint64_t n = 0;
    for (unsigned char b : value)
        n = (n << 8) | b;
    return n;
}

bool
identifier(std::string const& text)
{
    return !text.empty() && text.size() <= 128 &&
        std::all_of(text.begin(), text.end(), [](unsigned char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
        });
}

std::string
channelPath(std::string const& port, std::string const& channel)
{
    check(identifier(port) && identifier(channel), "invalid port/channel ID");
    return "channelEnds/ports/" + port + "/channels/" + channel;
}

std::string
packetPath(std::string const& category, std::string const& port,
    std::string const& channel, std::uint64_t sequence)
{
    check(sequence && identifier(port) && identifier(channel), "invalid packet ID");
    return category + "/ports/" + port + "/channels/" + channel +
        "/sequences/" + std::to_string(sequence);
}

std::string
channelValue(std::uint64_t state, std::string const& cpPort,
    std::string const& cpChannel, std::string const& connection,
    std::string const& version)
{
    return P::number(1, state) + P::number(2, 1) +
        P::bytes(3, P::bytes(1, cpPort) + P::bytes(2, cpChannel)) +
        P::bytes(4, connection) + P::bytes(5, version);
}

std::string
version()
{
    return P::bytes(1, "1") + P::bytes(2, "ORDER_UNORDERED");
}

std::string
counterparty(std::string const& client, std::string const& connection)
{
    return P::bytes(1, client) + P::bytes(2, connection) +
        P::bytes(3, P::bytes(1, "ibc"));
}

std::string
connectionValue(std::uint64_t state, std::string const& client,
    std::string const& cpClient, std::string const& cpConnection,
    std::uint64_t delay)
{
    return P::bytes(1, client) + P::bytes(2, version()) +
        P::number(3, state) + P::bytes(4, counterparty(cpClient, cpConnection)) +
        P::number(5, delay);
}

std::string
commitment(P const& packet)
{
    P const height(packet.b(7));
    return hash(u64(packet.n(8)) + u64(height.n(1)) +
        u64(height.n(2)) + hash(packet.b(6)));
}

}  // namespace

std::string
Core::require(std::string const& key) const
{
    auto v = store_.get(key);
    check(v.has_value(), "IBC state not found");
    return *v;
}

std::uint64_t
Core::next(std::string const& key)
{
    auto raw = store_.get(key);
    auto const n = raw ? integer(*raw) : 0;
    check(n < std::numeric_limits<std::uint64_t>::max(), "sequence exhausted");
    store_.put(key, u64(n + 1));
    return n;
}

void
Core::proof(std::string const& client, std::string const& height,
    std::string const& proofBytes, std::string const& path,
    std::string const& expected, bool absent, std::uint64_t delay) const
{
    check(identifier(client), "invalid client ID");
    P const h(height);
    check(h.n(1) == 0 && h.n(2) > 0, "invalid Fabric proof height");
    auto const state = require("clients/" + client + "/clientState");
    auto const cpHeight = h.n(2);
    check(cpHeight <= verifier_.latest(state), "proof ahead of client");
    auto const base = "clients/" + client + "/consensusStates/0-" +
        std::to_string(cpHeight);
    require(base);
    auto const processed = integer(require(base + "/processedTime"));
    check(processed <= store_.timeNs() && delay <= store_.timeNs() - processed,
        "connection delay not elapsed");
    check(delay == 0, "initial IBC profile requires zero connection delay");
    if (absent)
        verifier_.nonMembership(state, cpHeight, proofBytes, path);
    else
        verifier_.membership(state, cpHeight, proofBytes, path, expected);
}

std::string
Core::execute(std::string const& messageAny)
{
    P const envelope(messageAny);
    auto const type = envelope.b(1);
    P const msg(envelope.b(2));
    if (type == "/ibc.core.client.v1.MsgCreateClient")
    {
        verifier_.initialize(msg.b(1), msg.b(2));
        auto const id = "fabric-msp-" + std::to_string(next("nextClientSequence"));
        auto const height = verifier_.latest(msg.b(1));
        auto const base = "clients/" + id + "/consensusStates/0-" +
            std::to_string(height);
        store_.put("clients/" + id + "/clientState", msg.b(1));
        store_.put(base, msg.b(2));
        store_.put(base + "/processedTime", u64(store_.timeNs()));
        store_.put(base + "/processedHeight", u64(store_.height()));
        return "client:" + id;
    }
    if (type == "/ibc.core.client.v1.MsgUpdateClient")
    {
        check(identifier(msg.b(1)), "invalid client ID");
        auto const path = "clients/" + msg.b(1) + "/clientState";
        auto const old = require(path);
        auto const [state, consensus] = verifier_.update(old, msg.b(2));
        auto const height = verifier_.latest(state);
        check(height > verifier_.latest(old), "non-increasing client height");
        auto const base = "clients/" + msg.b(1) + "/consensusStates/0-" +
            std::to_string(height);
        store_.put(path, state);
        store_.put(base, consensus);
        store_.put(base + "/processedTime", u64(store_.timeNs()));
        store_.put(base + "/processedHeight", u64(store_.height()));
        return {};
    }
    if (type.starts_with("/ibc.core.connection.v1.MsgConnection"))
        return connection(type, msg);
    if (type.starts_with("/ibc.core.channel.v1.MsgChannelOpen"))
        return channel(type, msg);
    if (type == "/ibc.core.channel.v1.MsgRecvPacket" ||
        type == "/ibc.core.channel.v1.MsgAcknowledgement" ||
        type == "/ibc.core.channel.v1.MsgTimeout")
        return packet(type, msg);
    throw std::runtime_error("unsupported IBC message type");
}

std::string
Core::connection(std::string const& type, P const& msg)
{
    if (type.ends_with("MsgConnectionOpenInit"))
    {
        check(msg.n(4) == 0, "initial IBC profile requires zero connection delay");
        check(identifier(msg.b(1)), "invalid client");
        require("clients/" + msg.b(1) + "/clientState");
        P const cp(msg.b(2));
        check(identifier(cp.b(1)) && cp.b(2).empty() &&
            P(cp.b(3)).b(1) == "ibc", "invalid counterparty");
        check(msg.b(3).empty() || msg.b(3) == version(), "unsupported version");
        auto const id = "connection-" + std::to_string(next("nextConnectionSequence"));
        store_.put("connections/" + id,
            connectionValue(1, msg.b(1), cp.b(1), {}, msg.n(4)));
        return "connection:" + id;
    }
    if (type.ends_with("MsgConnectionOpenTry"))
    {
        check(msg.n(5) == 0, "initial IBC profile requires zero connection delay");
        check(static_cast<bool>(selfConsensus_), "host consensus verifier required");
        check(msg.b(2).empty() && msg.all(6).size() == 1,
            "crossing hellos or multiple versions not supported");
        P const cp(msg.b(4));
        check(identifier(msg.b(1)) && identifier(cp.b(1)) &&
            identifier(cp.b(2)) && P(cp.b(3)).b(1) == "ibc", "invalid connection counterparty");
        P const peerVersion(msg.b(6));
        check(peerVersion.b(1) == "1", "unsupported connection version");
        bool unordered = false;
        for (auto const& feature : peerVersion.all(2))
            unordered = unordered || feature.bytes == "ORDER_UNORDERED";
        check(unordered, "UNORDERED version feature required");
        auto const expectedInit = P::bytes(1, cp.b(1)) + P::bytes(2, msg.b(6)) +
            P::number(3, 1) + P::bytes(4, counterparty(msg.b(1), {})) + P::number(5, msg.n(5));
        proof(msg.b(1), msg.b(7), msg.b(8), "connections/" + cp.b(2), expectedInit);
        auto const ownConsensus = selfConsensus_(msg.b(3), msg.b(11), msg.b(13));
        proof(msg.b(1), msg.b(7), msg.b(9), "clients/" + cp.b(1) + "/clientState", msg.b(3));
        P const height(msg.b(11));
        proof(msg.b(1), msg.b(7), msg.b(10), "clients/" + cp.b(1) +
            "/consensusStates/0-" + std::to_string(height.n(2)), ownConsensus);
        auto const id = "connection-" + std::to_string(next("nextConnectionSequence"));
        store_.put("connections/" + id,
            connectionValue(2, msg.b(1), cp.b(1), cp.b(2), msg.n(5)));
        return "connection:" + id;
    }
    if (type.ends_with("MsgConnectionOpenAck"))
    {
        check(static_cast<bool>(selfConsensus_), "host consensus verifier required");
        check(identifier(msg.b(1)) && identifier(msg.b(2)) && msg.b(3) == version(),
            "invalid connection ID/version");
        auto const path = "connections/" + msg.b(1);
        P const local(require(path));
        P const cp(local.b(4));
        check(local.n(3) == 1, "connection not INIT");
        proof(local.b(1), msg.b(5), msg.b(6), "connections/" + msg.b(2),
            connectionValue(2, cp.b(1), local.b(1), msg.b(1), local.n(5)));
        auto const ownConsensus = selfConsensus_(msg.b(4), msg.b(9), msg.b(11));
        proof(local.b(1), msg.b(5), msg.b(7), "clients/" + cp.b(1) + "/clientState", msg.b(4));
        P const height(msg.b(9));
        proof(local.b(1), msg.b(5), msg.b(8), "clients/" + cp.b(1) +
            "/consensusStates/0-" + std::to_string(height.n(2)), ownConsensus);
        store_.put(path, connectionValue(3, local.b(1), cp.b(1), msg.b(2), local.n(5)));
        return {};
    }
    if (type.ends_with("MsgConnectionOpenConfirm"))
    {
        check(identifier(msg.b(1)), "invalid connection");
        auto const path = "connections/" + msg.b(1);
        P const local(require(path));
        P const cp(local.b(4));
        check(local.n(3) == 2 && identifier(cp.b(2)), "connection not TRYOPEN");
        auto const expected = connectionValue(3, cp.b(1), local.b(1), msg.b(1), local.n(5));
        proof(local.b(1), msg.b(3), msg.b(2), "connections/" + cp.b(2), expected);
        store_.put(path, connectionValue(3, local.b(1), cp.b(1), cp.b(2), local.n(5)));
        return {};
    }
    throw std::runtime_error("unsupported connection message");
}

void
Core::bindPort(std::string const& port, std::string const& authority)
{
    check(identifier(port) && !authority.empty(), "invalid application binding");
    check(!store_.get("ports/" + port), "port already bound");
    store_.put("ports/" + port, authority);
}

std::string
Core::channel(std::string const& type, P const& msg)
{
    auto const port = msg.b(1);
    require("ports/" + port);
    if (type.ends_with("MsgChannelOpenInit") || type.ends_with("MsgChannelOpenTry"))
    {
        bool const trying = type.ends_with("MsgChannelOpenTry");
        check(!trying || msg.b(2).empty(), "previous channel reuse not supported");
        P const proposed(msg.b(trying ? 3 : 2));
        P const cp(proposed.b(3));
        check(proposed.n(2) == 1 && proposed.all(4).size() == 1,
            "only UNORDERED channels with one connection supported");
        auto const connectionID = proposed.b(4);
        P const conn(require("connections/" + connectionID));
        check(conn.n(3) == 3, "connection is not OPEN");
        if (trying)
        {
            P const peer(conn.b(4));
            auto const expected = channelValue(1, port, {}, peer.b(2), msg.b(4));
            proof(conn.b(1), msg.b(6), msg.b(5), channelPath(cp.b(1), cp.b(2)),
                expected, false, conn.n(5));
            check(proposed.b(5) == msg.b(4), "channel version mismatch");
        }
        else
            check(cp.b(2).empty(), "INIT has counterparty channel");
        auto const id = "channel-" + std::to_string(next("nextChannelSequence"));
        store_.put(channelPath(port, id), channelValue(trying ? 2 : 1,
            cp.b(1), cp.b(2), connectionID, proposed.b(5)));
        for (auto const* category : {"nextSequenceSend", "nextSequenceRecv", "nextSequenceAck"})
            store_.put(std::string(category) + "/ports/" + port + "/channels/" + id, u64(1));
        return "channel:" + id;
    }
    auto const channelID = msg.b(2);
    auto const path = channelPath(port, channelID);
    P const local(require(path));
    P const cp(local.b(3));
    P const conn(require("connections/" + local.b(4)));
    P const connCP(conn.b(4));
    check(conn.n(3) == 3, "connection is not OPEN");
    if (type.ends_with("MsgChannelOpenAck"))
    {
        check(local.n(1) == 1, "channel not INIT");
        check(local.b(5) == msg.b(4), "version mismatch");
        proof(conn.b(1), msg.b(6), msg.b(5), channelPath(cp.b(1), msg.b(3)),
            channelValue(2, port, channelID, connCP.b(2), msg.b(4)), false, conn.n(5));
        store_.put(path, channelValue(3, cp.b(1), msg.b(3), local.b(4), msg.b(4)));
        return {};
    }
    if (type.ends_with("MsgChannelOpenConfirm"))
    {
        check(local.n(1) == 2, "channel not TRYOPEN");
        proof(conn.b(1), msg.b(4), msg.b(3), channelPath(cp.b(1), cp.b(2)),
            channelValue(3, port, channelID, connCP.b(2), local.b(5)), false, conn.n(5));
        store_.put(path, channelValue(3, cp.b(1), cp.b(2), local.b(4), local.b(5)));
        return {};
    }
    throw std::runtime_error("unsupported channel message");
}

std::string
Core::send(std::string const& authority, std::string const& port,
    std::string const& channel, std::string const& data, std::uint64_t timeoutNs)
{
    check(require("ports/" + port) == authority, "application authority mismatch");
    check(!data.empty() && data.size() <= 65536 && timeoutNs > store_.timeNs(),
        "invalid packet data or timeout");
    P const end(require(channelPath(port, channel)));
    check(end.n(1) == 3 && end.n(2) == 1, "channel is not OPEN/UNORDERED");
    P const cp(end.b(3));
    auto const seq = next("nextSequenceSend/ports/" + port + "/channels/" + channel);
    auto const raw = P::number(1, seq) + P::bytes(2, port) + P::bytes(3, channel) +
        P::bytes(4, cp.b(1)) + P::bytes(5, cp.b(2)) + P::bytes(6, data) + P::number(8, timeoutNs);
    P const packet(raw);
    store_.put(packetPath("commitments", port, channel, seq), commitment(packet));
    store_.put(packetPath("sentPackets", port, channel, seq), raw);
    return raw;
}

void
Core::acknowledge(std::string const& authority, std::string const& port,
    std::string const& channel, std::uint64_t seq, std::string const& ack)
{
    check(require("ports/" + port) == authority, "application authority mismatch");
    require(packetPath("receipts", port, channel, seq));
    check(!ack.empty() && ack.size() <= 65536, "invalid acknowledgement");
    auto const key = packetPath("acks", port, channel, seq);
    check(!store_.get(key), "ack already written");
    store_.put(key, hash(ack));
    store_.put(packetPath("ackData", port, channel, seq), ack);
}

std::string
Core::packet(std::string const& type, P const& msg)
{
    P const packet(msg.b(1));
    bool const recv = type.ends_with("MsgRecvPacket");
    auto const port = packet.b(recv ? 4 : 2);
    auto const channel = packet.b(recv ? 5 : 3);
    P const end(require(channelPath(port, channel)));
    P const cp(end.b(3));
    P const conn(require("connections/" + end.b(4)));
    check(end.n(1) == 3 && end.n(2) == 1 && conn.n(3) == 3,
        "packet channel not OPEN/UNORDERED");
    check(cp.b(1) == packet.b(recv ? 2 : 4) && cp.b(2) == packet.b(recv ? 3 : 5),
        "packet counterparty mismatch");
    check(packet.n(1) != 0 && !packet.b(6).empty() && packet.b(6).size() <= 65536 &&
        (packet.n(8) || P(packet.b(7)).n(2)), "invalid packet");
    if (recv)
    {
        P const timeout(packet.b(7));
        check((timeout.n(2) == 0 || (timeout.n(1) == 0 && store_.height() < timeout.n(2))) &&
            (packet.n(8) == 0 || store_.timeNs() < packet.n(8)), "packet timed out");
        proof(conn.b(1), msg.b(3), msg.b(2),
            packetPath("commitments", cp.b(1), cp.b(2), packet.n(1)),
            commitment(packet), false, conn.n(5));
        auto const receipt = packetPath("receipts", port, channel, packet.n(1));
        if (store_.get(receipt))
            return {};
        require("ports/" + port);
        store_.put(receipt, std::string(1, '\1'));
        store_.put(packetPath("receivedPackets", port, channel, packet.n(1)), msg.b(1));
        return {};
    }
    auto const key = packetPath("commitments", port, channel, packet.n(1));
    check(require(key) == commitment(packet), "packet commitment mismatch");
    if (type.ends_with("MsgAcknowledgement"))
    {
        check(!msg.b(2).empty(), "empty acknowledgement");
        proof(conn.b(1), msg.b(4), msg.b(3),
            packetPath("acks", cp.b(1), cp.b(2), packet.n(1)), hash(msg.b(2)), false, conn.n(5));
        store_.erase(key);
        return {};
    }
    P const height(msg.b(3));
    auto const consensus = require("clients/" + conn.b(1) + "/consensusStates/0-" +
        std::to_string(height.n(2)));
    P const timeout(packet.b(7));
    bool const timedHeight = timeout.n(2) && timeout.n(1) == 0 && height.n(2) >= timeout.n(2);
    bool const timedTime = packet.n(8) && verifier_.timestamp(consensus) >= packet.n(8);
    check(timedHeight || timedTime, "timeout not reached on remote chain");
    proof(conn.b(1), msg.b(3), msg.b(2),
        packetPath("receipts", cp.b(1), cp.b(2), packet.n(1)), {}, true, conn.n(5));
    store_.erase(key);
    return {};
}

}  // namespace xrpl::ibc
