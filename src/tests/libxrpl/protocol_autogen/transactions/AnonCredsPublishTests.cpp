// Auto-generated unit tests for transaction AnonCredsPublish


#include <gtest/gtest.h>

#include <protocol_autogen/TestHelpers.h>

#include <xrpl/protocol/SecretKey.h>
#include <xrpl/protocol/Seed.h>
#include <xrpl/protocol/STTx.h>
#include <xrpl/protocol_autogen/transactions/AnonCredsPublish.h>
#include <xrpl/protocol_autogen/transactions/AccountSet.h>

#include <string>

namespace xrpl::transactions {

// 1 & 4) Set fields via builder setters, build, then read them back via
// wrapper getters. After build(), validate() should succeed.
TEST(TransactionsAnonCredsPublishTests, BuilderSettersRoundTrip)
{
    // Generate a deterministic keypair for signing
    auto const [publicKey, secretKey] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testAnonCredsPublish"));

    // Common transaction fields
    auto const accountValue = calcAccountID(publicKey);
    std::uint32_t const sequenceValue = 1;
    auto const feeValue = canonical_AMOUNT();

    // Transaction-specific field values
    auto const anonCredsKindValue = canonical_UINT8();
    auto const anonCredsIDValue = canonical_VL();
    auto const anonCredsDataValue = canonical_VL();
    auto const anonCredsVersionValue = canonical_UINT32();
    auto const anonCredsEmissionValue = canonical_VL();

    AnonCredsPublishBuilder builder{
        accountValue,
        anonCredsKindValue,
        anonCredsIDValue,
        sequenceValue,
        feeValue
    };

    // Set optional fields
    builder.setAnonCredsData(anonCredsDataValue);
    builder.setAnonCredsVersion(anonCredsVersionValue);
    builder.setAnonCredsEmission(anonCredsEmissionValue);

    auto tx = builder.build(publicKey, secretKey);

    std::string reason;
    EXPECT_TRUE(tx.validate(reason)) << reason;

    // Verify signing was applied
    EXPECT_FALSE(tx.getSigningPubKey().empty());
    EXPECT_TRUE(tx.hasTxnSignature());

    // Verify common fields
    EXPECT_EQ(tx.getAccount(), accountValue);
    EXPECT_EQ(tx.getSequence(), sequenceValue);
    EXPECT_EQ(tx.getFee(), feeValue);

    // Verify required fields
    {
        auto const& expected = anonCredsKindValue;
        auto const actual = tx.getAnonCredsKind();
        expectEqualField(expected, actual, "sfAnonCredsKind");
    }

    {
        auto const& expected = anonCredsIDValue;
        auto const actual = tx.getAnonCredsID();
        expectEqualField(expected, actual, "sfAnonCredsID");
    }

    // Verify optional fields
    {
        auto const& expected = anonCredsDataValue;
        auto const actualOpt = tx.getAnonCredsData();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfAnonCredsData should be present";
        expectEqualField(expected, *actualOpt, "sfAnonCredsData");
        EXPECT_TRUE(tx.hasAnonCredsData());
    }

    {
        auto const& expected = anonCredsVersionValue;
        auto const actualOpt = tx.getAnonCredsVersion();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfAnonCredsVersion should be present";
        expectEqualField(expected, *actualOpt, "sfAnonCredsVersion");
        EXPECT_TRUE(tx.hasAnonCredsVersion());
    }

    {
        auto const& expected = anonCredsEmissionValue;
        auto const actualOpt = tx.getAnonCredsEmission();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfAnonCredsEmission should be present";
        expectEqualField(expected, *actualOpt, "sfAnonCredsEmission");
        EXPECT_TRUE(tx.hasAnonCredsEmission());
    }

}

// 2 & 4) Start from an STTx, construct a builder from it, build a new wrapper,
// and verify all fields match.
TEST(TransactionsAnonCredsPublishTests, BuilderFromStTxRoundTrip)
{
    // Generate a deterministic keypair for signing
    auto const [publicKey, secretKey] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testAnonCredsPublishFromTx"));

    // Common transaction fields
    auto const accountValue = calcAccountID(publicKey);
    std::uint32_t const sequenceValue = 2;
    auto const feeValue = canonical_AMOUNT();

    // Transaction-specific field values
    auto const anonCredsKindValue = canonical_UINT8();
    auto const anonCredsIDValue = canonical_VL();
    auto const anonCredsDataValue = canonical_VL();
    auto const anonCredsVersionValue = canonical_UINT32();
    auto const anonCredsEmissionValue = canonical_VL();

    // Build an initial transaction
    AnonCredsPublishBuilder initialBuilder{
        accountValue,
        anonCredsKindValue,
        anonCredsIDValue,
        sequenceValue,
        feeValue
    };

    initialBuilder.setAnonCredsData(anonCredsDataValue);
    initialBuilder.setAnonCredsVersion(anonCredsVersionValue);
    initialBuilder.setAnonCredsEmission(anonCredsEmissionValue);

    auto initialTx = initialBuilder.build(publicKey, secretKey);

    // Create builder from existing STTx
    AnonCredsPublishBuilder builderFromTx{initialTx.getSTTx()};

    auto rebuiltTx = builderFromTx.build(publicKey, secretKey);

    std::string reason;
    EXPECT_TRUE(rebuiltTx.validate(reason)) << reason;

    // Verify common fields
    EXPECT_EQ(rebuiltTx.getAccount(), accountValue);
    EXPECT_EQ(rebuiltTx.getSequence(), sequenceValue);
    EXPECT_EQ(rebuiltTx.getFee(), feeValue);

    // Verify required fields
    {
        auto const& expected = anonCredsKindValue;
        auto const actual = rebuiltTx.getAnonCredsKind();
        expectEqualField(expected, actual, "sfAnonCredsKind");
    }

    {
        auto const& expected = anonCredsIDValue;
        auto const actual = rebuiltTx.getAnonCredsID();
        expectEqualField(expected, actual, "sfAnonCredsID");
    }

    // Verify optional fields
    {
        auto const& expected = anonCredsDataValue;
        auto const actualOpt = rebuiltTx.getAnonCredsData();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfAnonCredsData should be present";
        expectEqualField(expected, *actualOpt, "sfAnonCredsData");
    }

    {
        auto const& expected = anonCredsVersionValue;
        auto const actualOpt = rebuiltTx.getAnonCredsVersion();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfAnonCredsVersion should be present";
        expectEqualField(expected, *actualOpt, "sfAnonCredsVersion");
    }

    {
        auto const& expected = anonCredsEmissionValue;
        auto const actualOpt = rebuiltTx.getAnonCredsEmission();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfAnonCredsEmission should be present";
        expectEqualField(expected, *actualOpt, "sfAnonCredsEmission");
    }

}

// 3) Verify wrapper throws when constructed from wrong transaction type.
TEST(TransactionsAnonCredsPublishTests, WrapperThrowsOnWrongTxType)
{
    // Build a valid transaction of a different type
    auto const [pk, sk] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testWrongType"));
    auto const account = calcAccountID(pk);

    AccountSetBuilder wrongBuilder{account, 1, canonical_AMOUNT()};
    auto wrongTx = wrongBuilder.build(pk, sk);

    EXPECT_THROW(AnonCredsPublish{wrongTx.getSTTx()}, std::runtime_error);
}

// 4) Verify builder throws when constructed from wrong transaction type.
TEST(TransactionsAnonCredsPublishTests, BuilderThrowsOnWrongTxType)
{
    // Build a valid transaction of a different type
    auto const [pk, sk] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testWrongTypeBuilder"));
    auto const account = calcAccountID(pk);

    AccountSetBuilder wrongBuilder{account, 1, canonical_AMOUNT()};
    auto wrongTx = wrongBuilder.build(pk, sk);

    EXPECT_THROW(AnonCredsPublishBuilder{wrongTx.getSTTx()}, std::runtime_error);
}

// 5) Build with only required fields and verify optional fields return nullopt.
TEST(TransactionsAnonCredsPublishTests, OptionalFieldsReturnNullopt)
{
    // Generate a deterministic keypair for signing
    auto const [publicKey, secretKey] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testAnonCredsPublishNullopt"));

    // Common transaction fields
    auto const accountValue = calcAccountID(publicKey);
    std::uint32_t const sequenceValue = 3;
    auto const feeValue = canonical_AMOUNT();

    // Transaction-specific required field values
    auto const anonCredsKindValue = canonical_UINT8();
    auto const anonCredsIDValue = canonical_VL();

    AnonCredsPublishBuilder builder{
        accountValue,
        anonCredsKindValue,
        anonCredsIDValue,
        sequenceValue,
        feeValue
    };

    // Do NOT set optional fields

    auto tx = builder.build(publicKey, secretKey);

    // Verify optional fields are not present
    EXPECT_FALSE(tx.hasAnonCredsData());
    EXPECT_FALSE(tx.getAnonCredsData().has_value());
    EXPECT_FALSE(tx.hasAnonCredsVersion());
    EXPECT_FALSE(tx.getAnonCredsVersion().has_value());
    EXPECT_FALSE(tx.hasAnonCredsEmission());
    EXPECT_FALSE(tx.getAnonCredsEmission().has_value());
}

}
