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

class IBCStateBuilder;

/**
 * @brief Ledger Entry: IBCState
 *
 * Type: ltIBC_STATE (0x4942)
 * RPC Name: ibc_state
 *
 * Immutable wrapper around SLE providing type-safe field access.
 * Use IBCStateBuilder to construct new ledger entries.
 */
class IBCState : public LedgerEntryBase
{
public:
    static constexpr LedgerEntryType entryType = ltIBC_STATE;

    /**
     * @brief Construct a IBCState ledger entry wrapper from an existing SLE object.
     * @throws std::runtime_error if the ledger entry type doesn't match.
     */
    explicit IBCState(SLE::const_pointer sle)
        : LedgerEntryBase(std::move(sle))
    {
        // Verify ledger entry type
        if (sle_->getType() != entryType)
        {
            throw std::runtime_error("Invalid ledger entry type for IBCState");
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
     * @brief Get sfIBCPrefix (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_VL::type::value_type
    getIBCPrefix() const
    {
        return this->sle_->at(sfIBCPrefix);
    }

    /**
     * @brief Get sfIBCPath (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_VL::type::value_type
    getIBCPath() const
    {
        return this->sle_->at(sfIBCPath);
    }

    /**
     * @brief Get sfIBCValue (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_VL::type::value_type
    getIBCValue() const
    {
        return this->sle_->at(sfIBCValue);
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
 * @brief Builder for IBCState ledger entries.
 *
 * Provides a fluent interface for constructing ledger entries with method chaining.
 * Uses STObject internally for flexible ledger entry construction.
 * Inherits common field setters from LedgerEntryBuilderBase.
 */
class IBCStateBuilder : public LedgerEntryBuilderBase<IBCStateBuilder>
{
public:
    /**
     * @brief Construct a new IBCStateBuilder with required fields.
     * @param account The sfAccount field value.
     * @param ownerNode The sfOwnerNode field value.
     * @param iBCPrefix The sfIBCPrefix field value.
     * @param iBCPath The sfIBCPath field value.
     * @param iBCValue The sfIBCValue field value.
     * @param previousTxnID The sfPreviousTxnID field value.
     * @param previousTxnLgrSeq The sfPreviousTxnLgrSeq field value.
     */
    IBCStateBuilder(std::decay_t<typename SF_ACCOUNT::type::value_type> const& account,std::decay_t<typename SF_UINT64::type::value_type> const& ownerNode,std::decay_t<typename SF_VL::type::value_type> const& iBCPrefix,std::decay_t<typename SF_VL::type::value_type> const& iBCPath,std::decay_t<typename SF_VL::type::value_type> const& iBCValue,std::decay_t<typename SF_UINT256::type::value_type> const& previousTxnID,std::decay_t<typename SF_UINT32::type::value_type> const& previousTxnLgrSeq)
        : LedgerEntryBuilderBase<IBCStateBuilder>(ltIBC_STATE)
    {
        setAccount(account);
        setOwnerNode(ownerNode);
        setIBCPrefix(iBCPrefix);
        setIBCPath(iBCPath);
        setIBCValue(iBCValue);
        setPreviousTxnID(previousTxnID);
        setPreviousTxnLgrSeq(previousTxnLgrSeq);
    }

    /**
     * @brief Construct a IBCStateBuilder from an existing SLE object.
     * @param sle The existing ledger entry to copy from.
     * @throws std::runtime_error if the ledger entry type doesn't match.
     */
    IBCStateBuilder(SLE::const_pointer sle)
    {
        if (sle->at(sfLedgerEntryType) != ltIBC_STATE)
        {
            throw std::runtime_error("Invalid ledger entry type for IBCState");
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
    IBCStateBuilder&
    setAccount(std::decay_t<typename SF_ACCOUNT::type::value_type> const& value)
    {
        object_[sfAccount] = value;
        return *this;
    }

    /**
     * @brief Set sfOwnerNode (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    IBCStateBuilder&
    setOwnerNode(std::decay_t<typename SF_UINT64::type::value_type> const& value)
    {
        object_[sfOwnerNode] = value;
        return *this;
    }

    /**
     * @brief Set sfIBCPrefix (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    IBCStateBuilder&
    setIBCPrefix(std::decay_t<typename SF_VL::type::value_type> const& value)
    {
        object_[sfIBCPrefix] = value;
        return *this;
    }

    /**
     * @brief Set sfIBCPath (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    IBCStateBuilder&
    setIBCPath(std::decay_t<typename SF_VL::type::value_type> const& value)
    {
        object_[sfIBCPath] = value;
        return *this;
    }

    /**
     * @brief Set sfIBCValue (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    IBCStateBuilder&
    setIBCValue(std::decay_t<typename SF_VL::type::value_type> const& value)
    {
        object_[sfIBCValue] = value;
        return *this;
    }

    /**
     * @brief Set sfPreviousTxnID (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    IBCStateBuilder&
    setPreviousTxnID(std::decay_t<typename SF_UINT256::type::value_type> const& value)
    {
        object_[sfPreviousTxnID] = value;
        return *this;
    }

    /**
     * @brief Set sfPreviousTxnLgrSeq (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    IBCStateBuilder&
    setPreviousTxnLgrSeq(std::decay_t<typename SF_UINT32::type::value_type> const& value)
    {
        object_[sfPreviousTxnLgrSeq] = value;
        return *this;
    }

    /**
     * @brief Build and return the completed IBCState wrapper.
     * @param index The ledger entry index.
     * @return The constructed ledger entry wrapper.
     */
    IBCState
    build(uint256 const& index)
    {
        return IBCState{std::make_shared<SLE>(std::move(object_), index)};
    }
};

}  // namespace xrpl::ledger_entries
