#pragma once

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace xrpl::ibc {

// Small bounded protobuf wire reader. Unknown fields remain available; duplicate
// singular fields are rejected instead of silently selecting attacker input.
struct Proto
{
    struct Value
    {
        unsigned wire;
        std::uint64_t number;
        std::string bytes;
    };
    std::map<unsigned, std::vector<Value>> fields;

    static std::uint64_t
    varint(std::string_view s, std::size_t& p)
    {
        std::uint64_t n = 0;
        for (unsigned shift = 0; shift < 70; shift += 7)
        {
            if (p >= s.size())
                throw std::runtime_error("truncated protobuf varint");
            auto const b = static_cast<unsigned char>(s[p++]);
            if (shift == 63 && b > 1)
                throw std::runtime_error("protobuf overflow");
            n |= std::uint64_t(b & 127) << shift;
            if (!(b & 128))
                return n;
        }
        throw std::runtime_error("protobuf varint overflow");
    }

    explicit Proto(std::string_view s = {})
    {
        if (s.size() > 1024 * 1024)
            throw std::runtime_error("IBC protobuf exceeds limit");
        std::size_t p = 0;
        unsigned count = 0;
        while (p < s.size())
        {
            if (++count > 4096)
                throw std::runtime_error("too many protobuf fields");
            auto const tag = varint(s, p);
            auto const id = tag >> 3;
            unsigned const wire = tag & 7;
            if (!id || id > 536870911)
                throw std::runtime_error("invalid protobuf tag");
            Value v{wire, 0, {}};
            if (wire == 0)
                v.number = varint(s, p);
            else if (wire == 2)
            {
                auto const size = varint(s, p);
                if (size > s.size() - p)
                    throw std::runtime_error("truncated protobuf bytes");
                v.bytes = std::string{s.substr(p, size)};
                p += size;
            }
            else
                throw std::runtime_error("unsupported protobuf wire type");
            fields[id].push_back(std::move(v));
        }
    }

    std::vector<Value> const&
    all(unsigned id) const
    {
        static std::vector<Value> const empty;
        auto i = fields.find(id);
        return i == fields.end() ? empty : i->second;
    }

    Value const*
    one(unsigned id, unsigned wire) const
    {
        auto const& v = all(id);
        if (v.empty())
            return nullptr;
        if (v.size() != 1 || v.front().wire != wire)
            throw std::runtime_error("duplicate/wrong protobuf field " +
                std::to_string(id) + " (expected wire " + std::to_string(wire) + ")");
        return &v.front();
    }

    std::string
    b(unsigned id) const
    {
        auto const* v = one(id, 2);
        return v ? v->bytes : std::string{};
    }

    std::uint64_t
    n(unsigned id) const
    {
        auto const* v = one(id, 0);
        return v ? v->number : 0;
    }

    static void
    appendVarint(std::string& out, std::uint64_t n)
    {
        while (n >= 128)
        {
            out.push_back(static_cast<char>((n & 127) | 128));
            n >>= 7;
        }
        out.push_back(static_cast<char>(n));
    }

    static std::string
    bytes(unsigned id, std::string_view value)
    {
        if (value.empty())
            return {};
        std::string out;
        appendVarint(out, (std::uint64_t(id) << 3) | 2);
        appendVarint(out, value.size());
        out.append(value);
        return out;
    }

    static std::string
    number(unsigned id, std::uint64_t value)
    {
        if (!value)
            return {};
        std::string out;
        appendVarint(out, std::uint64_t(id) << 3);
        appendVarint(out, value);
        return out;
    }
};

inline std::string
any(std::string_view type, std::string_view body)
{
    return Proto::bytes(1, type) + Proto::bytes(2, body);
}

}  // namespace xrpl::ibc
