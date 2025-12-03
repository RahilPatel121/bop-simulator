#include "rov.hpp"


void ROV::receive(const Announcement& ann) {

    if (ann.rov_invalid) {
        return;
    }
    
    Policy::receive(ann);
}
