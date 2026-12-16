#include <xrpl/tx/ibc/FabricClient.h>

#include <openssl/evp.h>
#include <openssl/ecdsa.h>
#include <openssl/ec.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <openssl/x509_vfy.h>
#include <openssl/x509v3.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <set>
#include <stdexcept>
#include <vector>

namespace xrpl::ibc {
namespace {
using P = Proto;
using Cert = std::unique_ptr<X509, decltype(&X509_free)>;

void
check(bool condition, char const* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

P
body(std::string const& raw, std::string_view expected)
{
    P const value(raw);
    check(value.b(1) == expected, "unexpected Fabric protobuf type");
    return P(value.b(2));
}

Cert
certificate(std::string const& pem)
{
    std::unique_ptr<BIO, decltype(&BIO_free)> bio(
        BIO_new_mem_buf(pem.data(), static_cast<int>(pem.size())), BIO_free);
    check(static_cast<bool>(bio), "certificate allocation failed");
    Cert cert(PEM_read_bio_X509(bio.get(), nullptr, nullptr, nullptr), X509_free);
    check(static_cast<bool>(cert), "invalid Fabric certificate");
    return cert;
}

std::string
identityID(std::string const& serialized)
{
    P const identity(serialized);
    auto cert = certificate(identity.b(2));
    auto const size = i2d_re_X509_tbs(cert.get(), nullptr);
    check(size > 0, "invalid certificate body");
    std::string canonical(size, '\0');
    auto* p = reinterpret_cast<unsigned char*>(canonical.data());
    check(i2d_re_X509_tbs(cert.get(), &p) == size, "invalid certificate body");
    // Include MSP and canonical TBS, so PEM formatting or a high-S certificate
    // signature cannot manufacture a second identity for an N-out-of policy.
    return identity.b(1) + '\0' + canonical;
}

bool
canonicalSignature(EVP_PKEY* key, std::string const& signature)
{
    if (EVP_PKEY_base_id(key) != EVP_PKEY_EC)
        return false;
    auto const* begin = reinterpret_cast<unsigned char const*>(signature.data());
    auto const* p = begin;
    std::unique_ptr<ECDSA_SIG, decltype(&ECDSA_SIG_free)> sig(
        d2i_ECDSA_SIG(nullptr, &p, signature.size()), ECDSA_SIG_free);
    if (!sig || p != begin + signature.size())
        return false;
    auto const size = i2d_ECDSA_SIG(sig.get(), nullptr);
    if (size != static_cast<int>(signature.size()))
        return false;
    std::string encoded(size, '\0');
    auto* out = reinterpret_cast<unsigned char*>(encoded.data());
    if (i2d_ECDSA_SIG(sig.get(), &out) != size || encoded != signature)
        return false;
    std::unique_ptr<EC_KEY, decltype(&EC_KEY_free)> ec(EVP_PKEY_get1_EC_KEY(key), EC_KEY_free);
    std::unique_ptr<BIGNUM, decltype(&BN_free)> order(BN_new(), BN_free);
    if (!ec || !order || EC_GROUP_get_order(EC_KEY_get0_group(ec.get()), order.get(), nullptr) != 1)
        return false;
    BN_rshift1(order.get(), order.get());
    BIGNUM const* s = nullptr;
    ECDSA_SIG_get0(sig.get(), nullptr, &s);
    return !BN_is_zero(s) && !BN_is_negative(s) && BN_cmp(s, order.get()) <= 0;
}

bool
authenticate(P const& state, std::string const& serialized,
    std::string const& signature, std::string const& message,
    std::uint64_t nowNs, std::string const& msp)
{
    P const identity(serialized);
    if (identity.b(1) != msp)
        return false;
    P const infos(state.b(4));
    for (auto const& info : infos.all(1))
    {
        P const entry(info.bytes);
        if (entry.b(1) != msp || entry.n(4))
            continue;
        P const cfg(entry.b(2));
        check(cfg.n(1) == 0, "unsupported MSP provider");
        P const fabric(cfg.b(2));
        check(fabric.b(1) == msp, "MSP ID mismatch");
        // Restrict the initial profile to CA membership. Fail closed for
        // role/OU policies that require additional semantics.
        check(fabric.b(7).empty(), "custom MSP OU identifiers not supported");
        auto cert = certificate(identity.b(2));
        if (X509_check_ca(cert.get()) != 0)
            return false;
        std::unique_ptr<X509_STORE, decltype(&X509_STORE_free)> store(
            X509_STORE_new(), X509_STORE_free);
        check(static_cast<bool>(store), "certificate store allocation failed");
        for (auto const& root : fabric.all(2))
        {
            auto ca = certificate(root.bytes);
            check(X509_STORE_add_cert(store.get(), ca.get()) == 1, "invalid/duplicate root CA");
        }
        std::vector<Cert> intermediates;
        auto* chain = sk_X509_new_null();
        check(chain != nullptr, "certificate chain allocation failed");
        std::unique_ptr<STACK_OF(X509), std::function<void(STACK_OF(X509)*)>>
            chainGuard(chain, [](STACK_OF(X509)* p) { sk_X509_free(p); });
        for (auto const& intermediate : fabric.all(3))
        {
            intermediates.push_back(certificate(intermediate.bytes));
            check(sk_X509_push(chain, intermediates.back().get()) != 0,
                "certificate chain allocation failed");
        }
        for (auto const& raw : fabric.all(5))
        {
            std::unique_ptr<BIO, decltype(&BIO_free)> bio(
                BIO_new_mem_buf(raw.bytes.data(), static_cast<int>(raw.bytes.size())), BIO_free);
            std::unique_ptr<X509_CRL, decltype(&X509_CRL_free)> crl(
                d2i_X509_CRL_bio(bio.get(), nullptr), X509_CRL_free);
            check(static_cast<bool>(crl), "invalid MSP revocation list");
            check(X509_STORE_add_crl(store.get(), crl.get()) == 1, "cannot add CRL");
            X509_STORE_set_flags(store.get(), X509_V_FLAG_CRL_CHECK);
        }
        std::unique_ptr<X509_STORE_CTX, decltype(&X509_STORE_CTX_free)> ctx(
            X509_STORE_CTX_new(), X509_STORE_CTX_free);
        check(ctx && X509_STORE_CTX_init(ctx.get(), store.get(), cert.get(), chain) == 1,
            "cannot initialize certificate verifier");
        X509_VERIFY_PARAM_set_time(X509_STORE_CTX_get0_param(ctx.get()),
            static_cast<time_t>(nowNs / 1000000000));
        if (X509_verify_cert(ctx.get()) != 1)
            return false;
        P const nodeOUs(fabric.b(11));
        if (nodeOUs.n(1))
        {
            unsigned matches = 0;
            auto* subject = X509_get_subject_name(cert.get());
            for (unsigned field : {2, 3, 4, 5})
            {
                if (nodeOUs.b(field).empty())
                    continue;
                P const nodeOU(nodeOUs.b(field));
                bool matched = false;
                for (int index = -1; (index = X509_NAME_get_index_by_NID(
                    subject, NID_organizationalUnitName, index)) >= 0;)
                {
                    auto* data = X509_NAME_ENTRY_get_data(X509_NAME_get_entry(subject, index));
                    std::string ou(reinterpret_cast<char const*>(ASN1_STRING_get0_data(data)),
                        ASN1_STRING_length(data));
                    matched = matched || ou == nodeOU.b(2);
                }
                if (!matched)
                    continue;
                if (!nodeOU.b(1).empty())
                {
                    auto issuer = certificate(nodeOU.b(1));
                    auto* verifiedChain = X509_STORE_CTX_get0_chain(ctx.get());
                    bool found = false;
                    for (int index = 1; index < sk_X509_num(verifiedChain); ++index)
                        found = found || X509_cmp(issuer.get(), sk_X509_value(verifiedChain, index)) == 0;
                    if (!found)
                        return false;
                }
                ++matches;
            }
            if (matches != 1)
                return false;
        }
        std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key(
            X509_get_pubkey(cert.get()), EVP_PKEY_free);
        std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> digest(
            EVP_MD_CTX_new(), EVP_MD_CTX_free);
        check(key && digest, "signature verifier allocation failed");
        return canonicalSignature(key.get(), signature) &&
            EVP_DigestVerifyInit(digest.get(), nullptr, EVP_sha256(), nullptr, key.get()) == 1 &&
            EVP_DigestVerify(digest.get(),
                reinterpret_cast<unsigned char const*>(signature.data()), signature.size(),
                reinterpret_cast<unsigned char const*>(message.data()), message.size()) == 1;
    }
    return false;
}

void
endorsed(P const& state, P const& proof, std::string const& key,
    std::string const& value, std::uint64_t nowNs)
{
    auto const& identities = proof.all(4);
    auto const& signatures = proof.all(5);
    check(!identities.empty() && identities.size() <= 16 &&
        identities.size() == signatures.size(), "invalid Fabric endorsement count");
    P const info(state.b(3));
    P const applicationPolicy(info.b(3));
    check(applicationPolicy.b(2).empty(), "channel policy references not supported");
    P const envelope(applicationPolicy.b(1));
    check(envelope.n(1) == 0, "unsupported signature policy version");
    auto const& principals = envelope.all(3);
    check(principals.size() <= 32, "signature policy too large");
    std::set<std::string> uniqueIdentities;
    for (auto const& identity : identities)
        check(uniqueIdentities.insert(identityID(identity.bytes)).second,
            "duplicate Fabric identity");
    std::vector<std::uint32_t> eligible;
    for (auto const& principal : principals)
    {
        P const p(principal.bytes);
        check(p.n(1) == 0, "only MSP role principals supported");
        P const role(p.b(2));
        check(role.n(2) == 0, "only MSP member role supported");
        std::uint32_t mask = 0;
        for (std::size_t i = 0; i < identities.size(); ++i)
        {
            if (authenticate(state, identities[i].bytes, signatures[i].bytes,
                proof.b(1) + identities[i].bytes, nowNs, role.b(1)))
                mask |= std::uint32_t(1) << i;
        }
        eligible.push_back(mask);
    }
    using Masks = std::set<std::uint32_t>;
    unsigned budget = 4096;
    std::function<Masks(P const&, std::uint32_t, unsigned)> evaluate;
    evaluate = [&](P const& rule, std::uint32_t used, unsigned depth) -> Masks {
        check(budget-- > 0 && depth <= 16, "policy evaluation limit");
        if (!rule.all(1).empty())
        {
            check(rule.all(2).empty(), "invalid policy union");
            auto const index = rule.n(1);
            check(index < eligible.size(), "signature principal out of range");
            Masks out;
            for (unsigned i = 0; i < identities.size(); ++i)
            {
                auto const bit = std::uint32_t(1) << i;
                if ((eligible[index] & bit) && !(used & bit))
                    out.insert(used | bit);
            }
            return out;
        }
        check(!rule.b(2).empty(), "empty signature rule");
        P const nout(rule.b(2));
        auto const n = nout.n(1);
        check(n > 0 && n <= nout.all(2).size(), "invalid N-out-of policy");
        std::vector<Masks> states(n + 1);
        states[0].insert(used);
        for (auto const& child : nout.all(2))
        {
            for (auto count = n; count > 0; --count)
            {
                for (auto mask : states[count - 1])
                {
                    auto results = evaluate(P(child.bytes), mask, depth + 1);
                    states[count].insert(results.begin(), results.end());
                }
            }
        }
        return states[n];
    };
    check(!evaluate(P(envelope.b(2)), 0, 0).empty(), "Fabric endorsement policy failed");
    P const payload(proof.b(1));
    P const action(payload.b(2));
    P const expectedID(info.b(2));
    P const actualID(action.b(4));
    check(actualID.b(1) == expectedID.b(1) && actualID.b(2) == expectedID.b(2) &&
        actualID.b(3) == expectedID.b(3), "wrong Fabric chaincode");
    P const rwset(action.b(1));
    auto const& namespaces = rwset.all(2);
    check(proof.n(2) < namespaces.size(), "Fabric namespace index out of range");
    P const ns(namespaces[proof.n(2)].bytes);
    check(ns.b(1) == expectedID.b(2), "wrong Fabric write namespace");
    P const kv(ns.b(2));
    auto const& writes = kv.all(3);
    check(proof.n(3) < writes.size(), "Fabric write index out of range");
    P const write(writes[proof.n(3)].bytes);
    check(write.b(1) == key && write.n(2) == 0 && write.b(3) == value,
        "Fabric commitment path/value mismatch");
}

std::string
worldKey(std::string const& path)
{
    static char const digits[] = "0123456789abcdef";
    std::string out;
    for (unsigned char c : "s/k:ibc/" + path)
    {
        out.push_back(digits[c >> 4]);
        out.push_back(digits[c & 15]);
    }
    return out;
}

}  // namespace

std::uint64_t
FabricClient::latest(std::string const& state) const
{
    auto const v = body(state, "/ibc.lightclients.fabricmsp.v1.ClientState");
    return P(P(v.b(2)).b(1)).n(1);
}

std::uint64_t
FabricClient::timestamp(std::string const& consensus) const
{
    auto const v = body(consensus, "/ibc.lightclients.fabricmsp.v1.ConsensusState");
    check(v.n(1) > 0 && v.n(1) <= UINT64_MAX / 1000000000, "invalid Fabric time");
    return v.n(1) * 1000000000;
}

void
FabricClient::initialize(std::string const& state, std::string const& consensus) const
{
    auto const v = body(state, "/ibc.lightclients.fabricmsp.v1.ClientState");
    check(!v.b(1).empty() && latest(state) > 0 && !P(v.b(3)).b(1).empty(),
        "invalid Fabric checkpoint");
    check(!P(v.b(4)).all(1).empty(), "missing trusted MSPs");
    auto const seconds = P(P(v.b(2)).b(1)).n(2);
    check(timestamp(consensus) / 1000000000 == seconds, "checkpoint timestamp mismatch");
    check(timestamp(consensus) <= timeNs_ + 30000000000ULL, "checkpoint from future");
}

std::pair<std::string, std::string>
FabricClient::update(std::string const& state, std::string const& headerAny) const
{
    auto const stateBody = body(state, "/ibc.lightclients.fabricmsp.v1.ClientState");
    auto const header = body(headerAny, "/ibc.lightclients.fabricmsp.v1.Header");
    check(header.b(2).empty() && header.b(3).empty(), "MSP/policy rotation not supported");
    P const ch(header.b(1));
    P const sequence(ch.b(1));
    check(sequence.n(1) > latest(state), "non-increasing Fabric header");
    check(sequence.n(2) >= P(P(stateBody.b(2)).b(1)).n(2),
        "non-monotonic Fabric timestamp");
    check(sequence.n(2) <= UINT64_MAX / 1000000000 &&
        sequence.n(2) * 1000000000 <= timeNs_ + 30000000000ULL, "future Fabric header");
    endorsed(stateBody, P(ch.b(2)), "fabric-msp/sequence", ch.b(1), timeNs_);
    auto const updated = P::bytes(1, stateBody.b(1)) + P::bytes(2, header.b(1)) +
        P::bytes(3, stateBody.b(3)) + P::bytes(4, stateBody.b(4));
    return {any("/ibc.lightclients.fabricmsp.v1.ClientState", updated),
        any("/ibc.lightclients.fabricmsp.v1.ConsensusState", P::number(1, sequence.n(2)))};
}

void
FabricClient::membership(std::string const& state, std::uint64_t height,
    std::string const& proof, std::string const& path, std::string const& value) const
{
    check(height && height <= latest(state), "Fabric proof height not trusted");
    endorsed(body(state, "/ibc.lightclients.fabricmsp.v1.ClientState"),
        P(proof), worldKey(path), value, timeNs_);
}

void
FabricClient::nonMembership(std::string const& state, std::uint64_t height,
    std::string const& proof, std::string const& path) const
{
    membership(state, height, proof, path, std::string(1, '\0'));
}

}  // namespace xrpl::ibc
