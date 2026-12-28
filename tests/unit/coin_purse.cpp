#include <catch2/catch_test_macros.hpp>
#include "CoinPurse.h"

TEST_CASE("Physical coins survive rewards, purchases and bank transfers") {
	CoinPurse purse{{80}}, bank{};
	CHECK(changeCoins(purse, bank, CoinAction::Earn, 30, false));
	CHECK(purse.count[0] == 110);
	CHECK(purse.weight(40) == 2.75);
	CHECK(purse.weight(0) == 0);
	CHECK(changeCoins(purse, bank, CoinAction::Earn, 200, false));
	CHECK(purse.count[1] == 2);
	CHECK(changeCoins(purse, bank, CoinAction::Spend, 5, false));
	CHECK(purse.count[0] == 105);
	CHECK(changeCoins(purse, bank, CoinAction::Deposit, 100, false));
	CHECK(bank.count[1] == 1);
	CHECK(purse.count[0] == 5);
	CHECK(changeCoins(purse, bank, CoinAction::Deposit, 205, false));
	CHECK(bank.count[1] == 3);
	CHECK(bank.count[0] == 5);
	CHECK(purse.value() == 0);
	CHECK(changeCoins(purse, bank, CoinAction::Withdraw, 35, false));
	CHECK(purse.count[0] == 35);
	CHECK(bank.count[0] == 70);
	CHECK(bank.count[1] == 2);
	CHECK_FALSE(changeCoins(purse, bank, CoinAction::Deposit, 36, false));
	CHECK_FALSE(changeCoins(purse, bank, CoinAction::Withdraw, 271, false));
	CHECK(bank.value() == 270);
	CHECK(purse.value() == 35);
	CHECK(changeCoins(purse, bank, CoinAction::BankPayment, 71, false));
	CHECK(bank.value() == 199);
	CHECK(purse.value() == 35);
}

TEST_CASE("Trades preserve the offered denomination and recheck both wallets") {
	CoinPurse a{{120,1}}, b{{80,2}};
	const CoinPurse copper{{110}}, silver{{0,1}};
	CHECK(exchangeCoins(a,b,copper,silver,false));
	CHECK(a.count[0] == 10);
	CHECK(a.count[1] == 2);
	CHECK(b.count[0] == 190);
	CHECK(b.count[1] == 1);
	CHECK_FALSE(exchangeCoins(a,b,copper,silver,false));
	CHECK(a.value() == 210);
	CHECK(b.value() == 290);
	CHECK(exchangeCoins(a,b,copper,silver,true));
	CHECK(a.value() == 200);
	CHECK(b.value() == 300);
	CHECK(b.count[1] == 3);
}

TEST_CASE("Coin change, legacy conversion and overflow") {
	CoinPurse p{{80}}, bank{{99,99,99}};
	CHECK(p.credit(30, true));
	CHECK(p.count[0] == 10);
	CHECK(p.count[1] == 1);
	CHECK(changeCoins(p, bank, CoinAction::Deposit, 1, false));
	CHECK(bank.count[3] == 1);
	CHECK(bank.count[0] == 0);
	CHECK(p.debit(10, false));
	CHECK(p.count[0] == 99);
	CHECK(p.count[1] == 0);
	CHECK_FALSE(p.credit(UINT64_MAX, true));
	CHECK(p.value() == 99);
	for (unsigned amount=0; amount<=20400; ++amount) {
		CoinPurse mixed{{200,102,1}};
		REQUIRE(mixed.debit(amount, false));
		REQUIRE(mixed.value() == 20400-amount);
	}
}
