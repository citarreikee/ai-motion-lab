// Waveshare ESP32-S3-Touch-AMOLED-1.75C, CO5300, 466x466. No graphics library needed.
#include <Arduino.h>
#include <driver/spi_master.h>
#include "Motion.h"
#include "Lab.h"
#include "Config.h"
static_assert(lab::indexOf(startScene) >= 0, "Unknown scene ID in Config.h");
#include "Inputs.h"
#include <new>
using namespace glass;
namespace panel {
constexpr int RESET_PIN = 1, CS_PIN = 12;
spi_device_handle_t bus;
spi_transaction_t pending;
bool busy = false;
uint16_t *buffers[2];
int front = 0;

// Keep USB live on initialization or bus errors. A failed panel command
// must never force a reset loop.
void checkBus(esp_err_t result) {
  if (result == ESP_OK)
    return;
  for (;;) {
    Serial.printf("Display stopped: %s. USB recovery available.\n", esp_err_to_name(result));
    delay(2000);
  }
}
void finish() {
  if (busy)
    checkBus(spi_device_polling_end(bus, portMAX_DELAY));
  busy = false;
}
void cmd(uint8_t reg, uint32_t data = 0, int bytes = 0) {
  spi_transaction_t tx = {};
  tx.cmd = 2;
  tx.addr = uint32_t(reg) << 8;
  tx.flags = bytes ? SPI_TRANS_USE_TXDATA : 0;
  tx.length = bytes * 8;
  for (int i = 0; i < bytes; i++)
    tx.tx_data[i] = data >> ((bytes - 1 - i) * 8);
  checkBus(spi_device_polling_transmit(bus, &tx));
}
void push(int x, int y, int w, int h, uint16_t *buf) {
  if ((x | y | w | h) & 1 || x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > N || y + h > N ||
      w * h > N * strip)
    checkBus(ESP_ERR_INVALID_SIZE);
  finish();
  cmd(0x2A, ((x + 6) << 16) | (x + 6 + w - 1), 4);
  cmd(0x2B, (y << 16) | (y + h - 1), 4);
  pending = {};
  pending.cmd = 0x32;
  pending.addr = 0x002C00;
  pending.flags = SPI_TRANS_MODE_QIO;
  pending.tx_buffer = buf;
  pending.length = w * h * 16;
  checkBus(spi_device_polling_start(bus, &pending, portMAX_DELAY));
  busy = true;
}
void init() {
  spi_bus_config_t pins = {};
  pins.sclk_io_num = 38;
  pins.data0_io_num = 4;
  pins.data1_io_num = 5;
  pins.data2_io_num = 6;
  pins.data3_io_num = 7;
  pins.data4_io_num = pins.data5_io_num = pins.data6_io_num = pins.data7_io_num = -1;
  pins.max_transfer_sz = N * strip * 2;
  pins.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
  checkBus(spi_bus_initialize(SPI2_HOST, &pins, SPI_DMA_CH_AUTO));
  spi_device_interface_config_t dev = {};
  dev.command_bits = 8;
  dev.address_bits = 24;
  dev.clock_speed_hz = 80000000;
  dev.spics_io_num = CS_PIN;
  dev.flags = SPI_DEVICE_HALFDUPLEX;
  dev.queue_size = 1;
  checkBus(spi_bus_add_device(SPI2_HOST, &dev, &bus));
  checkBus(spi_device_acquire_bus(bus, portMAX_DELAY));
  for (auto &p : buffers) {
    p = (uint16_t *)heap_caps_calloc(N * strip, 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!p)
      checkBus(ESP_ERR_NO_MEM);
  }
  pinMode(RESET_PIN, OUTPUT);
  digitalWrite(RESET_PIN, HIGH);
  delay(10);
  digitalWrite(RESET_PIN, LOW);
  delay(200);
  digitalWrite(RESET_PIN, HIGH);
  delay(200);
  cmd(0x11);
  delay(120);
  cmd(0xFE, 0, 1);
  cmd(0xC4, 0x80, 1);
  cmd(0x3A, 0x55, 1);
  cmd(0x53, 0x20, 1);
  cmd(0x63, 0xFF, 1);
  cmd(0x36, 0, 1);
  cmd(0x55, 0, 1);
  cmd(0x20);
  for (int y = 0; y < N; y += strip)
    push(0, y, N, min(strip, N - y), buffers[0]);
  finish();
  cmd(0x29);
  delay(15);
  cmd(0x51, 0xB0, 1);
}
} // namespace panel

static lab::Canvas *canvas;
static int page = startScene;
static bool awake = true;
static uint64_t pageTime;
static uint32_t frameCount, pagePeak;
static uint16_t *frames[2];
static int shown = -1;
static uint32_t renderTime;
static uint16_t *target;
// Glass and textured Bloub are mutually exclusive. Reuse their internal SRAM.
using MaterialCache = lab::Canvas::Cache;
static_assert(sizeof(MaterialCache) <= sizeof(Engine));
alignas(Engine) static uint8_t fastRam[sizeof(Engine)];
static Engine *engine;
static void allocateGlass() {
  engine = new (fastRam) Engine();
  engine->init();
}
static uint32_t previous, total, longest, cycle, lastFrames, lastPeak, worst;
static float lastFps;
// Both cores read the same immutable frame state. Worker finishes odd rows
// before the SPI owner commits this strip. DMA transmits the previous strip.
struct Job {
  int y, h, cut, w;
  uint16_t *out;
};
static Job job;
static TaskHandle_t worker, owner;
static uint16_t scratch[2][N];
static void drawRows(int parity, int stride) {
  const Job j = job;
  uint16_t *line = scratch[parity];
  for (int i = parity; i < j.h; i += stride) {
    if (page >= 89) {
      canvas->skin.row<true>(j.y + i, j.out + i * j.w, canvas->fb + (j.y + i) * j.w);
      continue;
    }
    memset(line, 0, N * 2);
    engine->row(line, j.y + i);
    memcpy(j.out + i * j.w, line + j.cut, j.w * 2);
  }
}
static void renderWorker(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    if (page && page < 89)
      canvas->render(target, page, renderTime);
    else
      drawRows(1, 2);
    xTaskNotifyGive(owner);
  }
}
void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  delay(1900); // Allow serial recovery even if a panel is disconnected.
  panel::init();
  allocateGlass();
  inputs::init();
  void *mem = ps_malloc(sizeof(lab::Canvas));
  for (auto &p : frames)
    p = (uint16_t *)ps_malloc(lab::W * lab::W * 2);
  if (mem && frames[0] && frames[1]) {
    canvas = new (mem) lab::Canvas;
    canvas->init();
  } else
    page = 0;
  // Textured scenes must also initialize their cache on direct boot.
  if (page >= 89) {
    engine = nullptr;
    canvas->cache = new (fastRam) MaterialCache;
  }
  owner = xTaskGetCurrentTaskHandle();
  if (xTaskCreatePinnedToCore(renderWorker, "motion", 7168, nullptr, 2, &worker, 0) != pdPASS)
    worker = nullptr;
  previous = micros();
}

static void drawGlass(uint32_t phase) {
  engine->prepare(phase);
  for (int y = 0; y < N; y += strip) {
    int h = min(strip, N - y);
    // A single even-aligned window per strip. Never split at the centre:
    // R=233 is odd and CO5300 addresses horizontal pairs of pixels.
    int dy = max(0, max(R - y - h, y - R));
    int cut = (R - engine->rows[dy].stop) & ~1;
    int w = N - 2 * cut;
    uint16_t *out = panel::buffers[panel::front];
    panel::front ^= 1;
    job = {y, h, cut, w, out};
    if (worker) {
      xTaskNotifyGive(worker);
      drawRows(0, 2);
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    } else
      drawRows(0, 1);
    panel::push(cut, y, w, h, out);
  }
  panel::finish();
}

static void black() {
  panel::finish();
  memset(panel::buffers[0], 0, N * strip * 2);
  for (int y = 0; y < N; y += strip)
    panel::push(0, y, N, min(strip, N - y), panel::buffers[0]);
  panel::finish();
}
static void showScene() {
  constexpr int w = lab::W, pad = (N - w) / 2;
  static_assert(pad % 2 == 0 && w % 2 == 0);
  if (page >= 89) {
    canvas->prepareSurface(frames[0], page, uint32_t(pageTime / 1000));
    for (int y = 0; y < w; y += strip) {
      int h = min(strip, w - y);
      uint16_t *out = panel::buffers[panel::front];
      panel::front ^= 1;
      job = {y, h, 0, w, out};
      if (worker) {
        xTaskNotifyGive(worker);
        drawRows(0, 2);
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      } else
        drawRows(0, 1);
      panel::push(pad, y + pad, w, h, out);
    }
    panel::finish();
    return;
  }
  // Core 0 renders into the back buffer as core 1 streams the finished frame.
  int next = shown == 0 ? 1 : 0;
  renderTime = uint32_t(pageTime / 1000);
  target = frames[next];
  bool overlap = worker && shown >= 0;
  if (overlap)
    xTaskNotifyGive(worker);
  else
    canvas->render(target, page, renderTime);
  const uint16_t *image = overlap ? frames[shown] : target;
  for (int y = 0; y < w; y += strip) {
    int h = min(strip, w - y);
    const uint16_t *src = image + y * w;
    uint16_t *dst = panel::buffers[panel::front];
    panel::front ^= 1;
    // Each aligned word carries a pair of pixels. Keep byte shuffling inline.
    typedef uint32_t Pair __attribute__((may_alias));
    const Pair *in = reinterpret_cast<const Pair *>(src);
    Pair *out = reinterpret_cast<Pair *>(dst);
    for (int i = 0; i < h * w / 2; i++) {
      uint32_t p = in[i];
      uint32_t lo = (p & 0x00ff00ffu) << 8, hi = (p >> 8) & 0x00ff00ffu;
      asm("" : "+r"(lo));
      out[i] = lo | hi;
    }
    panel::push(pad, y + pad, w, h, dst);
  }
  panel::finish();
  if (overlap)
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  shown = next;
}
static void selectPage(int id) {
  if (singleScene || !canvas || !awake || lab::indexOf(id) < 0)
    return;
  if ((page == 0) != (id == 0))
    black();
  if (!id && !engine) {
    canvas->cache = nullptr;
    allocateGlass();
  }
  if (id >= 89 && !canvas->cache) {
    engine = nullptr;
    canvas->cache = new (fastRam) MaterialCache;
  }
  shown = -1;
  page = id;
  pageTime = frameCount = pagePeak = total = longest = cycle = lastFrames = lastPeak = worst = 0;
  lastFps = 0;
  previous = micros();
}
static void toggleScreen() {
  panel::finish();
  inputs::gesture.reset();
  if (awake) {
    panel::cmd(0x28);
    awake = false;
  } else {
    if (page) {
      shown = -1;
      showScene();
    } else
      drawGlass((pageTime / 1000) % duration);
    panel::cmd(0x29);
    delay(15);
    panel::cmd(0x51, 0xb0, 1);
    awake = true;
  }
  previous = micros();
}
static void commands() {
  static int digit = -1;
  static uint32_t stamp = 0;
  for (int i = 0; i < 8 && Serial.available(); i++) {
    int ch = Serial.read();
    if (ch >= '0' && ch <= '9') {
      if (digit >= 0 && millis() - stamp < 500) {
        selectPage(digit * 10 + ch - '0');
        digit = -1;
      } else {
        digit = ch - '0';
        stamp = millis();
      }
      continue;
    }
    digit = -1;
    if (ch == '!')
      toggleScreen();
    if (ch == '+' || ch == '-')
      selectPage(lab::step(page, ch == '+' ? 1 : -1));
    if (ch == 'i')
      Serial.printf("page=%d on=%d tp=%d pm=%d pts=%u xy=%d,%d sw=%u key=%u err=%u n=%u us=%llu "
                    "peak=%u stack=%u worker=%u up=%u\n",
                    page, awake, inputs::touch, inputs::key, inputs::points, inputs::px, inputs::py,
                    inputs::swipes, inputs::presses, inputs::errors, frameCount, pageTime, pagePeak,
                    unsigned(uxTaskGetStackHighWaterMark(nullptr)),
                    worker ? unsigned(uxTaskGetStackHighWaterMark(worker)) : 0u,
                    unsigned(millis()));
    if (ch == '?')
      Serial.printf("Glass cycle=%u fps=%.2f n=%u peak_us=%u worst_us=%u t=%u page=%d\n", cycle,
                    lastFps, lastFrames, lastPeak, worst, unsigned(pageTime / 1000), page);
  }
}
void loop() {
  uint32_t ms = millis();
  if (inputs::pressed(ms))
    toggleScreen();
  int d = inputs::direction(ms, awake);
  if (d)
    selectPage(lab::step(page, d));
  commands();
  if (!awake) {
    delay(24);
    return;
  }
  uint32_t now = micros(), interval = now - previous;
  previous = now;
  if (frameCount) {
    pageTime += interval;
    worst = max(worst, interval);
    pagePeak = max(pagePeak, interval);
    longest = max(longest, interval);
  }
  uint32_t periodUs = lab::period[lab::indexOf(page)] * 1000u;
  if (pageTime >= uint64_t(periodUs) * (cycle + 1)) {
    ++cycle;
    lastFrames = total;
    lastPeak = longest;
    lastFps = total * 1000000.f / periodUs;
    total = longest = 0;
  }
  if (page)
    showScene();
  else
    drawGlass((pageTime / 1000) % duration);
  ++total;
  ++frameCount;
  uint32_t elapsed = micros() - now;
  if (elapsed < 19000)
    delay((20000 - elapsed) / 1000);
  else
    delay(1);
}
