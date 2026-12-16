#include <xrpld/rpc/Context.h>
#include <xrpld/rpc/detail/RPCLedgerHelpers.h>
#include <xrpld/rpc/handlers/Handlers.h>

#include <xrpl/json/json_reader.h>
#include <xrpl/ledger/ReadView.h>
#include <xrpl/protocol/ErrorCodes.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/jss.h>
#include <xrpl/tx/anoncreds/Registry.h>

namespace xrpl {
namespace {
using anoncreds::Kind;
using anoncreds::recordKey;

std::optional<Kind>
parseKind(json::Value const& field)
{
    if (!field.isString())
        return std::nullopt;
    auto const name = field.asString();
    if (name == "schema")
        return Kind::Schema;
    if (name == "credential_definition")
        return Kind::CredentialDefinition;
    if (name == "revocation_definition")
        return Kind::RevocationDefinition;
    if (name == "revocation_status")
        return Kind::RevocationStatus;
    if (name == "issuer")
        return Kind::AuthorizeIssuer;
    return std::nullopt;
}

std::uint64_t
timestamp(SLE const& entry)
{
    return anoncreds::kRippleEpoch + entry[sfCloseTime];
}
}  // namespace

json::Value
doAnonCredsGet(rpc::JsonContext& ctx)
{
    if (!ctx.params.isMember(jss::ledger_index) && !ctx.params.isMember(jss::ledger_hash))
        ctx.params[jss::ledger_index] = "validated";
    auto const& params = ctx.params;
    auto const kind = parseKind(params["kind"]);
    auto const issuer = params["issuer"].isString()
        ? parseBase58<AccountID>(params["issuer"].asString()) : std::nullopt;
    if (!kind || !issuer)
        return rpc::makeError(RpcInvalidParams);
    std::string id;
    if (*kind == Kind::AuthorizeIssuer)
    {
        if (params.isMember("id"))
            return rpc::makeError(RpcInvalidParams);
    }
    else
    {
        if (!params["id"].isString() || !anoncreds::validID(id = params["id"].asString()))
            return rpc::makeError(RpcInvalidParams);
    }
    bool const byVersion = params.isMember("version");
    bool const byTime = params.isMember("timestamp");
    if (((byVersion || byTime) && *kind != Kind::RevocationStatus) ||
        (byVersion && (byTime || !anoncreds::isUnsigned(params["version"]) ||
            !params["version"].asUInt())) ||
        (byTime && !anoncreds::isUnsigned(params["timestamp"])))
        return rpc::makeError(RpcInvalidParams);

    std::shared_ptr<ReadView const> ledger;
    auto result = rpc::lookupLedger(ledger, ctx);
    if (!ledger)
        return result;
    if (!ledger->header().validated)
        return rpc::makeError(RpcLgrNotValidated);
    if (!ledger->rules().enabled(featureDetranAnonCreds))
        return rpc::makeError(RpcNotEnabled);

    std::uint32_t version = 0;
    if (*kind == Kind::RevocationStatus)
    {
        auto const def = ledger->read(recordKey(*issuer, Kind::RevocationDefinition, id));
        if (!def)
            return rpc::makeError(RpcEntryNotFound);
        auto const latest = (*def)[~sfAnonCredsLatest].value_or(0);
        version = byVersion ? params["version"].asUInt() : latest;
        if (byTime)
        {
            // Versions are gap-free, and their ledger times never decrease.
            // On a tie, choose the highest version at that timestamp.
            std::uint32_t first = 1;
            while (first <= version)
            {
                auto const mid = first + (version - first) / 2;
                auto const entry = ledger->read(recordKey(*issuer, *kind, id, mid));
                if (!entry)
                    return rpc::makeError(RpcInternal);
                if (timestamp(*entry) > params["timestamp"].asUInt())
                    version = mid - 1;
                else if (mid == version)
                    break;
                else
                    first = mid + 1;
            }
        }
        if (!version || version > latest)
            return rpc::makeError(RpcEntryNotFound);
    }
    auto const key = recordKey(*issuer, *kind, id, version);
    auto const entry = ledger->read(key);
    if (!entry)
        return rpc::makeError(RpcEntryNotFound);
    auto const raw = (*entry)[sfAnonCredsData];
    std::string const data(raw.begin(), raw.end());
    if (*kind == Kind::AuthorizeIssuer)
        result["authorized"] = data == "1";
    else
    {
        json::Value value;
        if (!json::Reader{}.parse(data, value))
            return rpc::makeError(RpcInternal);
        result["data"] = std::move(value);
        result["id"] = id;
        result["version"] = version;
    }
    result["issuer"] = toBase58(*issuer);
    result["index"] = to_string(key.key);
    result["timestamp"] = std::to_string(timestamp(*entry));
    result["record_ledger_index"] = (*entry)[sfPreviousTxnLgrSeq];
    return result;
}
}  // namespace xrpl
