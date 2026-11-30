//
// Created by Вадим Патрушев on 23.03.2026.
//

#ifndef BANK_H
#define BANK_H

#include "Account.h"
#include "Types/Money.h"
#include <atomic>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>

using AccountId = unsigned long long;

class Bank
{
public:
	explicit Bank(Money cash);
	Bank(const Bank&) = delete;
	Bank& operator=(const Bank&) = delete;

	AccountId OpenAccount();
	Money CloseAccount(AccountId account);
	void SendMoney(AccountId from, AccountId to, Money amount);
	[[nodiscard]] bool TrySendMoney(AccountId from, AccountId to, Money amount);
	void DepositMoney(AccountId account, Money amount);
	void WithdrawMoney(AccountId account, Money amount);
	[[nodiscard]] bool TryWithdrawMoney(AccountId account, Money amount);
	[[nodiscard]] Money GetAccountBalance(AccountId account) const;
	[[nodiscard]] Money GetCash() const;
	[[nodiscard]] unsigned long long GetOperationsCount() const;

private:
	mutable std::shared_mutex m_accountsMutex;
	mutable std::mutex m_cashMutex;
	Money m_cash = 0;
	AccountId m_nextAccountId = 0;
	std::unordered_map<AccountId, Account> m_accounts;
	mutable std::atomic<unsigned long long> m_operationsCount{ 0 };

	static void VerifyBank(Money amount);
	Account& GetAccount(AccountId account);
	const Account& GetAccount(AccountId account) const;
	void IncrementCountOperation() const;
};

#endif // BANK_H
