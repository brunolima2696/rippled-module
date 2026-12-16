#include <xrpl/tx/transactors/anoncreds/AnonCredsPublish.h>

#include <xrpl/json/json_reader.h>
#include <xrpl/ledger/helpers/AccountRootHelpers.h>
#include <xrpl/ledger/View.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/Indexes.h>
#include <xrpl/protocol/STAmount.h>
#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/tx/anoncreds/Registry.h>
#include <xrpl/tx/ibc/Proto.h>
#include <xrpl/tx/ibc/State.h>
#include <xrpl/tx/ibc/Emission.h>

#include <algorithm>
#include <charconv>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace xrpl {
namespace {
using anoncreds::Kind;
using anoncreds::recordKey;
using P = ibc::Proto;

std::uint32_t
credentialIndex(std::string_view id)
{
    if (!id.starts_with("CRLV-"))
        return 0;
    id.remove_prefix(5);
    std::uint32_t index = 0;
    auto const [end, error] = std::from_chars(id.data(), id.data() + id.size(), index);
    return error == std::errc{} && end == id.data() + id.size() ? index : 0;
}

std::string
text(Slice slice)
{
    return {slice.begin(), slice.end()};
}

bool
nonemptyString(json::Value const& value)
{
    return value.isString() && !value.asString().empty();
}

NotTEC
validOrMalformed(bool valid)
{
    if (valid)
        return tesSUCCESS;
    return temMALFORMED;
}

bool
decode(Slice raw, json::Value& object)
{
    return !raw.empty() && raw.size() <= anoncreds::kMaxData &&
        json::Reader{}.parse(text(raw), object) && object.isObject();
}

std::optional<std::vector<std::uint32_t>>
revokedIndices(json::Value const& list, std::uint32_t limit)
{
    if (!list.isArray() || list.size() > limit)
        return std::nullopt;
    std::vector<std::uint32_t> result;
    for (auto const& item : list)
    {
        if (!anoncreds::isUnsigned(item))
            return std::nullopt;
        auto const index = item.asUInt();
        if (!index || index > limit || (!result.empty() && index <= result.back()))
            return std::nullopt;
        result.push_back(index);
    }
    return result;
}

TER
insertRecord(
    ApplyContext& ctx,
    AccountID const& owner,
    Keylet const& key,
    Kind kind,
    Slice id,
    Slice data,
    std::uint32_t version)
{
    auto account = ctx.view().peek(keylet::account(owner));
    if (!account)
        return tecNO_ENTRY;
    if (STAmount((*account)[sfBalance]).xrp() <
        accountReserve(ctx.view(), account, ctx.journal, {.ownerCountDelta = 1}))
        return tecINSUFFICIENT_RESERVE;
    auto entry = std::make_shared<SLE>(key);
    (*entry)[sfAccount] = owner;
    (*entry)[sfAnonCredsKind] = static_cast<std::uint8_t>(kind);
    (*entry)[sfAnonCredsID] = id;
    (*entry)[sfAnonCredsData] = data;
    (*entry)[sfAnonCredsVersion] = version;
    (*entry)[sfCloseTime] = ctx.view().header().parentCloseTime.time_since_epoch().count();
    if (auto const result = dirLink(ctx.view(), owner, entry, sfOwnerNode); result != tesSUCCESS)
        return result;
    ctx.view().insert(entry);
    increaseOwnerCount(ctx.view(), account, {}, 1, ctx.journal);
    ctx.view().update(account);
    return tesSUCCESS;
}

}  // namespace

NotTEC
AnonCredsPublish::preflight(PreflightContext const& ctx)
{
    if (!ctx.rules.enabled(featureDetranAnonCreds))
        return temDISABLED;
    auto const kind = static_cast<Kind>(ctx.tx[sfAnonCredsKind]);
    auto const id = text(ctx.tx[sfAnonCredsID]);
    if (!anoncreds::validID(id))
        return temMALFORMED;
    auto const raw = ctx.tx[~sfAnonCredsData];
    auto const version = ctx.tx[~sfAnonCredsVersion];
    auto const emission = ctx.tx[~sfAnonCredsEmission];
    if (emission && (emission->empty() || emission->size() > 4096 ||
            (kind != Kind::RevocationStatus && kind != Kind::ConfirmRevokedEmission)))
        return temMALFORMED;
    if (kind == Kind::ConfirmRevokedEmission)
        return validOrMalformed(emission.has_value() && !raw && !version);
    if (kind == Kind::AuthorizeIssuer || kind == Kind::DisableIssuer)
        return validOrMalformed(!raw && !version && parseBase58<AccountID>(id).has_value());
    if (kind < Kind::Schema || kind > Kind::RevocationStatus ||
        (kind == Kind::RevocationStatus) != version.has_value() ||
        (version && !*version) || !raw)
        return temMALFORMED;
    json::Value parsed;
    if (!decode(*raw, parsed))
        return temMALFORMED;
    auto const& object = parsed;
    if (kind == Kind::RevocationStatus)
        return validOrMalformed(nonemptyString(object["accumulator"]) &&
            object["revoked"].isArray() && object.size() == 2);
    if (!object["id"].isString() || object["id"].asString() != id)
        return temMALFORMED;
    auto const& value = object["value"];
    if (kind == Kind::Schema)
    {
        auto const& attributes = object["attrNames"];
        if (!nonemptyString(object["name"]) || !nonemptyString(object["version"]) ||
            !attributes.isArray() || !attributes.size() || attributes.size() > 125)
            return temMALFORMED;
        std::set<std::string> seen;
        for (auto const& attr : attributes)
            if (!nonemptyString(attr) || !seen.insert(attr.asString()).second)
                return temMALFORMED;
        return tesSUCCESS;
    }
    if (!value.isObject())
        return temMALFORMED;
    if (kind == Kind::CredentialDefinition)
        return validOrMalformed(nonemptyString(object["schemaId"]) && nonemptyString(object["tag"]) &&
                object["type"].isString() && object["type"].asString() == "CL" &&
                value["primary"].isObject());
    return validOrMalformed(nonemptyString(object["credDefId"]) && nonemptyString(object["tag"]) &&
            object["revocDefType"].isString() && object["revocDefType"].asString() == "CL_ACCUM" &&
            anoncreds::isUnsigned(value["maxCredNum"]) && value["maxCredNum"].asUInt() > 0 &&
            value["maxCredNum"].asUInt() <= 10000 && nonemptyString(value["tailsHash"]) &&
            nonemptyString(value["tailsLocation"]) && value["publicKeys"].isObject());
}

TER
AnonCredsPublish::doApply()
{
    auto& view = ctx_.view();
    auto const kind = static_cast<Kind>(ctx_.tx[sfAnonCredsKind]);
    auto const id = text(ctx_.tx[sfAnonCredsID]);
    if (kind == Kind::AuthorizeIssuer || kind == Kind::DisableIssuer)
    {
        // The private network administrator must first replace the public
        // genesis signing key with a regular key or signer list.
        auto const admin = view.read(keylet::account(accountID_));
        if (toBase58(accountID_) != "rHb9CJAWyB4rj91VRWn96DkukG4bwdtyTh" ||
            !admin || !admin->isFlag(lsfDisableMaster))
            return tecNO_PERMISSION;
        auto const issuer = parseBase58<AccountID>(id);
        if (!issuer || !view.exists(keylet::account(*issuer)))
            return tecNO_ENTRY;
        auto const key = recordKey(*issuer, Kind::AuthorizeIssuer, {});
        auto entry = view.peek(key);
        std::string_view const active = kind == Kind::AuthorizeIssuer ? "1" : "0";
        if (!entry)
        {
            if (kind == Kind::DisableIssuer)
                return tecNO_ENTRY;
            return insertRecord(ctx_, accountID_, key, Kind::AuthorizeIssuer,
                makeSlice(id), makeSlice(active), 0);
        }
        (*entry)[sfAnonCredsData] = makeSlice(active);
        (*entry)[sfCloseTime] = view.header().parentCloseTime.time_since_epoch().count();
        view.update(entry);
        return tesSUCCESS;
    }

    auto const auth = view.read(recordKey(accountID_, Kind::AuthorizeIssuer, {}));
    if (!auth || text((*auth)[sfAnonCredsData]) != "1")
        return tecNO_PERMISSION;
    auto const emission = ctx_.tx[~sfAnonCredsEmission];
    auto def = view.peek(recordKey(accountID_, Kind::RevocationDefinition, id));
    std::uint32_t priorIndex = 0;
    std::uint64_t sequence = 0;
    std::string channel, request, ack;
    if (emission)
    {
        if (!view.rules().enabled(featureDetranIBC) || !def)
            return tecNO_PERMISSION;
        try
        {
            P const confirm(text(*emission));
            channel = confirm.b(1);
            sequence = confirm.n(2);
            ack = confirm.b(3);
            if (!channel.starts_with("channel-") || !anoncreds::validID(channel) || !sequence)
                return tecNO_PERMISSION;
            auto const entry = view.read(ibc::stateKey(
                "receivedPackets/ports/emissao/channels/" + channel + "/sequences/" +
                std::to_string(sequence)));
            if (!entry)
                return tecNO_ENTRY;
            P const packet(text((*entry)[sfIBCValue]));
            json::Value a, p, definition;
            if (packet.b(2) != "emissao" || !decode(makeSlice(packet.b(6)), p) ||
                !decode(makeSlice(ack), a) ||
                !decode(std::as_const(*def)[sfAnonCredsData], definition))
                return tecNO_PERMISSION;
            auto const& payload = std::as_const(p);
            auto const& response = std::as_const(a);
            auto const& cred = std::as_const(definition)["credDefId"];
            if (!nonemptyString(payload["pedidoID"]) || !nonemptyString(payload["crlvAnterior"]) ||
                !nonemptyString(payload["credDefCRLV"]) || payload["credDefCRLV"] != cred ||
                !response["ok"].isBool() || !response["ok"].asBool() ||
                response["pedidoID"] != payload["pedidoID"] || !nonemptyString(response["idCRLV"]) ||
                !nonemptyString(response["hashCredDef"]) || response.size() != 5 ||
                !response["motivo"].isString() || !response["motivo"].asString().empty())
                return tecNO_PERMISSION;
            request = payload["pedidoID"].asString();
            priorIndex = credentialIndex(payload["crlvAnterior"].asString());
            if (!anoncreds::validID(request) || !priorIndex ||
                credentialIndex(response["idCRLV"].asString()) <= priorIndex)
                return tecNO_PERMISSION;
            if (kind == Kind::ConfirmRevokedEmission)
            {
                auto const previous = (*def)[~sfAnonCredsLatest].valueOr(0);
                auto const status = view.read(recordKey(accountID_, Kind::RevocationStatus, id, previous));
                json::Value data;
                if (!status || !decode((*status)[sfAnonCredsData], data))
                    return tecNO_ENTRY;
                auto const indices = revokedIndices(std::as_const(data)["revoked"],
                    std::as_const(definition)["value"]["maxCredNum"].asUInt());
                if (!indices || !std::ranges::binary_search(*indices, priorIndex))
                    return tecNO_PERMISSION;
                ibc::confirmEmission(ctx_, accountID_, channel, sequence, request, ack);
                return tesSUCCESS;
            }
        }
        catch (std::exception const&)
        {
            return tecNO_PERMISSION;
        }
    }
    auto const data = ctx_.tx[sfAnonCredsData];
    auto const version = ctx_.tx[~sfAnonCredsVersion].value_or(0);
    auto const key = recordKey(accountID_, kind, id, version);
    if (view.exists(key))
        return tecDUPLICATE;
    json::Value parsed;
    if (!decode(data, parsed))
        return tecINTERNAL;
    auto const& object = parsed;
    if (kind == Kind::CredentialDefinition || kind == Kind::RevocationDefinition)
    {
        auto const ref = kind == Kind::CredentialDefinition ? Kind::Schema : Kind::CredentialDefinition;
        auto const refID = object[kind == Kind::CredentialDefinition ? "schemaId" : "credDefId"].asString();
        if (!anoncreds::validID(refID) || !view.exists(recordKey(accountID_, ref, refID)))
            return tecNO_ENTRY;
    }
    if (kind != Kind::RevocationStatus)
        return insertRecord(ctx_, accountID_, key, kind, makeSlice(id), data, version);

    if (!def)
        return tecNO_ENTRY;
    auto const previous = (*def)[~sfAnonCredsLatest].valueOr(0);
    if (previous == std::numeric_limits<std::uint32_t>::max() || version != previous + 1)
        return tecNO_PERMISSION;
    json::Value definition;
    if (!decode(std::as_const(*def)[sfAnonCredsData], definition))
        return tecINTERNAL;
    auto const limit = std::as_const(definition)["value"]["maxCredNum"].asUInt();
    auto const indices = revokedIndices(object["revoked"], limit);
    if (!indices || (emission && (!previous || !std::ranges::binary_search(*indices, priorIndex))))
        return tecNO_PERMISSION;
    if (previous)
    {
        auto const prior = view.read(recordKey(accountID_, kind, id, previous));
        json::Value priorData;
        if (!prior || !decode((*prior)[sfAnonCredsData], priorData))
            return tecINTERNAL;
        auto const priorIndices = revokedIndices(std::as_const(priorData)["revoked"], limit);
        // The Detran registry only supports permanent revocation.
        if (!priorIndices || indices->size() <= priorIndices->size() ||
            !std::ranges::includes(*indices, *priorIndices) ||
            object["accumulator"] == std::as_const(priorData)["accumulator"])
            return tecNO_PERMISSION;
    }
    if (auto const result = insertRecord(ctx_, accountID_, key, kind, makeSlice(id), data, version);
        result != tesSUCCESS)
        return result;
    (*def)[sfAnonCredsLatest] = version;
    view.update(def);
    if (emission)
    {
        try
        {
            ibc::confirmEmission(ctx_, accountID_, channel, sequence, request, ack);
        }
        catch (std::exception const&)
        {
            return tecNO_PERMISSION;
        }
    }
    return tesSUCCESS;
}

void
AnonCredsPublish::visitInvariantEntry(bool deleted, SLE::const_ref before, SLE::const_ref after)
{
    if ((!before || before->getType() != ltANON_CREDS_RECORD) &&
        (!after || after->getType() != ltANON_CREDS_RECORD))
        return;
    ++writes_;
    invalid_ = invalid_ || deleted || !after ||
        after->getType() != ltANON_CREDS_RECORD || (*after)[sfAnonCredsData].empty() ||
        (*after)[sfAnonCredsData].size() > anoncreds::kMaxData;
}

bool
AnonCredsPublish::finalizeInvariants(
    STTx const&, TER, XRPAmount, ReadView const&, beast::Journal const&)
{
    return !invalid_ && writes_ <= 2;
}
}  // namespace xrpl
