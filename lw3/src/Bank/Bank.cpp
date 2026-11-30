//
// Created by Вадим Патрушев on 23.03.2026.
//

#include "Bank.h"
#include "BankOperationError.h"
#include <stdexcept>
#include <string>

void Bank::VerifyBank(const Money amount)
{
	if (amount < 0)
	{
		throw std::out_of_range("amount is negative");
	}
}

Bank::Bank(const Money cash)
	: m_cash(cash)
{
	VerifyBank(cash);
}

AccountId Bank::OpenAccount()
{
	IncrementCountOperation();
	std::lock_guard accountsLock(m_accountsMutex);

	const AccountId accountId = m_nextAccountId;
	m_accounts.emplace(accountId, 0);
	++m_nextAccountId;
	return accountId;
}

Money Bank::CloseAccount(const AccountId account)
{
	IncrementCountOperation();
	std::lock_guard accountsLock(m_accountsMutex);

	const Money balance = GetAccount(account).m_money;
	std::lock_guard cashLock(m_cashMutex);
	m_accounts.erase(account);
	m_cash += balance;
	return balance;
}

void Bank::DepositMoney(const AccountId account, const Money amount)
{
	IncrementCountOperation();
	VerifyBank(amount);
	std::shared_lock accountsLock(m_accountsMutex);
	Account& target = GetAccount(account);
	std::scoped_lock lock(target.m_mutex, m_cashMutex);
	Money& balance = target.m_money;
	if (m_cash < amount)
	{
		throw BankOperationError("not enough cash to deposit");
	}
	m_cash -= amount;
	balance += amount;
}

void Bank::WithdrawMoney(const AccountId account, const Money amount)
{
	if (!TryWithdrawMoney(account, amount))
	{
		throw BankOperationError("amount greater than account balance");
	}
}

bool Bank::TryWithdrawMoney(const AccountId account, const Money amount)
{
	IncrementCountOperation();
	VerifyBank(amount);
	std::shared_lock accountsLock(m_accountsMutex);
	Account& target = GetAccount(account);
	std::scoped_lock lock(target.m_mutex, m_cashMutex);
	Money& balance = target.m_money;
	if (balance < amount)
	{
		return false;
	}
	balance -= amount;
	m_cash += amount;
	return true;
}

void Bank::SendMoney(const AccountId from, const AccountId to, const Money amount)
{
	if (!TrySendMoney(from, to, amount))
	{
		throw BankOperationError("amount greater than account balance");
	}
}

bool Bank::TrySendMoney(const AccountId from, const AccountId to, const Money amount)
{
	IncrementCountOperation();
	VerifyBank(amount);
	if (from == to)
	{
		throw std::invalid_argument("cannot send money to the same account");
	}

	std::shared_lock accountsLock(m_accountsMutex);
	Account& actorFrom = GetAccount(from);
	Account& actorTo = GetAccount(to);
	std::scoped_lock lock(actorFrom.m_mutex, actorTo.m_mutex);
	if (actorFrom.m_money < amount)
	{
		return false;
	}
	actorFrom.m_money -= amount;
	actorTo.m_money += amount;
	return true;
}

Money Bank::GetAccountBalance(const AccountId account) const
{
	IncrementCountOperation();
	std::shared_lock accountsLock(m_accountsMutex);
	const Account& target = GetAccount(account);
	std::lock_guard lock(target.m_mutex);
	return target.m_money;
}

Money Bank::GetCash() const
{
	IncrementCountOperation();
	std::lock_guard lock(m_cashMutex);
	return m_cash;
}

unsigned long long Bank::GetOperationsCount() const
{
	return m_operationsCount.load();
}

Account& Bank::GetAccount(const AccountId account)
{
	const auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("account " + std::to_string(account) + " not found");
	}
	return it->second;
}

const Account& Bank::GetAccount(const AccountId account) const
{
	const auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("account " + std::to_string(account) + " not found");
	}
	return it->second;
}

void Bank::IncrementCountOperation() const
{
	++m_operationsCount;
}
