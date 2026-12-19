#ifndef EUROPEAN_VANILLA_OPTION_H
#define EUROPEAN_VANILLA_OPTION_H
#include "Option.h"

class EuropeanVanillaOption : public Option {
    friend class BlackScholesPricer;
private:
    double _strike;
protected:
    double getStrike() const;
public:
    EuropeanVanillaOption(double expiry, double strike);
    virtual optionType GetOptionType() const = 0;

private:
    template <typename E, typename K,
        std::enable_if_t<finance_detail::invalid_number<E> ||
                         finance_detail::invalid_number<K>, int> = 0>
    EuropeanVanillaOption(E, K) = delete;
};
#endif

