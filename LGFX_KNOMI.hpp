#pragma once
#include <LovyanGFX.hpp>

class LGFX_KNOMI : public lgfx::LGFX_Device {
    lgfx::Panel_GC9A01 panel;
    lgfx::Bus_SPI bus;

public:
    LGFX_KNOMI() {

        // ==== BUS CONFIG ====
        auto cfg = bus.config();

        cfg.spi_host   = VSPI_HOST;
        cfg.spi_mode   = 0;
        cfg.freq_write = 40000000;
        cfg.freq_read  = 16000000;

        cfg.pin_sclk = 18;   // SCLK
        cfg.pin_mosi = 23;   // MOSI
        cfg.pin_miso = -1;   // NO MISO
        cfg.pin_dc   = 19;   // DC

        bus.config(cfg);
        panel.setBus(&bus);

        // ==== PANEL CONFIG (GC9A01 ROUND LCD) ====
        auto pcfg = panel.config();

        pcfg.pin_cs        = 5;   // CS
        pcfg.pin_rst       = 4;   // RESET
        pcfg.pin_busy      = -1;

        pcfg.memory_width  = 240;
        pcfg.memory_height = 240;
        pcfg.panel_width   = 240;
        pcfg.panel_height  = 240;

        pcfg.offset_x = 0;
        pcfg.offset_y = 0;

        pcfg.invert    = true;   // GC9A01 NEEDS THIS
        pcfg.readable  = false;

        panel.config(pcfg);
        setPanel(&panel);
    }
};

extern LGFX_KNOMI lcd;
