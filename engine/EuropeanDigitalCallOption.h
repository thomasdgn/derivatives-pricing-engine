#ifndef EUROPEAN_DIGITAL_CALL_OPTION_H
#define EUROPEAN_DIGITAL_CALL_OPTION_H
#include "EuropeanDigitalOption.h"

class EuropeanDigitalCallOption : public EuropeanDigitalOption {
public:
    EuropeanDigitalCallOption(double expiry, double strike);
    using EuropeanDigitalOption::payoff;
    optionType GetOptionType() const override;
    double payoff(double asset_price) const override;

private:
    template <typename E, typename K,
        std::enable_if_t<finance_detail::invalid_number<E> ||
                         finance_detail::invalid_number<K>, int> = 0>
    EuropeanDigitalCallOption(E, K) = delete;
};
#endif

