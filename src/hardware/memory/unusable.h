#ifndef _UNUSABLE_H
#define _UNUSABLE_H

#include <cstdint>

#include "memoryregion.h"

class MemoryController;

class Unusable : public MemoryRegion {
public:
    explicit Unusable(MemoryController & parent, uint16_t size, uint16_t offset)
        : MemoryRegion(parent, size, offset), m_dummy(0xFF) { m_memory.resize(0); }
    ~Unusable() = default;

    void write(uint16_t, uint8_t) override { }
    const uint8_t & read(uint16_t) override { return m_dummy; }

private:
    uint8_t m_dummy;
};

#endif
