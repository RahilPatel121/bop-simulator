#ifndef ROV_HPP
#define ROV_HPP

#include "policy.hpp"

class ROV : public Policy {
public:
    void receive(const Announcement& ann) override;
};

#endif
