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

class AnonCredsPublishBuilder;

/**
 * @brief Transaction: AnonCredsPublish
 *
 * Type: ttANON_CREDS_PUBLISH (11001)
 * Delegable: Delegation::NotDelegable
 * Amendment: featureDetranAnonCreds
 * Privileges: Privilege::NoPriv
 *
 * Immutable wrapper around STTx providing type-safe field access.
 * Use AnonCredsPublishBuilder to construct new transactions.
 */
class AnonCredsPublish : public TransactionBase
{
public:
    static constexpr xrpl::TxType txType = ttANON_CREDS_PUBLISH;

    /**
     * @brief Construct a AnonCredsPublish transaction wrapper from an existing STTx object.
     * @throws std::runtime_error if the transaction type doesn't match.
     */
    explicit AnonCredsPublish(std::shared_ptr<STTx const> tx)
        : TransactionBase(std::move(tx))
    {
        // Verify transaction type
        if (tx_->getTxnType() != txType)
        {
            throw std::runtime_error("Invalid transaction type for AnonCredsPublish");
        }
    }

    // Transaction-specific field getters

    /**
     * @brief Get sfAnonCredsKind (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT8::type::value_type
    getAnonCredsKind() const
    {
        return this->tx_->at(sfAnonCredsKind);
    }

    /**
     * @brief Get sfAnonCredsID (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_VL::type::value_type
    getAnonCredsID() const
    {
        return this->tx_->at(sfAnonCredsID);
    }

    /**
     * @brief Get sfAnonCredsData (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_VL::type::value_type>
    getAnonCredsData() const
    {
        if (hasAnonCredsData())
        {
            return this->tx_->at(sfAnonCredsData);
        }
        return std::nullopt;
    }

    /**
     * @brief Check if sfAnonCredsData is present.
     * @return True if the field is present, false otherwise.
     */
    [[nodiscard]]
    bool
    hasAnonCredsData() const
    {
        return this->tx_->isFieldPresent(sfAnonCredsData);
    }

    /**
     * @brief Get sfAnonCredsVersion (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_UINT32::type::value_type>
    getAnonCredsVersion() const
    {
        if (hasAnonCredsVersion())
        {
            return this->tx_->at(sfAnonCredsVersion);
        }
        return std::nullopt;
    }

    /**
     * @brief Check if sfAnonCredsVersion is present.
     * @return True if the field is present, false otherwise.
     */
    [[nodiscard]]
    bool
    hasAnonCredsVersion() const
    {
        return this->tx_->isFieldPresent(sfAnonCredsVersion);
    }

    /**
     * @brief Get sfAnonCredsEmission (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_VL::type::value_type>
    getAnonCredsEmission() const
    {
        if (hasAnonCredsEmission())
        {
            return this->tx_->at(sfAnonCredsEmission);
        }
        return std::nullopt;
    }

    /**
     * @brief Check if sfAnonCredsEmission is present.
     * @return True if the field is present, false otherwise.
     */
    [[nodiscard]]
    bool
    hasAnonCredsEmission() const
    {
        return this->tx_->isFieldPresent(sfAnonCredsEmission);
    }
};

/**
 * @brief Builder for AnonCredsPublish transactions.
 *
 * Provides a fluent interface for constructing transactions with method chaining.
 * Uses STObject internally for flexible transaction construction.
 * Inherits common field setters from TransactionBuilderBase.
 */
class AnonCredsPublishBuilder : public TransactionBuilderBase<AnonCredsPublishBuilder>
{
public:
    /**
     * @brief Construct a new AnonCredsPublishBuilder with required fields.
     * @param account The account initiating the transaction.
     * @param anonCredsKind The sfAnonCredsKind field value.
     * @param anonCredsID The sfAnonCredsID field value.
     * @param sequence Optional sequence number for the transaction.
     * @param fee Optional fee for the transaction.
     */
    AnonCredsPublishBuilder(SF_ACCOUNT::type::value_type account,
                     std::decay_t<typename SF_UINT8::type::value_type> const& anonCredsKind,                     std::decay_t<typename SF_VL::type::value_type> const& anonCredsID,                    std::optional<SF_UINT32::type::value_type> sequence = std::nullopt,
                    std::optional<SF_AMOUNT::type::value_type> fee = std::nullopt
)
        : TransactionBuilderBase<AnonCredsPublishBuilder>(ttANON_CREDS_PUBLISH, account, sequence, fee)
    {
        setAnonCredsKind(anonCredsKind);
        setAnonCredsID(anonCredsID);
    }

    /**
     * @brief Construct a AnonCredsPublishBuilder from an existing STTx object.
     * @param tx The existing transaction to copy from.
     * @throws std::runtime_error if the transaction type doesn't match.
     */
    AnonCredsPublishBuilder(std::shared_ptr<STTx const> tx)
    {
        if (tx->getTxnType() != ttANON_CREDS_PUBLISH)
        {
            throw std::runtime_error("Invalid transaction type for AnonCredsPublishBuilder");
        }
        object_ = *tx;
    }

    /**
     * @brief Transaction-specific field setters
     */

    /**
     * @brief Set sfAnonCredsKind (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsPublishBuilder&
    setAnonCredsKind(std::decay_t<typename SF_UINT8::type::value_type> const& value)
    {
        object_[sfAnonCredsKind] = value;
        return *this;
    }

    /**
     * @brief Set sfAnonCredsID (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsPublishBuilder&
    setAnonCredsID(std::decay_t<typename SF_VL::type::value_type> const& value)
    {
        object_[sfAnonCredsID] = value;
        return *this;
    }

    /**
     * @brief Set sfAnonCredsData (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsPublishBuilder&
    setAnonCredsData(std::decay_t<typename SF_VL::type::value_type> const& value)
    {
        object_[sfAnonCredsData] = value;
        return *this;
    }

    /**
     * @brief Set sfAnonCredsVersion (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsPublishBuilder&
    setAnonCredsVersion(std::decay_t<typename SF_UINT32::type::value_type> const& value)
    {
        object_[sfAnonCredsVersion] = value;
        return *this;
    }

    /**
     * @brief Set sfAnonCredsEmission (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsPublishBuilder&
    setAnonCredsEmission(std::decay_t<typename SF_VL::type::value_type> const& value)
    {
        object_[sfAnonCredsEmission] = value;
        return *this;
    }

    /**
     * @brief Build and return the AnonCredsPublish wrapper.
     * @param publicKey The public key for signing.
     * @param secretKey The secret key for signing.
     * @return The constructed transaction wrapper.
     */
    AnonCredsPublish
    build(PublicKey const& publicKey, SecretKey const& secretKey)
    {
        sign(publicKey, secretKey);
        return AnonCredsPublish{std::make_shared<STTx>(std::move(object_))};
    }
};

}  // namespace xrpl::transactions
