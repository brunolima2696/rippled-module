#pragma once

#include <xrpl/tx/Transactor.h>

namespace xrpl {

class AnonCredsPublish : public Transactor
{
public:
    static constexpr auto kConsequencesFactory = ConsequencesFactoryType::Normal;
    explicit AnonCredsPublish(ApplyContext& ctx) : Transactor(ctx)
    {
    }

    static NotTEC
    preflight(PreflightContext const& ctx);

    TER
    doApply() override;

    void
    visitInvariantEntry(bool, SLE::const_ref, SLE::const_ref) override;

    bool
    finalizeInvariants(STTx const&, TER, XRPAmount, ReadView const&, beast::Journal const&) override;

private:
    unsigned writes_ = 0;
    bool invalid_ = false;
};

}  // namespace xrpl
