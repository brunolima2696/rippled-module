#include <xrpld/app/consensus/RCLValidations.h>
#include <xrpld/app/main/Application.h>
#include <xrpld/app/ledger/LedgerMaster.h>
#include <xrpld/rpc/Context.h>
#include <xrpld/rpc/detail/RPCLedgerHelpers.h>
#include <xrpld/rpc/handlers/Handlers.h>

#include <xrpl/basics/strHex.h>
#include <xrpl/ledger/Ledger.h>
#include <xrpl/protocol/ErrorCodes.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/LedgerHeader.h>
#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/Serializer.h>
#include <xrpl/protocol/jss.h>
#include <xrpl/tx/ibc/Proto.h>
#include <xrpl/tx/ibc/State.h>

namespace xrpl {
namespace {
using P = ibc::Proto;

std::string
text(Slice b)
{
    return {b.begin(), b.end()};
}

std::shared_ptr<ReadView const>
validated(rpc::JsonContext& ctx, json::Value& result)
{
    if (!ctx.params.isMember(jss::ledger_index) && !ctx.params.isMember(jss::ledger_hash))
        ctx.params[jss::ledger_index] = "validated";
    std::shared_ptr<ReadView const> ledger;
    result = rpc::lookupLedger(ledger, ctx);
    if (!ledger)
        return {};
    if (!ledger->header().validated)
    {
        result = rpc::makeError(RpcLgrNotValidated);
        return {};
    }
    return ledger;
}

std::string
proofBytes(Ledger const& ledger, uint256 const& key)
{
    auto const nodes = ledger.stateMap().getQueryProof(key);
    std::string result;
    for (auto const& node : nodes)
    {
        if (node.size() >= 4 && node[0] == 'M' && node[1] == 'I' && node[2] == 'N' && node[3] == 0)
        {
            if (node.size() != 516)
                throw std::runtime_error("invalid inner proof node");
            result += P::bytes(1, std::string_view(reinterpret_cast<char const*>(node.data() + 4), 512));
        }
        else if (node.size() > 36 && node[0] == 'M' && node[1] == 'L' && node[2] == 'N' && node[3] == 0)
        {
            result += P::bytes(2, std::string_view(reinterpret_cast<char const*>(node.data() + 4), node.size() - 36));
            result += P::bytes(3, std::string_view(reinterpret_cast<char const*>(node.data() + node.size() - 32), 32));
        }
        else
            throw std::runtime_error("unexpected account-state proof node");
    }
    return result;
}
}  // namespace

json::Value
doIBCInfo(rpc::JsonContext& ctx)
{
    json::Value result;
    auto const ledger = validated(ctx, result);
    if (!ledger)
        return result;
    if (!ledger->rules().enabled(featureDetranIBC))
        return rpc::makeError(RpcNotEnabled);
    result["version"] = 1;
    auto const params = ledger->read(ibc::stateKey("params"));
    result["configured"] = static_cast<bool>(params);
    if (params)
        result["parameters"] = strHex((*params)[sfIBCValue]);
    return result;
}

json::Value
doIBCHeader(rpc::JsonContext& ctx)
{
    json::Value result;
    auto const ledger = validated(ctx, result);
    if (!ledger)
        return result;
    Serializer header;
    addRaw(ledger->header(), header);
    result["header"] = strHex(header.peekData());
    result["validations"] = json::Value(json::ValueType::Array);
    auto const vals = ctx.app.getValidations().getTrustedForLedger(
        ledger->header().hash, ledger->header().seq);
    for (auto const& validation : vals)
        result["validations"].append(strHex(validation->getSerialized()));
    // Historical signatures may have expired from the node's cache. Return
    // only actual signatures; never manufacture a certificate from RPC flags.
    return result;
}

json::Value
doIBCQuery(rpc::JsonContext& ctx)
{
    if (!ctx.params.isMember("path") || !ctx.params["path"].isString())
        return rpc::makeError(RpcInvalidParams);
    auto const path = ctx.params["path"].asString();
    if (path.empty() || path.size() > 1024 || path.find('\0') != std::string::npos)
        return rpc::makeError(RpcInvalidParams);
    json::Value result;
    auto const view = validated(ctx, result);
    if (!view)
        return result;
    auto const ledger = std::dynamic_pointer_cast<Ledger const>(view);
    if (!ledger)
        return rpc::makeError(RpcLgrNotFound);
    auto const key = ibc::stateKey(path);
    auto const sle = ledger->read(key);
    result["exists"] = static_cast<bool>(sle);
    result["value"] = sle ? strHex((*sle)[sfIBCValue]) : "";
    result["proof"] = strHex(proofBytes(*ledger, key.key));
    return result;
}

json::Value
doIBCPackets(rpc::JsonContext& ctx)
{
    if (!ctx.params["port"].isString() || !ctx.params["channel"].isString())
        return rpc::makeError(RpcInvalidParams);
    auto const port = ctx.params["port"].asString();
    auto const channel = ctx.params["channel"].asString();
    if (port.empty() || channel.empty() || port.size() > 128 || channel.size() > 128)
        return rpc::makeError(RpcInvalidParams);
    json::Value result;
    auto const ledger = validated(ctx, result);
    if (!ledger)
        return result;
    bool const ack = ctx.params.isMember("acknowledgements") && ctx.params["acknowledgements"].asBool();
    bool const received = ctx.params.isMember("received") && ctx.params["received"].isBool() &&
        ctx.params["received"].asBool();
    auto const prefix = std::string(ack || received ? "receivedPackets" : "sentPackets") +
        "/ports/" + port + "/channels/" + channel + "/sequences/";
    uint256 marker;
    if (ctx.params.isMember("marker") && !ctx.params["marker"].asString().empty() &&
        !marker.parseHex(ctx.params["marker"].asString()))
        return rpc::makeError(RpcInvalidParams);
    result["packets"] = json::Value(json::ValueType::Array);
    unsigned scanned = 0;
    unsigned count = 0;
    for (auto it = ledger->sles.upperBound(marker); it != ledger->sles.end(); ++it)
    {
        if (scanned++ >= 1024 || count >= 100)
        {
            result["marker"] = to_string(marker);
            break;
        }
        auto const sle = *it;
        marker = sle->key();
        if (sle->getType() != ltIBC_STATE)
            continue;
        auto const path = text((*sle)[sfIBCPath]);
        if (!path.starts_with(prefix))
            continue;
        auto const suffix = path.substr(prefix.size());
        auto const counterpart = std::string(ack || received ? "ackData" : "commitments") +
            "/ports/" + port + "/channels/" + channel + "/sequences/" + suffix;
        auto const entry = ledger->read(ibc::stateKey(counterpart));
        if (!entry && !received)
            continue;
        json::Value record(json::ValueType::Object);
        record["packet"] = strHex((*sle)[sfIBCValue]);
        record["ack"] = (ack || received) && entry ? strHex((*entry)[sfIBCValue]) : "";
        record["height"] = ledger->header().seq;
        result["packets"].append(record);
        ++count;
    }
    return result;
}

json::Value
doIBCTx(rpc::JsonContext& ctx)
{
    auto tx = doTxJson(ctx);
    json::Value result(json::ValueType::Object);
    if (tx.isMember(jss::error))
    {
        if (tx[jss::error].asString() == "txnNotFound")
        {
            result["found"] = false;
            return result;
        }
        return tx;
    }
    result["found"] = true;
    result["validated"] = tx[jss::validated];
    result["ledger_index"] = tx[jss::ledger_index];
    result["transaction_result"] = tx[jss::meta]["TransactionResult"];
    result["events"] = json::Value(json::ValueType::Array);
    uint256 hash;
    if (!ctx.params[jss::transaction].isString() ||
        !hash.parseHex(ctx.params[jss::transaction].asString()))
        return rpc::makeError(RpcInvalidParams);
    auto const ledger = ctx.ledgerMaster.getValidatedLedger();
    if (!ledger)
        return result;
    auto const event = ledger->read(ibc::stateKey("events/" + to_string(hash)));
    if (event)
    {
        auto const textEvent = text((*event)[sfIBCValue]);
        auto const colon = textEvent.find(':');
        if (colon != std::string::npos)
        {
            json::Value e(json::ValueType::Object);
            e["kind"] = textEvent.substr(0, colon);
            e["id"] = textEvent.substr(colon + 1);
            result["events"].append(e);
        }
    }
    return result;
}
}  // namespace xrpl
