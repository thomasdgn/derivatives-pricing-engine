#ifndef AMERICAN_PUT_OPTION_H
#define AMERICAN_PUT_OPTION_H
#include "AmericanOption.h"

class AmericanPutOption : public AmericanOption {
private:
    double _strike;
public:
    AmericanPutOption(double expiry, double strike);
    using AmericanOption::payoff;
    double payoff(double asset_price) const override;

private:
    template <typename E, typename K,
        std::enable_if_t<finance_detail::invalid_number<E> ||
                         finance_detail::invalid_number<K>, int> = 0>
    AmericanPutOption(E, K) = delete;
};
#endif

