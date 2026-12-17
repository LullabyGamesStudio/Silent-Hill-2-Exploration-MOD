// ID 0 is empty; slots 1..85 are the physical items in the Director's Cut inventory.
// From 86 onward the IDs describe combinations handled by puzzle scripts.
static constexpr int inventorySlots=85;
static bool consumable(int id) { return id<=3 || id==5 || id==7 || id==9 || id==11; }
static bool owned(int id) {
    return (field<unsigned>(0x1F7A7E0+4*(id/32)) & (1u<<(id%32)))!=0;
}
static int heldItems() {
    int total=0;
    for (int id=1;id<=inventorySlots;++id) if (owned(id)) ++total;
    return total;
}
static bool kitActive;
static void toggleKit() {
    if (!playable()) return;
    kitActive=!kitActive;
    if (!kitActive) return;
    const auto grant=gameFunction<void(__cdecl*)(int)>(0x49E7A0);
    for (int id=1;id<=inventorySlots;++id)
        if (!owned(id) || consumable(id)) grant(id);
}
