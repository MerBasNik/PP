#include "src/Actors/Apu.h"
#include "src/Actors/Customer.h"
#include "src/Bank/Bank.h"
#include <gtest/gtest.h>
#include <thread>

class CustomerTest : public ::testing::Test
{
protected:
	void SetUp() override
	{
		m_customer.SetApu(&m_apu);
		m_customer.GetWallet().Add(700);
	}

	Bank m_bank{ 700 };
	Customer m_customer{ "Marge", 500 };
	Apu m_apu{ 200 };
};

TEST_F(CustomerTest, HasName)
{
	EXPECT_EQ(m_customer.GetName(), "Marge");
}

TEST_F(CustomerTest, BuyMovesCashToSeller)
{
	m_customer.DoAction(m_bank);
	EXPECT_EQ(m_customer.GetCash(), 200);
	EXPECT_EQ(m_apu.GetCash(), 500);
}

TEST_F(CustomerTest, BuyDoesNotUseBank)
{
	const auto operationsBefore = m_bank.GetOperationsCount();
	m_customer.DoAction(m_bank);
	EXPECT_EQ(m_bank.GetOperationsCount(), operationsBefore);
	EXPECT_EQ(m_bank.GetCash(), 700);
}

TEST_F(CustomerTest, NotEnoughCashSkipsTurn)
{
	m_customer.DoAction(m_bank);
	EXPECT_NO_THROW(m_customer.DoAction(m_bank));
	EXPECT_EQ(m_customer.GetCash(), 200);
	EXPECT_EQ(m_apu.GetCash(), 500);
}

TEST_F(CustomerTest, WithoutSellerDoesNothing)
{
	Customer customer("Bart", 100);
	customer.GetWallet().Add(700);
	EXPECT_NO_THROW(customer.DoAction(m_bank));
	EXPECT_EQ(customer.GetCash(), 700);
}

TEST(CustomerParallelTest, BuysWhileAnotherThreadAddsCash)
{
	constexpr int ITERATIONS = 100'000;

	Bank bank(0);
	Apu apu(200);
	Customer customer("Bart", 1);
	customer.SetApu(&apu);
	{
		std::jthread giver([&customer] {
			for (int i = 0; i < ITERATIONS; ++i)
			{
				customer.GetWallet().Add(1);
			}
		});
		std::jthread buyer([&customer, &bank] {
			for (int i = 0; i < ITERATIONS; ++i)
			{
				customer.DoAction(bank);
			}
		});
	}
	EXPECT_EQ(customer.GetCash() + apu.GetCash(), ITERATIONS);
}
