//
// Created by Вадим Патрушев on 30.11.2026.
//

#ifndef PP_ACCOUNT_H
#define PP_ACCOUNT_H
#include "Types/Money.h"
#include <mutex>

struct Account
{
	Money m_money = 0;
	mutable std::mutex m_mutex;
};

#endif // PP_ACCOUNT_H
