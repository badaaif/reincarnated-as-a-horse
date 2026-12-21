#include "Features/TrailMenu/FieldRides.h"

FFieldRides& FFieldRides::Get()
{
    static FFieldRides Rides;
    return Rides;
}
