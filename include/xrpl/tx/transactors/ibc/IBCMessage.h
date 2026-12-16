#pragma once

#include <xrpl/tx/Transactor.h>

namespace xrpl {

class IBCMessage : public Transactor
{
    unsigned stateChanges_ = 0;
    bool invalidState_ = false;

public:
    static constexpr auto kConsequencesFactory = ConsequencesFactoryType::Normal;
    explicit IBCMessage(ApplyContext& ctx) : Transactor(ctx)
    {
    }
    static NotTEC preflight(PreflightContext const& ctx);
    TER doApply() override;
    void visitInvariantEntry(bool, SLE::const_ref, SLE::const_ref) override;
    bool finalizeInvariants(STTx const&, TER, XRPAmount,
        ReadView const&, beast::Journal const&) override;
};

}  // namespace xrpl
