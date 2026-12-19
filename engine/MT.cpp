#include "MT.h"

MT::MT() : _engine(std::mt19937::default_seed), _normal(0.0, 1.0)
{
}

MT &MT::instance()
{
    // Each worker has its own stream. Reseed before pricing a scenario.
    static thread_local MT generator;
    return generator;
}
void MT::seed(unsigned value)
{
    instance()._engine.seed(value);
    instance()._normal.reset();
}
double MT::rand_unif()
{
    MT &generator = instance();

    return std::generate_canonical<double, 53>(generator._engine);
}
double MT::rand_norm()
{
    MT &generator = instance();

    return generator._normal(generator._engine);
}
