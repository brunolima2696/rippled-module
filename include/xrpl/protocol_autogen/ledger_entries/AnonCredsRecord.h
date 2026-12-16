// This file is auto-generated. Do not edit.
#pragma once

#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/STParsedJSON.h>
#include <xrpl/protocol/jss.h>
#include <xrpl/protocol_autogen/LedgerEntryBase.h>
#include <xrpl/protocol_autogen/LedgerEntryBuilderBase.h>
#include <xrpl/json/json_value.h>

#include <stdexcept>
#include <optional>

namespace xrpl::ledger_entries {

class AnonCredsRecordBuilder;

/**
 * @brief Ledger Entry: AnonCredsRecord
 *
 * Type: ltANON_CREDS_RECORD (0x4143)
 * RPC Name: anoncreds_record
 *
 * Immutable wrapper around SLE providing type-safe field access.
 * Use AnonCredsRecordBuilder to construct new ledger entries.
 */
class AnonCredsRecord : public LedgerEntryBase
{
public:
    static constexpr LedgerEntryType entryType = ltANON_CREDS_RECORD;

    /**
     * @brief Construct a AnonCredsRecord ledger entry wrapper from an existing SLE object.
     * @throws std::runtime_error if the ledger entry type doesn't match.
     */
    explicit AnonCredsRecord(SLE::const_pointer sle)
        : LedgerEntryBase(std::move(sle))
    {
        // Verify ledger entry type
        if (sle_->getType() != entryType)
        {
            throw std::runtime_error("Invalid ledger entry type for AnonCredsRecord");
        }
    }

    // Ledger entry-specific field getters

    /**
     * @brief Get sfAccount (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_ACCOUNT::type::value_type
    getAccount() const
    {
        return this->sle_->at(sfAccount);
    }

    /**
     * @brief Get sfOwnerNode (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT64::type::value_type
    getOwnerNode() const
    {
        return this->sle_->at(sfOwnerNode);
    }

    /**
     * @brief Get sfAnonCredsKind (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT8::type::value_type
    getAnonCredsKind() const
    {
        return this->sle_->at(sfAnonCredsKind);
    }

    /**
     * @brief Get sfAnonCredsID (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_VL::type::value_type
    getAnonCredsID() const
    {
        return this->sle_->at(sfAnonCredsID);
    }

    /**
     * @brief Get sfAnonCredsData (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_VL::type::value_type
    getAnonCredsData() const
    {
        return this->sle_->at(sfAnonCredsData);
    }

    /**
     * @brief Get sfAnonCredsVersion (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT32::type::value_type
    getAnonCredsVersion() const
    {
        return this->sle_->at(sfAnonCredsVersion);
    }

    /**
     * @brief Get sfAnonCredsLatest (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_UINT32::type::value_type>
    getAnonCredsLatest() const
    {
        if (hasAnonCredsLatest())
            return this->sle_->at(sfAnonCredsLatest);
        return std::nullopt;
    }

    /**
     * @brief Check if sfAnonCredsLatest is present.
     * @return True if the field is present, false otherwise.
     */
    [[nodiscard]]
    bool
    hasAnonCredsLatest() const
    {
        return this->sle_->isFieldPresent(sfAnonCredsLatest);
    }

    /**
     * @brief Get sfCloseTime (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT32::type::value_type
    getCloseTime() const
    {
        return this->sle_->at(sfCloseTime);
    }

    /**
     * @brief Get sfPreviousTxnID (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT256::type::value_type
    getPreviousTxnID() const
    {
        return this->sle_->at(sfPreviousTxnID);
    }

    /**
     * @brief Get sfPreviousTxnLgrSeq (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT32::type::value_type
    getPreviousTxnLgrSeq() const
    {
        return this->sle_->at(sfPreviousTxnLgrSeq);
    }
};

/**
 * @brief Builder for AnonCredsRecord ledger entries.
 *
 * Provides a fluent interface for constructing ledger entries with method chaining.
 * Uses STObject internally for flexible ledger entry construction.
 * Inherits common field setters from LedgerEntryBuilderBase.
 */
class AnonCredsRecordBuilder : public LedgerEntryBuilderBase<AnonCredsRecordBuilder>
{
public:
    /**
     * @brief Construct a new AnonCredsRecordBuilder with required fields.
     * @param account The sfAccount field value.
     * @param ownerNode The sfOwnerNode field value.
     * @param anonCredsKind The sfAnonCredsKind field value.
     * @param anonCredsID The sfAnonCredsID field value.
     * @param anonCredsData The sfAnonCredsData field value.
     * @param anonCredsVersion The sfAnonCredsVersion field value.
     * @param closeTime The sfCloseTime field value.
     * @param previousTxnID The sfPreviousTxnID field value.
     * @param previousTxnLgrSeq The sfPreviousTxnLgrSeq field value.
     */
    AnonCredsRecordBuilder(std::decay_t<typename SF_ACCOUNT::type::value_type> const& account,std::decay_t<typename SF_UINT64::type::value_type> const& ownerNode,std::decay_t<typename SF_UINT8::type::value_type> const& anonCredsKind,std::decay_t<typename SF_VL::type::value_type> const& anonCredsID,std::decay_t<typename SF_VL::type::value_type> const& anonCredsData,std::decay_t<typename SF_UINT32::type::value_type> const& anonCredsVersion,std::decay_t<typename SF_UINT32::type::value_type> const& closeTime,std::decay_t<typename SF_UINT256::type::value_type> const& previousTxnID,std::decay_t<typename SF_UINT32::type::value_type> const& previousTxnLgrSeq)
        : LedgerEntryBuilderBase<AnonCredsRecordBuilder>(ltANON_CREDS_RECORD)
    {
        setAccount(account);
        setOwnerNode(ownerNode);
        setAnonCredsKind(anonCredsKind);
        setAnonCredsID(anonCredsID);
        setAnonCredsData(anonCredsData);
        setAnonCredsVersion(anonCredsVersion);
        setCloseTime(closeTime);
        setPreviousTxnID(previousTxnID);
        setPreviousTxnLgrSeq(previousTxnLgrSeq);
    }

    /**
     * @brief Construct a AnonCredsRecordBuilder from an existing SLE object.
     * @param sle The existing ledger entry to copy from.
     * @throws std::runtime_error if the ledger entry type doesn't match.
     */
    AnonCredsRecordBuilder(SLE::const_pointer sle)
    {
        if (sle->at(sfLedgerEntryType) != ltANON_CREDS_RECORD)
        {
            throw std::runtime_error("Invalid ledger entry type for AnonCredsRecord");
        }
        object_ = *sle;
    }

    /**
     * @brief Ledger entry-specific field setters
     */

    /**
     * @brief Set sfAccount (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setAccount(std::decay_t<typename SF_ACCOUNT::type::value_type> const& value)
    {
        object_[sfAccount] = value;
        return *this;
    }

    /**
     * @brief Set sfOwnerNode (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setOwnerNode(std::decay_t<typename SF_UINT64::type::value_type> const& value)
    {
        object_[sfOwnerNode] = value;
        return *this;
    }

    /**
     * @brief Set sfAnonCredsKind (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setAnonCredsKind(std::decay_t<typename SF_UINT8::type::value_type> const& value)
    {
        object_[sfAnonCredsKind] = value;
        return *this;
    }

    /**
     * @brief Set sfAnonCredsID (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setAnonCredsID(std::decay_t<typename SF_VL::type::value_type> const& value)
    {
        object_[sfAnonCredsID] = value;
        return *this;
    }

    /**
     * @brief Set sfAnonCredsData (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setAnonCredsData(std::decay_t<typename SF_VL::type::value_type> const& value)
    {
        object_[sfAnonCredsData] = value;
        return *this;
    }

    /**
     * @brief Set sfAnonCredsVersion (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setAnonCredsVersion(std::decay_t<typename SF_UINT32::type::value_type> const& value)
    {
        object_[sfAnonCredsVersion] = value;
        return *this;
    }

    /**
     * @brief Set sfAnonCredsLatest (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setAnonCredsLatest(std::decay_t<typename SF_UINT32::type::value_type> const& value)
    {
        object_[sfAnonCredsLatest] = value;
        return *this;
    }

    /**
     * @brief Set sfCloseTime (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setCloseTime(std::decay_t<typename SF_UINT32::type::value_type> const& value)
    {
        object_[sfCloseTime] = value;
        return *this;
    }

    /**
     * @brief Set sfPreviousTxnID (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setPreviousTxnID(std::decay_t<typename SF_UINT256::type::value_type> const& value)
    {
        object_[sfPreviousTxnID] = value;
        return *this;
    }

    /**
     * @brief Set sfPreviousTxnLgrSeq (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    AnonCredsRecordBuilder&
    setPreviousTxnLgrSeq(std::decay_t<typename SF_UINT32::type::value_type> const& value)
    {
        object_[sfPreviousTxnLgrSeq] = value;
        return *this;
    }

    /**
     * @brief Build and return the completed AnonCredsRecord wrapper.
     * @param index The ledger entry index.
     * @return The constructed ledger entry wrapper.
     */
    AnonCredsRecord
    build(uint256 const& index)
    {
        return AnonCredsRecord{std::make_shared<SLE>(std::move(object_), index)};
    }
};

}  // namespace xrpl::ledger_entries
