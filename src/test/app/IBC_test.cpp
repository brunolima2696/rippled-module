// Uses the legacy harness because transaction sandbox/signing integration is
// provided by jtx::Env; pure transport tests live under src/tests/libxrpl/tx.
#include <test/jtx/Account.h>
#include <test/jtx/Env.h>
#include <test/jtx/envconfig.h>
#include <test/jtx/amount.h>
#include <test/jtx/ter.h>

#include <xrpl/beast/unit_test/suite.h>
#include <xrpl/basics/strHex.h>
#include <xrpld/core/Config.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/Indexes.h>
#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/jss.h>
#include <xrpl/tx/ibc/Proto.h>
#include <xrpl/tx/ibc/State.h>

namespace xrpl::test {

class IBC_test : public beast::unit_test::Suite
{
    static json::Value
    transaction(jtx::Account const& account, std::string const& payload)
    {
        json::Value tx;
        tx[jss::TransactionType] = "IBCMessage";
        tx[jss::Account] = account.human();
        tx["IBCMessage"] = strHex(payload);
        return tx;
    }

    void
    run() override
    {
        using namespace jtx;
        using P = ibc::Proto;
        auto const features = testableAmendments();
        auto const config = [] {
            return envconfig([](std::unique_ptr<Config> cfg) {
                cfg->networkId = 777;
                return cfg;
            });
        };
        Account const issuer("ibc-issuer");
        auto const port = ibc::any("/detran.ibc.v1.BindPort",
            P::bytes(1, "emissao") + P::bytes(2, issuer.human()));

        testcase("Amendment gates native transactions");
        {
            Env env(*this, config(), features - featureDetranIBC);
            env(transaction(env.master, port), Ter(temDISABLED));
            BEAST_EXPECT(!env.current()->read(ibc::stateKey("ports/emissao")));
        }

        testcase("Port authority, reserve accounting and atomic rejection");
        Env env(*this, config(), features | featureDetranIBC);
        env.fund(XRP(5000), issuer);
        env.close();
        env(transaction(issuer, port), Ter(tecNO_PERMISSION));
        BEAST_EXPECT(!env.current()->read(ibc::stateKey("ports/emissao")));
        env(transaction(env.master, port));
        auto const entry = env.current()->read(ibc::stateKey("ports/emissao"));
        BEAST_EXPECT(entry && (*entry)[sfAccount] == env.master.id());
        if (entry)
            BEAST_EXPECT(strHex((*entry)[sfIBCValue]) == strHex(issuer.human()));
        std::uint32_t const ownerCount = (*env.current()->read(keylet::account(env.master.id())))[sfOwnerCount];
        env(transaction(env.master, port), Ter(tecNO_PERMISSION));
        BEAST_EXPECT((*env.current()->read(keylet::account(env.master.id())))[sfOwnerCount] == ownerCount);

        testcase("Immutable host configuration");
        std::string keys;
        for (int i = 0; i < 4; ++i)
        {
            Account const validator("ibc-validator-" + std::to_string(i));
            keys += P::bytes(1, std::string(
                reinterpret_cast<char const*>(validator.pk().data()), validator.pk().size()));
        }
        auto const parameters = keys + P::number(2, 4) + P::bytes(3, "detran-xrpl") + P::number(4, 777);
        auto const configure = ibc::any("/detran.ibc.v1.Configure", parameters);
        env(transaction(issuer, configure), Ter(tecNO_PERMISSION));
        env(transaction(env.master, configure));
        BEAST_EXPECT(static_cast<bool>(env.current()->read(ibc::stateKey("params"))));
        env(transaction(env.master, configure), Ter(tecNO_PERMISSION));
    }
};

BEAST_DEFINE_TESTSUITE(IBC, app, xrpl);
}  // namespace xrpl::test
