#ifndef AMERICAN_OPTION_H
#define AMERICAN_OPTION_H
#include "Option.h"

class AmericanOption : public Option {
public:
    explicit AmericanOption(double expiry);
    bool isAmericanOption() const override;

private:
    template <typename E, std::enable_if_t<finance_detail::invalid_number<E>, int> = 0>
    AmericanOption(E) = delete;
};
#endif

