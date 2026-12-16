#include <xrpl/tx/transactors/ibc/IBCMessage.h>

#include <xrpl/ledger/ApplyView.h>
#include <xrpl/core/NetworkIDService.h>
#include <xrpl/ledger/View.h>
#include <xrpl/ledger/helpers/AccountRootHelpers.h>
#include <xrpl/ledger/helpers/DirectoryHelpers.h>
#include <xrpl/protocol/AccountID.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/Indexes.h>
#include <xrpl/protocol/LedgerHeader.h>
#include <xrpl/protocol/STAmount.h>
#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/STVector256.h>
#include <xrpl/tx/ibc/Core.h>
#include <xrpl/tx/ibc/Emission.h>
#include <xrpl/tx/ibc/FabricClient.h>
#include <xrpl/tx/ibc/State.h>

#include <memory>
#include <set>
#include <stdexcept>

namespace xrpl {
namespace {
using P = ibc::Proto;

std::string
text(Slice bytes)
{
    return {bytes.begin(), bytes.end()};
}

class LedgerStore final : public ibc::Store
{
    ApplyContext& ctx_;
    AccountID owner_;

public:
    LedgerStore(ApplyContext& ctx, AccountID const& owner) : ctx_(ctx), owner_(owner)
    {
    }

    std::optional<std::string>
    get(std::string const& path) const override
    {
        auto const sle = ctx_.view().read(ibc::stateKey(path));
        if (!sle)
            return std::nullopt;
        return text((*sle)[sfIBCValue]);
    }

    void
    put(std::string const& path, std::string const& value) override
    {
        if (path.size() > 1024 || value.size() > 262144)
            throw std::runtime_error("IBC entry size limit");
        auto const key = ibc::stateKey(path);
        auto sle = ctx_.view().peek(key);
        if (!sle)
        {
            auto account = ctx_.view().peek(keylet::account(owner_));
            if (!account || STAmount((*account)[sfBalance]).xrp() <
                accountReserve(ctx_.view(), account, ctx_.journal, {.ownerCountDelta = 1}))
                throw std::runtime_error("insufficient IBC owner reserve");
            sle = std::make_shared<SLE>(key);
            (*sle)[sfAccount] = owner_;
            (*sle)[sfIBCPrefix] = Slice{"ibc", 3};
            (*sle)[sfIBCPath] = makeSlice(path);
            auto const page = ctx_.view().dirInsert(keylet::ownerDir(owner_),
                sle->key(), describeOwnerDir(owner_));
            if (!page)
                throw std::runtime_error("IBC owner directory full");
            (*sle)[sfOwnerNode] = *page;
            ctx_.view().insert(sle);
            increaseOwnerCount(ctx_.view(), account, {}, 1, ctx_.journal);
            ctx_.view().update(account);
        }
        (*sle)[sfIBCValue] = makeSlice(value);
        ctx_.view().update(sle);
    }

    void
    erase(std::string const& path) override
    {
        auto sle = ctx_.view().peek(ibc::stateKey(path));
        if (!sle)
            return;
        auto const owner = (*sle)[sfAccount];
        auto account = ctx_.view().peek(keylet::account(owner));
        if (!account || !ctx_.view().dirRemove(keylet::ownerDir(owner),
            (*sle)[sfOwnerNode], sle->key(), true))
            throw std::runtime_error("IBC owner directory mismatch");
        increaseOwnerCount(ctx_.view(), account, {}, -1, ctx_.journal);
        ctx_.view().update(account);
        ctx_.view().erase(sle);
    }

    std::uint64_t timeNs() const override
    {
        return (std::uint64_t(ctx_.view().header().parentCloseTime.time_since_epoch().count()) +
            946684800ULL) * 1000000000ULL;
    }
    std::uint64_t height() const override
    {
        return ctx_.view().header().seq;
    }
};

std::string
selfConsensus(ApplyContext& ctx, LedgerStore const& store,
    std::string const& stateAny, std::string const& heightBytes,
    std::string const& headerBytes)
{
    P const envelope(stateAny);
    if (envelope.b(1) != "/ibc.lightclients.xrpledger.v1.ClientState")
        throw std::runtime_error("wrong self-client type");
    P const state(envelope.b(2));
    auto const config = store.get("params");
    if (!config)
        throw std::runtime_error("IBC host parameters not initialized");
    P const params(*config);
    if (state.b(1) != params.b(3) || state.n(2) != params.n(4) ||
        state.n(5) != params.n(2) || state.n(8) || !state.n(6) || !state.n(7) ||
        state.all(4).size() != params.all(1).size())
        throw std::runtime_error("self-client parameters mismatch");
    for (std::size_t i = 0; i < state.all(4).size(); ++i)
        if (state.all(4)[i].bytes != params.all(1)[i].bytes)
            throw std::runtime_error("self-client UNL mismatch");
    P const height(heightBytes);
    if (headerBytes.size() != 118 || height.n(1) != 0 ||
        height.n(2) > UINT32_MAX || height.n(2) > state.n(3))
        throw std::runtime_error("invalid self-consensus header");
    auto const header = deserializeHeader(makeSlice(headerBytes));
    // Transactions run before the current ledger's skip list is updated.
    // Index the inherited list using the last sequence stored in the entry.
    auto const& view = ctx.view();
    std::optional<uint256> expected;
    if (header.seq == view.seq() - 1)
        expected = view.header().parentHash;
    else if (header.seq < view.seq() - 1)
    {
        if (auto const entry = view.read(keylet::skip()))
        {
            auto const last = entry->getFieldU32(sfLastLedgerSequence);
            auto const hashes = entry->getFieldV256(sfHashes);
            if (header.seq <= last && last - header.seq < hashes.size())
                expected = hashes[hashes.size() - 1 - (last - header.seq)];
        }
    }
    if (header.seq != height.n(2) || !expected ||
        *expected != calculateLedgerHash(header))
        throw std::runtime_error("self-consensus not anchored in ledger skip list");
    auto const raw = [](uint256 const& v) {
        return std::string(reinterpret_cast<char const*>(v.data()), v.size());
    };
    auto const ns = (std::uint64_t(header.closeTime.time_since_epoch().count()) +
        946684800ULL) * 1000000000ULL;
    return ibc::any("/ibc.lightclients.xrpledger.v1.ConsensusState",
        P::bytes(1, raw(*expected)) + P::bytes(2, raw(header.accountHash)) + P::number(3, ns));
}
}  // namespace

void
ibc::confirmEmission(ApplyContext& ctx, AccountID const& issuer, std::string const& channel,
    std::uint64_t sequence, std::string const& request, std::string const& ack)
{
    LedgerStore store(ctx, issuer);
    FabricClient verifier(store.timeNs());
    Core core(store, verifier);
    auto const key = "emission/confirmed/" + request;
    if (store.get(key))
        throw std::runtime_error("emission already confirmed");
    core.acknowledge(toBase58(issuer), "emissao", channel, sequence, ack);
    store.put(key, ack);
}

NotTEC
IBCMessage::preflight(PreflightContext const& ctx)
{
    if (!ctx.rules.enabled(featureDetranIBC))
        return temDISABLED;
    auto const& data = ctx.tx[sfIBCMessage];
    if (data.empty() || data.size() > 65536)
        return temMALFORMED;
    try
    {
        P const message(text(data));
        if (message.b(1).empty() || message.b(2).empty())
            return temMALFORMED;
    }
    catch (std::exception const&)
    {
        return temMALFORMED;
    }
    return tesSUCCESS;
}

TER
IBCMessage::doApply()
{
    try
    {
        LedgerStore store(ctx_, accountID_);
        ibc::FabricClient verifier(store.timeNs());
        ibc::Core core(store, verifier,
            [&](auto const& state, auto const& height, auto const& proof) {
                return selfConsensus(ctx_, store, state, height, proof);
            });
        auto const raw = text(ctx_.tx[sfIBCMessage]);
        P const message(raw);
        auto const type = message.b(1);
        P const args(message.b(2));
        auto const actor = toBase58(accountID_);
        if (type == "/detran.ibc.v1.Configure")
        {
            // Private-network bootstrap authority: the genesis root account.
            if (actor != "rHb9CJAWyB4rj91VRWn96DkukG4bwdtyTh" || store.get("params"))
                return tecNO_PERMISSION;
            auto const& keys = args.all(1);
            if (keys.empty() || keys.size() > 64 || args.n(2) > keys.size() ||
                args.n(2) * 3 <= keys.size() * 2 || args.b(3).empty() ||
                args.n(4) < 3 || args.n(4) != ctx_.registry.get().getNetworkIDService().getNetworkID())
                return tecNO_PERMISSION;
            std::set<std::string> unique;
            for (auto const& key : keys)
            {
                if (key.bytes.size() != 33 || !unique.insert(key.bytes).second)
                    return tecNO_PERMISSION;
            }
            store.put("params", message.b(2));
            return tesSUCCESS;
        }
        if (type == "/detran.ibc.v1.BindPort")
        {
            if (actor != "rHb9CJAWyB4rj91VRWn96DkukG4bwdtyTh")
                return tecNO_PERMISSION;
            core.bindPort(args.b(1), args.b(2));
            return tesSUCCESS;
        }
        if (type == "/detran.ibc.v1.SendPacket")
            core.send(actor, args.b(1), args.b(2), args.b(3), args.n(4));
        else if (type == "/detran.ibc.v1.WriteAcknowledgement")
        {
            if (ctx_.view().rules().enabled(featureDetranAnonCreds) && args.b(1) == "emissao")
                return tecNO_PERMISSION;
            core.acknowledge(actor, args.b(1), args.b(2), args.n(3), args.b(4));
        }
        else
        {
            auto const event = core.execute(raw);
            if (!event.empty())
                store.put("events/" + to_string(ctx_.tx.getTransactionID()), event);
        }
        return tesSUCCESS;
    }
    catch (std::exception const& e)
    {
        JLOG(j_.warn()) << "IBC message rejected: " << e.what();
        return tecNO_PERMISSION;
    }
}

void
IBCMessage::visitInvariantEntry(bool, SLE::const_ref, SLE::const_ref after)
{
    if (!after || after->getType() != ltIBC_STATE)
        return;
    ++stateChanges_;
    auto const path = text((*after)[sfIBCPath]);
    invalidState_ = invalidState_ || text((*after)[sfIBCPrefix]) != "ibc" ||
        path.empty() || path.size() > 1024 ||
        ibc::stateKey(path).key != after->key() ||
        (*after)[sfIBCValue].size() > 262144;
}

bool
IBCMessage::finalizeInvariants(STTx const&, TER, XRPAmount,
    ReadView const&, beast::Journal const&)
{
    return !invalidState_ && stateChanges_ <= 128;
}
}  // namespace xrpl
