#include <test/jtx/Account.h>
#include <test/jtx/Env.h>
#include <test/jtx/amount.h>
#include <test/jtx/flags.h>
#include <test/jtx/regkey.h>
#include <test/jtx/sig.h>
#include <test/jtx/ter.h>

#include <xrpl/basics/strHex.h>
#include <xrpl/beast/unit_test/suite.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/TxFlags.h>
#include <xrpl/tx/anoncreds/Registry.h>

namespace xrpl::test {

class AnonCreds_test : public beast::unit_test::Suite
{
    using Kind = anoncreds::Kind;

    static json::Value
    publish(jtx::Account const& account, Kind kind, std::string const& id,
        std::string const& data = {}, std::uint32_t version = 0)
    {
        json::Value tx;
        tx["TransactionType"] = "AnonCredsPublish";
        tx["Account"] = account.human();
        tx["AnonCredsKind"] = static_cast<unsigned>(kind);
        tx["AnonCredsID"] = strHex(id);
        if (!data.empty())
            tx["AnonCredsData"] = strHex(data);
        if (version)
            tx["AnonCredsVersion"] = version;
        return tx;
    }

    void
    run() override
    {
        using namespace jtx;
        using anoncreds::recordKey;
        Account const issuer("anoncreds-issuer"), adminKey("anoncreds-admin-key");
        auto const schema = publish(issuer, Kind::Schema, "cnh",
            R"({"id":"cnh","name":"CNH","version":"1.0","attrNames":["validade"]})");
        auto const credDef = publish(issuer, Kind::CredentialDefinition, "cnh-cl",
            R"({"id":"cnh-cl","schemaId":"cnh","type":"CL","tag":"detran","value":{"primary":{}}})");
        auto const revDef = publish(issuer, Kind::RevocationDefinition, "cnh-rev",
            R"({"id":"cnh-rev","credDefId":"cnh-cl","revocDefType":"CL_ACCUM","tag":"detran","value":{"maxCredNum":10,"tailsHash":"hash","tailsLocation":"hash","publicKeys":{}}})");
        auto const status = [&](std::uint32_t version, std::string const& data) {
            return publish(issuer, Kind::RevocationStatus, "cnh-rev", data, version);
        };

        testcase("Amendment gates publication");
        {
            Env env(*this, testableAmendments() - featureDetranAnonCreds);
            env.fund(XRP(500), issuer);
            env(schema, Ter(temDISABLED));
        }

        testcase("Authorized publication and immutable definitions");
        Env env(*this, testableAmendments() | featureDetranAnonCreds);
        env.fund(XRP(500), issuer);
        env(schema, Ter(tecNO_PERMISSION));
        env(publish(issuer, Kind::AuthorizeIssuer, issuer.human()), Ter(tecNO_PERMISSION));
        env(publish(env.master, Kind::AuthorizeIssuer, issuer.human()), Ter(tecNO_PERMISSION));
        env(regkey(env.master, adminKey));
        env(fset(env.master, asfDisableMaster), Sig(env.master));
        env(publish(env.master, Kind::AuthorizeIssuer, issuer.human()), Sig(adminKey));
        env(credDef, Ter(tecNO_ENTRY));
        env(schema);
        env(schema, Ter(tecDUPLICATE));
        env(credDef);
        env(revDef);

        testcase("Ordered revocation history, rollback protection and issuer removal");
        env(status(2, R"({"accumulator":"b","revoked":[1]})"), Ter(tecNO_PERMISSION));
        env(status(1, R"({"accumulator":"a","revoked":[]})"));
        env(status(2, R"({"accumulator":"b","revoked":[1]})"));
        env(status(3, R"({"accumulator":"c","revoked":[2]})"), Ter(tecNO_PERMISSION));
        env.close();
        auto const ledger = env.closed();
        auto const first = ledger->read(recordKey(issuer.id(), Kind::RevocationStatus, "cnh-rev", 1));
        auto const latest = ledger->read(recordKey(issuer.id(), Kind::RevocationDefinition, "cnh-rev"));
        BEAST_EXPECT(first && latest);
        if (latest)
            BEAST_EXPECT((*latest)[~sfAnonCredsLatest].value_or(0) == 2);
        env(publish(env.master, Kind::DisableIssuer, issuer.human()), Sig(adminKey));
        env(status(3, R"({"accumulator":"c","revoked":[1,2]})"), Ter(tecNO_PERMISSION));
    }
};

BEAST_DEFINE_TESTSUITE(AnonCreds, app, xrpl);
}  // namespace xrpl::test
