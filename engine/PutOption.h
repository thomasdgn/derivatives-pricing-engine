#ifndef PUT_OPTION_H
#define PUT_OPTION_H
#include "EuropeanVanillaOption.h"

class PutOption : public EuropeanVanillaOption {
public:
    PutOption(double expiry, double strike);
    using EuropeanVanillaOption::payoff;
    optionType GetOptionType() const override;
    double payoff(double asset_price) const override;

private:
    template <typename E, typename K,
        std::enable_if_t<finance_detail::invalid_number<E> ||
                         finance_detail::invalid_number<K>, int> = 0>
    PutOption(E, K) = delete;
};
#endif

