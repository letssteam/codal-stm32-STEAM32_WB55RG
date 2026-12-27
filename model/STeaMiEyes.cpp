#include "STeaMiEyes.h"

#include <cstring>

using namespace codal;

// The eyes and the settings of the displays are those of MicroPython (steami/_boot.py) and Arduino
// (SteamiBoot.cpp). Change them together.

namespace {

struct Eyes {
    int left;   // x of the center of the left eye
    int right;  // x of the center of the right eye
    int y;      // y of both centers
    int outer;  // radius
    int inner;  // radius
    int first;  // first line of the arcs
    int last;   // last line of the arcs
};

constexpr Eyes COLOR_EYES = {61, 179, 127, 46, 32, 81, 118};  // on 240 x 240
constexpr Eyes GRAY_EYES  = {32, 95, 68, 25, 17, 43, 63};     // on 128 x 128

constexpr int COLOR_SIZE  = 240;
constexpr int GRAY_SIZE   = 128;

// GC9A01: a command, the number of its parameters, the parameters.
// clang-format off
constexpr uint8_t COLOR_SETTINGS[] = {
    0xEF, 0,
    0xEB, 1, 0x14,
    0xFE, 0,
    0xEF, 0,
    0xEB, 1, 0x14,
    0x84, 1, 0x40,
    0x85, 1, 0xFF,
    0x86, 1, 0xFF,
    0x87, 1, 0xFF,
    0x88, 1, 0x0A,
    0x89, 1, 0x21,
    0x8A, 1, 0x00,
    0x8B, 1, 0x80,
    0x8C, 1, 0x01,
    0x8D, 1, 0x01,
    0x8E, 1, 0xFF,
    0x8F, 1, 0xFF,
    0xB6, 2, 0x00, 0x20,
    0x3A, 1, 0x05,
    0x90, 4, 0x08, 0x08, 0x08, 0x08,
    0xBD, 1, 0x06,
    0xBC, 1, 0x00,
    0xFF, 3, 0x60, 0x01, 0x04,
    0xC3, 1, 0x13,
    0xC4, 1, 0x13,
    0xC9, 1, 0x22,
    0xBE, 1, 0x11,
    0xE1, 2, 0x10, 0x0E,
    0xDF, 3, 0x21, 0x0C, 0x02,
    0xF0, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A,
    0xF1, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,
    0xF2, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A,
    0xF3, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,
    0xED, 2, 0x1B, 0x0B,
    0xAE, 1, 0x77,
    0xCD, 1, 0x63,
    0x70, 9, 0x07, 0x07, 0x04, 0x0E, 0x0F, 0x09, 0x07, 0x08, 0x03,
    0xE8, 1, 0x34,
    0x62, 12, 0x18, 0x0D, 0x71, 0xED, 0x70, 0x70, 0x18, 0x0F, 0x71, 0xEF, 0x70, 0x70,
    0x63, 12, 0x18, 0x11, 0x71, 0xF1, 0x70, 0x70, 0x18, 0x13, 0x71, 0xF3, 0x70, 0x70,
    0x64, 7, 0x28, 0x29, 0xF1, 0x01, 0xF1, 0x00, 0x07,
    0x66, 10, 0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00,
    0x67, 10, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98,
    0x74, 7, 0x10, 0x85, 0x80, 0x00, 0x00, 0x4E, 0x00,
    0x98, 2, 0x3E, 0x07,
    0x36, 1, 0x08,  // orientation, blue and red in the order of the panel
    0x21, 0,        // inverted: black is 0
    0x11, 0,        // wake up
};
// clang-format on

// SSD1327: the parameters are sent as commands too.
constexpr uint8_t GRAY_SETTINGS[] = {
    0xFD, 0x12,        // unlock
    0xAE,              // display off
    0xA1, 0x00,        // first line
    0xA2, 0x00,        // offset
    0xA0, 0x51,        // orientation
    0xA8, 0x7F,        // 128 lines
    0xAB, 0x01,        // internal regulator
    0xB1, 0x51,        // phase lengths
    0xB3, 0x01,        // clock
    0xBC, 0x08,        // precharge
    0xBE, 0x07,        // common voltage
    0xB6, 0x01,        // second precharge
    0xD5, 0x62,        // second precharge on
    0xB9,              // linear grays
    0x81, 0x7F,        // contrast
    0xA4,              // normal display
    0x15, 0x00, 0x3F,  // columns, two points each
    0x75, 0x00, 0x7F,  // lines
    0x2E,              // no scrolling
};

class Panel {
  public:
    Panel(STeaMi& steami, uint32_t frequency) : spi(steami.spiInt), dc(steami.io.misoDisplay), cs(steami.io.csDisplay)
    {
        cs.setDigitalValue(1);
        // The D/C pin of the display is the MISO of the bus.
        spi.disableMISO();
        spi.setMode(0);
        spi.setFrequency(frequency);
        dc.setDigitalValue(1);
    }

    // The bus as the model gives it to the programs.
    ~Panel()
    {
        spi.setFrequency(14'000'000);
        spi.enableMISO();
    }

    void command(const uint8_t* data, uint32_t length) { send(0, data, length); }
    void data(const uint8_t* data, uint32_t length) { send(1, data, length); }

  private:
    STM32SPI& spi;
    STM32Pin& dc;
    STM32Pin& cs;

    void send(int isData, const uint8_t* bytes, uint32_t length)
    {
        dc.setDigitalValue(isData);
        spi.beginTransaction();
        cs.setDigitalValue(0);
        spi.transfer(bytes, length);
        // Before the end of the transaction, which releases the clock.
        cs.setDigitalValue(1);
        spi.endTransaction();
    }
};

/**
 * Tell if a point is on one of the two arcs: the top of a ring, cut at the line `last`.
 */
bool isLit(const Eyes& eyes, int x, int y)
{
    if (y < eyes.first || y > eyes.last) return false;
    const int dx = x - (x < (eyes.left + eyes.right) / 2 ? eyes.left : eyes.right);
    const int dy = y - eyes.y;
    const int d2 = dx * dx + dy * dy;
    return d2 <= eyes.outer * eyes.outer && d2 > eyes.inner * eyes.inner;
}

void drawColor(STeaMi& steami)
{
    Panel panel(steami, 16'000'000);

    steami.io.resetDisplay.setDigitalValue(1);
    steami.sleep(10);
    steami.io.resetDisplay.setDigitalValue(0);
    steami.sleep(10);
    steami.io.resetDisplay.setDigitalValue(1);
    steami.sleep(120);

    for (size_t i = 0; i < sizeof(COLOR_SETTINGS); i += 2 + COLOR_SETTINGS[i + 1]) {
        panel.command(&COLOR_SETTINGS[i], 1);
        if (COLOR_SETTINGS[i + 1] > 0) panel.data(&COLOR_SETTINGS[i + 2], COLOR_SETTINGS[i + 1]);
    }
    steami.sleep(120);

    // The whole memory of the display, while it is still off.
    constexpr uint8_t WINDOW[] = {0, 0, 0, COLOR_SIZE - 1};
    constexpr uint8_t COLUMNS = 0x2A, LINES = 0x2B, WRITE = 0x2C, ON = 0x29;
    panel.command(&COLUMNS, 1);
    panel.data(WINDOW, sizeof(WINDOW));
    panel.command(&LINES, 1);
    panel.data(WINDOW, sizeof(WINDOW));
    panel.command(&WRITE, 1);

    uint8_t line[COLOR_SIZE * 2];
    for (int y = 0; y < COLOR_SIZE; y++) {
        for (int x = 0; x < COLOR_SIZE; x++) {
            const bool lit  = isLit(COLOR_EYES, x, y);
            line[2 * x]     = lit ? 0xFF : 0;  // yellow, 0xFFE0
            line[2 * x + 1] = lit ? 0xE0 : 0;
        }
        panel.data(line, sizeof(line));
    }

    panel.command(&ON, 1);
    steami.sleep(20);
}

void drawGray(STeaMi& steami)
{
    Panel panel(steami, 10'000'000);

    steami.io.resetDisplay.setDigitalValue(1);
    steami.io.resetDisplay.setDigitalValue(0);
    target_wait_us(500);
    steami.io.resetDisplay.setDigitalValue(1);

    panel.command(GRAY_SETTINGS, sizeof(GRAY_SETTINGS));

    uint8_t line[GRAY_SIZE / 2];
    for (int y = 0; y < GRAY_SIZE; y++) {
        for (int x = 0; x < GRAY_SIZE; x += 2) {
            line[x / 2] = (isLit(GRAY_EYES, x, y) ? 0xF0 : 0) | (isLit(GRAY_EYES, x + 1, y) ? 0x0F : 0);
        }
        panel.data(line, sizeof(line));
    }

    constexpr uint8_t ON = 0xAF;
    panel.command(&ON, 1);
}

/**
 * Read the register of a sensor that gives its name.
 */
bool answers(STM32I2C& i2c, uint8_t address, uint8_t reg, uint8_t expected)
{
    uint8_t id = 0;
    return i2c.write(address << 1, &reg, 1, true) == DEVICE_OK && i2c.read(address << 1, &id, 1) == DEVICE_OK &&
           id == expected;
}

}  // namespace

int codal::showEyes(STeaMi& steami)
{
    // BME280 on a V1c, WSEN-HIDS and WSEN-PADS on a V1a or a V1b.
    if (answers(steami.i2cInt, 0x76, 0xD0, 0x60)) {
        drawColor(steami);
    }
    else if (answers(steami.i2cInt, 0x5F, 0x0F, 0xBC) || answers(steami.i2cInt, 0x5D, 0x0F, 0xB3)) {
        drawGray(steami);
    }
    else {
        return DEVICE_NOT_SUPPORTED;
    }
    return DEVICE_OK;
}
