#ifndef AMERICAN_CALL_OPTION_H
#define AMERICAN_CALL_OPTION_H
#include "AmericanOption.h"

class AmericanCallOption : public AmericanOption {
private:
    double _strike;
public:
    AmericanCallOption(double expiry, double strike);
    using AmericanOption::payoff;
    double payoff(double asset_price) const override;

private:
    template <typename E, typename K,
        std::enable_if_t<finance_detail::invalid_number<E> ||
                         finance_detail::invalid_number<K>, int> = 0>
    AmericanCallOption(E, K) = delete;
};
#endif

