namespace {
constexpr int roomCount = 8;
constexpr int firstRoom = 101;
unsigned occupancy = 0;

unsigned roomBit(int number) {
    if (number < firstRoom || number >= firstRoom + roomCount) return 0;
    return 1u << (number - firstRoom);
}
}

extern "C" int room_rate(int number) {
    if (!roomBit(number)) return 0;
    if (number >= 107) return 1500000;
    return number < firstRoom + 4 ? 200000 : 350000;
}

extern "C" int reserve_room(int number) {
    const unsigned bit = roomBit(number);
    if (!bit) return 1;
    if (occupancy & bit) return 2;
    occupancy |= bit;
    return 0;
}

extern "C" int release_room(int number) {
    const unsigned bit = roomBit(number);
    if (!bit) return 1;
    if (!(occupancy & bit)) return 3;
    occupancy &= ~bit;
    return 0;
}

extern "C" int occupied_rooms() {
    int occupied = 0;
    for (int number = firstRoom; number < firstRoom + roomCount; ++number) {
        if (occupancy & roomBit(number)) ++occupied;
    }
    return occupied;
}

extern "C" int nightly_revenue() {
    int revenue = 0;
    for (int number = firstRoom; number < firstRoom + roomCount; ++number) {
        if (occupancy & roomBit(number)) revenue += room_rate(number);
    }
    return revenue;
}
