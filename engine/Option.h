#ifndef OPTION_H
#define OPTION_H
#include "Validation.h"
#include <vector>

enum class optionType { call, put };

class Option {
private:
    double _expiry;

public:
    explicit Option(double expiry);
    double getExpiry() const;
    virtual double payoff(double asset_price) const = 0;
    virtual double payoffPath(const std::vector<double>& asset_prices) const;
    virtual bool isAsianOption() const;
    virtual bool isAmericanOption() const;
    virtual ~Option() = default;

protected:
    template <typename E, std::enable_if_t<finance_detail::invalid_number<E>, int> = 0>
    Option(E) = delete;
    template <typename S, std::enable_if_t<finance_detail::invalid_number<S>, int> = 0>
    double payoff(S) const = delete;
};
#endif

