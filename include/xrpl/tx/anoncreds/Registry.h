#pragma once

#include <xrpl/json/json_value.h>
#include <xrpl/protocol/AccountID.h>
#include <xrpl/protocol/Keylet.h>
#include <xrpl/protocol/Serializer.h>
#include <xrpl/protocol/digest.h>

#include <cstdint>
#include <string_view>

namespace xrpl::anoncreds {

enum class Kind : std::uint8_t
{
    Schema = 1,
    CredentialDefinition = 2,
    RevocationDefinition = 3,
    RevocationStatus = 4,
    AuthorizeIssuer = 5,
    DisableIssuer = 6,
    ConfirmRevokedEmission = 7,
};

inline constexpr std::size_t kMaxId = 512;
inline constexpr std::size_t kMaxData = 64 * 1024;
inline constexpr std::uint64_t kRippleEpoch = 946684800;

inline bool
isUnsigned(json::Value const& value)
{
    return value.isUInt() || (value.isInt() && value.asInt() >= 0);
}

inline bool
validID(std::string_view id)
{
    if (id.empty() || id.size() > kMaxId)
        return false;
    for (unsigned char c : id)
        if (c < 0x21 || c > 0x7e)
            return false;
    return true;
}

inline Keylet
recordKey(AccountID const& issuer, Kind kind, std::string_view id, std::uint32_t version = 0)
{
    Serializer s;
    s.add32(0x41435200);  // ACR: AnonCreds Registry
    s.addBitString(issuer);
    s.add8(static_cast<std::uint8_t>(kind));
    s.add32(version);
    s.addRaw(makeSlice(id));
    return {ltANON_CREDS_RECORD, sha512Half(s.slice())};
}

}  // namespace xrpl::anoncreds
