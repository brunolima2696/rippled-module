// This file is auto-generated. Do not edit.
#pragma once

#include <xrpl/protocol/STTx.h>
#include <xrpl/protocol/STParsedJSON.h>
#include <xrpl/protocol/jss.h>
#include <xrpl/protocol_autogen/TransactionBase.h>
#include <xrpl/protocol_autogen/TransactionBuilderBase.h>
#include <xrpl/json/json_value.h>

#include <stdexcept>
#include <optional>

namespace xrpl::transactions {

class IBCMessageBuilder;

/**
 * @brief Transaction: IBCMessage
 *
 * Type: ttIBC_MESSAGE (11000)
 * Delegable: Delegation::NotDelegable
 * Amendment: featureDetranIBC
 * Privileges: Privilege::NoPriv
 *
 * Immutable wrapper around STTx providing type-safe field access.
 * Use IBCMessageBuilder to construct new transactions.
 */
class IBCMessage : public TransactionBase
{
public:
    static constexpr xrpl::TxType txType = ttIBC_MESSAGE;

    /**
     * @brief Construct a IBCMessage transaction wrapper from an existing STTx object.
     * @throws std::runtime_error if the transaction type doesn't match.
     */
    explicit IBCMessage(std::shared_ptr<STTx const> tx)
        : TransactionBase(std::move(tx))
    {
        // Verify transaction type
        if (tx_->getTxnType() != txType)
        {
            throw std::runtime_error("Invalid transaction type for IBCMessage");
        }
    }

    // Transaction-specific field getters

    /**
     * @brief Get sfIBCMessage (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_VL::type::value_type
    getIBCMessage() const
    {
        return this->tx_->at(sfIBCMessage);
    }
};

/**
 * @brief Builder for IBCMessage transactions.
 *
 * Provides a fluent interface for constructing transactions with method chaining.
 * Uses STObject internally for flexible transaction construction.
 * Inherits common field setters from TransactionBuilderBase.
 */
class IBCMessageBuilder : public TransactionBuilderBase<IBCMessageBuilder>
{
public:
    /**
     * @brief Construct a new IBCMessageBuilder with required fields.
     * @param account The account initiating the transaction.
     * @param iBCMessage The sfIBCMessage field value.
     * @param sequence Optional sequence number for the transaction.
     * @param fee Optional fee for the transaction.
     */
    IBCMessageBuilder(SF_ACCOUNT::type::value_type account,
                     std::decay_t<typename SF_VL::type::value_type> const& iBCMessage,                    std::optional<SF_UINT32::type::value_type> sequence = std::nullopt,
                    std::optional<SF_AMOUNT::type::value_type> fee = std::nullopt
)
        : TransactionBuilderBase<IBCMessageBuilder>(ttIBC_MESSAGE, account, sequence, fee)
    {
        setIBCMessage(iBCMessage);
    }

    /**
     * @brief Construct a IBCMessageBuilder from an existing STTx object.
     * @param tx The existing transaction to copy from.
     * @throws std::runtime_error if the transaction type doesn't match.
     */
    IBCMessageBuilder(std::shared_ptr<STTx const> tx)
    {
        if (tx->getTxnType() != ttIBC_MESSAGE)
        {
            throw std::runtime_error("Invalid transaction type for IBCMessageBuilder");
        }
        object_ = *tx;
    }

    /**
     * @brief Transaction-specific field setters
     */

    /**
     * @brief Set sfIBCMessage (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    IBCMessageBuilder&
    setIBCMessage(std::decay_t<typename SF_VL::type::value_type> const& value)
    {
        object_[sfIBCMessage] = value;
        return *this;
    }

    /**
     * @brief Build and return the IBCMessage wrapper.
     * @param publicKey The public key for signing.
     * @param secretKey The secret key for signing.
     * @return The constructed transaction wrapper.
     */
    IBCMessage
    build(PublicKey const& publicKey, SecretKey const& secretKey)
    {
        sign(publicKey, secretKey);
        return IBCMessage{std::make_shared<STTx>(std::move(object_))};
    }
};

}  // namespace xrpl::transactions
