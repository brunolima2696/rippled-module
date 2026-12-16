#pragma once

#include <xrpl/protocol/Keylet.h>
#include <xrpl/protocol/Serializer.h>
#include <xrpl/protocol/digest.h>

#include <stdexcept>
#include <string>

namespace xrpl::ibc {

inline Keylet
stateKey(std::string const& path)
{
    if (path.empty() || path.size() > 65535 || path.find('\0') != std::string::npos)
        throw std::runtime_error("invalid IBC path");
    Serializer data;
    data.add32(0x49424300);
    data.add16(3);
    data.addRaw("ibc", 3);
    data.add16(static_cast<std::uint16_t>(path.size()));
    data.addRaw(makeSlice(path));
    return {ltIBC_STATE, sha512Half(data.slice())};
}

}  // namespace xrpl::ibc
