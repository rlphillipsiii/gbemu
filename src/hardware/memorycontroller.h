/*
 * memorycontroller.h
 *
 *  Created on: May 25, 2019
 *      Author: Robert Phillips III
 */

#ifndef MEMORY_CONTROLLER_H_
#define MEMORY_CONTROLLER_H_

#include <cstdint>
#include <array>
#include <vector>
#include <list>
#include <string>
#include <algorithm>
#include <memory>
#include <functional>
#include <optional>

#include "memoryregion.h"
#include "mappedio.h"
#include "readonly.h"
#include "removable.h"
#include "unusable.h"
#include "workingram.h"

class MemoryController {
public:
    class Reference {
    public:
        explicit Reference(Reference& other)
            : Reference(other.m_controller, other.m_address) {}

        inline void operator=(uint8_t value) {
            m_controller.write(m_address, value);
        }

        inline void operator=(const Reference& other) {
            m_controller.write(m_address, *other);
        }
        
        inline uint8_t operator*() const {
            return m_controller.peek(m_address);
        }

        inline bool operator>(int value) {
            return int(m_controller.peek(m_address)) > value;
        }
        
        inline uint8_t operator+(int value) {
            return m_controller.peek(m_address) + value;
        }
        
        inline uint8_t operator&(uint8_t value) const {
            return m_controller.peek(m_address) & value;
        }

        inline uint8_t operator&(MemoryController::Reference& rhs) const {
            return rhs & m_controller.peek(m_address);
        }
        
        inline uint8_t operator|(uint8_t value) const {
            return m_controller.peek(m_address) | value;
        }

        inline void operator++(int) {
            m_controller.write(m_address, [](uint8_t current) {
                return current + 1;
            });
        }

        inline void operator+=(uint8_t delta) {
            m_controller.write(m_address, [delta](uint8_t current) {
                return current + delta;
            });
        }

        inline void operator-=(uint8_t delta) {
            m_controller.write(m_address, [delta](uint8_t current) {
                return current - delta;
            });
        }
        
        inline Reference& operator|=(uint8_t value) {
            m_controller.write(m_address, [value](uint8_t current) {
                return value | current;
            });
            return *this;
        }

        inline Reference& operator&=(uint8_t value) {
            m_controller.write(m_address, [value](uint8_t current) {
                return value & current;
            });
            return *this;
        }

        inline bool operator==(uint8_t value) const {
            return m_controller.peek(m_address) == value;
        }
    private:
        friend class MemoryController;
         
        explicit Reference(MemoryController& controller) :
            Reference(controller, 0) {}
        explicit Reference(MemoryController& controller, uint16_t address)
            : m_controller(controller), m_address(address) {}
        
        MemoryController& m_controller;
        uint16_t m_address;
    };
    
    MemoryController(GameBoy & parent);
    ~MemoryController() = default;

    MemoryController(const MemoryController &) = delete;
    MemoryController(MemoryController &&) = delete;
    MemoryController(const MemoryController &&) = delete;
    MemoryController & operator=(const MemoryController &) = delete;

    void initialize(uint16_t address, uint8_t value);

    void write(uint16_t address, uint8_t value);
    void write(uint16_t address, std::function<uint8_t(uint8_t)>&& mutator);

    void latch();
    
    Reference read(uint16_t address);
    const uint8_t & peek(uint16_t address);
    
    void reset();
    void setCartridge(const std::string & filename);

    void saveBIOS(const std::string & filename);

    inline bool isRtcResetRequested() const
        { return m_io.isRtcResetRequested(); }

    inline void clearRtcReset()    { m_io.clearRtcReset(); }
    inline void unlockBiosRegion() { if (inBios()) { m_memory.pop_front(); } }

    inline bool inBios() const { return (&m_memory.front().get() == &m_bios); }
    inline bool isCartridgeValid() const { return m_cartridge.isValid(); }

    inline bool isCGB() const { return m_cartridge.isCGB(); }

    inline uint8_t romBank() const { return m_cartridge.romBank(); }
    inline uint8_t ramBank() const { return m_cartridge.ramBank(); }

private:
    static uint8_t DUMMY;
    static const uint16_t MBC_TYPE_ADDRESS;

    static const std::vector<uint8_t> DMG_BIOS_REGION;
    static const std::vector<uint8_t> CGB_BIOS_REGION;

    enum BankType { MBC_NONE, MBC1, MBC2, MBC3 };
    enum BankMode { MBC_ROM, MBC_RAM };

    Bios m_bios;
    Removable m_cartridge;
    WorkingRam m_working;
    MemoryRegion m_oam;
    MappedIO m_io;
    MemoryRegion m_zero;
    Unusable m_unusable;

    struct {
        BankType type;
        bool ramEn;
        uint8_t bank;
        BankMode mode;
    } m_mbc;

    GameBoy & m_parent;

    std::list<std::reference_wrapper<MemoryRegion>> m_memory;

    std::optional<std::reference_wrapper<MemoryRegion>> find(uint16_t address) const;

    void init();
    void initMemoryBank();
};

inline bool operator<(int value, MemoryController::Reference& ref) {
    return value < *ref;
}

inline bool operator-(uint8_t value, MemoryController::Reference& ref) {
    return value - *ref;
}

inline bool operator==(int value, MemoryController::Reference& ref) {
    return value == *ref;
}

#endif /* SRC_MEMORYCONTROLLER_H_ */
