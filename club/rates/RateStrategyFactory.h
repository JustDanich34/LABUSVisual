#pragma once

#include <memory>

#include "club/models/Rate.h"
#include "RateStrategy.h"

class RateStrategyFactory
{
public:
    static std::unique_ptr<RateStrategy> create(const Rate &rate);
};
