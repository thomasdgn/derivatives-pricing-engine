#ifndef EUROPEAN_DIGITAL_OPTION_H
#define EUROPEAN_DIGITAL_OPTION_H
#include "Option.h"

class EuropeanDigitalOption : public Option {
    friend class BlackScholesPricer;
private:
    double _strike;
protected:
    double getStrike() const;
public:
    EuropeanDigitalOption(double expiry, double strike);
    virtual optionType GetOptionType() const = 0;

private:
    template <typename E, typename K,
        std::enable_if_t<finance_detail::invalid_number<E> ||
                         finance_detail::invalid_number<K>, int> = 0>
    EuropeanDigitalOption(E, K) = delete;
};
#endif

