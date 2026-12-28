#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>

// The wire and storage use counts. Prices and rewards arrive as copper equivalents.
struct CoinPurse {
	using Value = std::uint64_t;
	std::array<std::uint32_t, 4> count{};
	static constexpr Value units[] = {1, 100, 10000, 1000000};
	static constexpr Value limit = std::numeric_limits<std::int32_t>::max();

	Value value() const {
		return count[0] + count[1]*units[1] + count[2]*units[2] + count[3]*units[3];
	}

	double weight(double perStone) const {
		return perStone > 0 ? (Value(count[0])+count[1]+count[2]+count[3])/perStone : 0;
	}

	bool credit(Value amount, bool convert) {
		CoinPurse next = *this;
		if (convert) {
			if (amount > limit*units[3]+999999-value()) return false;
			amount += value();
			next = {};
		}
		for (int i=3; i>=0; --i) {
			const auto coins = amount/units[i];
			if (coins > limit-next.count[i]) return false;
			next.count[i] += static_cast<std::uint32_t>(coins);
			amount %= units[i];
		}
		*this = next;
		return true;
	}

	bool debit(Value amount, bool convert) {
		if (amount > value()) return false;
		CoinPurse next{};
		if (convert) {
			if (!next.credit(value()-amount, false)) return false;
		} else {
			next = *this;
			for (int i=0; amount && i<4; ++i) {
				const auto used = std::min<Value>(next.count[i], amount/units[i]);
				next.count[i] -= static_cast<std::uint32_t>(used);
				amount -= used*units[i];
				if (amount && next.count[i]) {
					--next.count[i];
					if (!next.credit(units[i]-amount, false)) return false;
					amount = 0;
				}
			}
		}
		*this = next;
		return true;
	}
};

// Validate both offers against the balances at acceptance, before moving items.
inline bool exchangeCoins(CoinPurse& a, CoinPurse& b, const CoinPurse& give,
                          const CoinPurse& receive, bool convert) {
	auto left = a;
	auto right = b;
	if (convert) {
		if (!left.debit(give.value(), true) || !right.debit(receive.value(), true) ||
		    !left.credit(receive.value(), true) || !right.credit(give.value(), true)) return false;
	} else {
		for (unsigned i=0; i<4; ++i) {
			if (give.count[i] > left.count[i] || receive.count[i] > right.count[i]) return false;
			left.count[i] -= give.count[i];
			right.count[i] -= receive.count[i];
			if (receive.count[i] > CoinPurse::limit-left.count[i] ||
			    give.count[i] > CoinPurse::limit-right.count[i]) return false;
			left.count[i] += receive.count[i];
			right.count[i] += give.count[i];
		}
	}
	a = left;
	b = right;
	return true;
}

enum class CoinAction { Earn, Spend, Deposit, Withdraw, BankPayment };

inline bool changeCoins(CoinPurse& purse, CoinPurse& bank, CoinAction action,
                        CoinPurse::Value amount, bool convert) {
	auto carried = purse;
	auto stored = bank;
	switch (action) {
	case CoinAction::Earn:
		if (!carried.credit(amount, convert)) return false;
		break;
	case CoinAction::Spend:
	case CoinAction::Deposit:
		if (!carried.debit(amount, convert)) return false;
		if (action == CoinAction::Deposit && !stored.credit(amount, true)) return false;
		break;
	case CoinAction::BankPayment:
	case CoinAction::Withdraw:
		if (!stored.debit(amount, true)) return false;
		if (action == CoinAction::Withdraw && !carried.credit(amount, convert)) return false;
		break;
	default: return false;
	}
	purse = carried;
	bank = stored;
	return true;
}
