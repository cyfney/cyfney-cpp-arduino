#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/cobs.h"
#include "cyf/log.h"

namespace {
// Compile-time construction + property read
constexpr cyf::cobs::Decoder<8> kConstexprDecoder{};
static_assert(kConstexprDecoder.error() == cyf::cobs::ErrorCode::kNone, "constexpr decoder");

// 260 covers the COBS 254/255 group-boundary cases.
constexpr size_t kMaxPayloadSize = 260;
constexpr size_t kEncodedCapacity = cyf::cobs::MaxEncodedLength(kMaxPayloadSize);

uint8_t g_payload[kMaxPayloadSize];
uint8_t g_encoded[kEncodedCapacity];
cyf::cobs::Decoder<kMaxPayloadSize> g_decoder;

/** Destination buffer for the callback: pointer, capacity, and accumulated length, passed via context. */
struct OutputBuffer {
  uint8_t* data;
  size_t capacity;
  size_t size;
};

void AppendBytes(const uint8_t* bytes, size_t length, void* context) {
  OutputBuffer* out = static_cast<OutputBuffer*>(context);
  if ((out == nullptr) || (out->data == nullptr)) {
    return;
  }
  for (size_t i = 0; i < length; ++i) {
    if (out->size >= out->capacity) {
      return;
    }
    out->data[out->size++] = bytes[i];
  }
}
}  // namespace

/**
 * Encode + decode round-trip check:
 *  - Encoded body must not contain 0x00, and must end with the 0x00 delimiter
 *  - Decoder should emit exactly one frame with identical content
 */
bool CheckRoundTrip(const uint8_t* data, size_t length, const char* name) {
  const size_t encoded_size = cyf::cobs::Encode(data, length, g_encoded, sizeof(g_encoded));
  if (encoded_size == 0) {
    CLOGE("FAIL %s: encode returned 0 (len=%u)", name, (unsigned)length);
    return false;
  }
  if (g_encoded[encoded_size - 1] != 0) {
    CLOGE("FAIL %s: missing delimiter (len=%u)", name, (unsigned)length);
    return false;
  }
  for (size_t i = 0; i + 1 < encoded_size; ++i) {
    if (g_encoded[i] == 0) {
      CLOGE("FAIL %s: zero inside encoded body (len=%u)", name, (unsigned)length);
      return false;
    }
  }

  g_decoder.reset_error();
  size_t frame_count = 0;
  const uint8_t* decoded_data = nullptr;
  size_t decoded_length = 0;
  for (size_t i = 0; i < encoded_size; ++i) {
    const cyf::BufferView view = g_decoder.Decode(g_encoded[i]);
    if (view.data() != nullptr) {
      ++frame_count;
      decoded_data = view.data();
      decoded_length = view.size();
    }
  }

  if ((frame_count != 1) || (decoded_length != length) || ((length > 0) && (memcmp(data, decoded_data, decoded_length) != 0))) {
    CLOGE("FAIL %s: frames=%u len=%u/%u", name, (unsigned)frame_count, (unsigned)decoded_length, (unsigned)length);
    return false;
  }
  return true;
}

void FillPattern(uint8_t* data, size_t length, int pattern) {
  for (size_t i = 0; i < length; ++i) {
    switch (pattern) {
      case 0:
        data[i] = 0;
        break;
      case 1:
        data[i] = 1;
        break;
      case 2:
        data[i] = (i % 2 == 0) ? 0 : 0xAB;
        break;
      case 3:
        data[i] = (i % 254 == 253) ? 0 : 0x5A;
        break;
      default:
        data[i] = static_cast<uint8_t>(random(256));
        break;
    }
  }
}

bool RunSuite() {
  static const char* const kPatternNames[] = {"zeros", "ones", "alternating", "zero-every-254", "random"};
  const size_t lengths[] = {0, 1, 2, 3, 10, 253, 254, 255, 256, kMaxPayloadSize};
  size_t passed = 0;
  size_t failed = 0;

  for (size_t li = 0; li < sizeof(lengths) / sizeof(lengths[0]); ++li) {
    const size_t length = lengths[li];
    for (int pattern = 0; pattern < 5; ++pattern) {
      FillPattern(g_payload, length, pattern);
      if (CheckRoundTrip(g_payload, length, kPatternNames[pattern])) {
        ++passed;
      } else {
        ++failed;
      }
    }
  }

  // Template overload (stack FixedBuffer) must match the buffer overload.
  {
    uint8_t data[4] = {0x01, 0x00, 0xFF, 0x02};
    const auto fixed = cyf::cobs::Encode<kMaxPayloadSize>(data, sizeof(data));
    if (fixed.size() == 0) {
      CLOGE("FAIL FixedBuffer overload");
      ++failed;
    } else {
      cyf::cobs::Decoder<kMaxPayloadSize> decoder;
      size_t frames = 0;
      for (size_t i = 0; i < fixed.size(); ++i) {
        if (decoder.Decode(fixed[i]).data() != nullptr) {
          ++frames;
        }
      }
      if (frames == 1) {
        ++passed;
      } else {
        CLOGE("FAIL FixedBuffer round-trip");
        ++failed;
      }
    }
  }

  // Callback overload must match the buffer overload byte for byte and decode back correctly.
  {
    const uint8_t data[5] = {0x01, 0x00, 0xFF, 0x02, 0x00};
    uint8_t via_buffer[kEncodedCapacity];
    uint8_t via_callback[kEncodedCapacity];
    const size_t buffer_size = cyf::cobs::Encode(data, sizeof(data), via_buffer, sizeof(via_buffer));

    OutputBuffer out = {via_callback, sizeof(via_callback), 0};
    cyf::cobs::Encode(data, sizeof(data), AppendBytes, &out);

    if ((buffer_size == 0) || (out.size != buffer_size) || (memcmp(via_buffer, via_callback, buffer_size) != 0)) {
      CLOGE("FAIL callback overload: cb=%u buf=%u", (unsigned)out.size, (unsigned)buffer_size);
      ++failed;
    } else {
      cyf::cobs::Decoder<kMaxPayloadSize> decoder;
      size_t frames = 0;
      for (size_t i = 0; i < out.size; ++i) {
        if (decoder.Decode(via_callback[i]).data() != nullptr) {
          ++frames;
        }
      }
      if (frames == 1) {
        ++passed;
      } else {
        CLOGE("FAIL callback round-trip");
        ++failed;
      }
    }

    // A null write callback must produce no output and must not crash.
    {
      OutputBuffer untouched = {via_callback, sizeof(via_callback), 0};
      cyf::cobs::Encode(data, sizeof(data), nullptr, &untouched);
      if (untouched.size == 0) {
        ++passed;
      } else {
        CLOGE("FAIL null callback");
        ++failed;
      }
    }
  }

  // Truncated frames must be discarded: omit the last data byte, then send the delimiter.
  {
    const uint8_t data[3] = {0x11, 0x22, 0x33};
    const size_t n = cyf::cobs::Encode(data, sizeof(data), g_encoded, sizeof(g_encoded));
    cyf::cobs::Decoder<kMaxPayloadSize> decoder;
    size_t frames = 0;
    for (size_t i = 0; i + 2 < n; ++i) {
      if (decoder.Decode(g_encoded[i]).data() != nullptr) {
        ++frames;
      }
    }
    if (decoder.Decode(0).data() != nullptr) {
      ++frames;
    }
    if (frames == 0) {
      ++passed;
    } else {
      CLOGE("FAIL truncated frame accepted");
      ++failed;
    }
    if (decoder.error() == cyf::cobs::ErrorCode::kTruncatedFrame) {
      ++passed;
    } else {
      CLOGE("FAIL truncated error code");
      ++failed;
    }
    // Error persists until reset_error(); idle delimiters do not clear it.
    decoder.Decode(0);
    if (decoder.error() == cyf::cobs::ErrorCode::kTruncatedFrame) {
      ++passed;
    } else {
      CLOGE("FAIL idle cleared error");
      ++failed;
    }
    decoder.reset_error();
    if (decoder.error() == cyf::cobs::ErrorCode::kNone) {
      ++passed;
    } else {
      CLOGE("FAIL reset_error did not clear error");
      ++failed;
    }
  }

  // Payload exceeding MaxPayloadSize reports kBufferOverflow; a later valid frame clears it.
  {
    const uint8_t data[3] = {0x11, 0x22, 0x33};
    uint8_t small_frame[8];
    const size_t n = cyf::cobs::Encode(data, sizeof(data), small_frame, sizeof(small_frame));
    cyf::cobs::Decoder<2> decoder;  // holds at most 2 bytes
    for (size_t i = 0; i < n; ++i) {
      decoder.Decode(small_frame[i]);
    }
    if (decoder.error() == cyf::cobs::ErrorCode::kBufferOverflow) {
      ++passed;
    } else {
      CLOGE("FAIL overflow error code");
      ++failed;
    }

    const uint8_t ok[1] = {0x42};
    uint8_t ok_frame[4];
    const size_t m = cyf::cobs::Encode(ok, sizeof(ok), ok_frame, sizeof(ok_frame));
    bool matched = false;
    for (size_t i = 0; i < m; ++i) {
      const cyf::BufferView v = decoder.Decode(ok_frame[i]);
      if ((v.data() != nullptr) && (v.size() == 1) && (v.data()[0] == 0x42)) {
        matched = true;
      }
    }
    if (matched && (decoder.error() == cyf::cobs::ErrorCode::kNone)) {
      ++passed;
    } else {
      CLOGE("FAIL recovery after overflow");
      ++failed;
    }
  }

  // reset_error() clears the error without discarding a partial frame.
  {
    const uint8_t data[3] = {0x11, 0x22, 0x33};
    uint8_t buf[8];
    const size_t n = cyf::cobs::Encode(data, sizeof(data), buf, sizeof(buf));
    cyf::cobs::Decoder<kMaxPayloadSize> decoder;
    decoder.Decode(buf[0]);  // code byte
    decoder.Decode(buf[1]);  // first data byte, frame in progress
    decoder.reset_error();
    bool matched = false;
    for (size_t i = 2; i < n; ++i) {
      const cyf::BufferView v = decoder.Decode(buf[i]);
      if ((v.data() != nullptr) && (v.size() == sizeof(data)) && (memcmp(v.data(), data, sizeof(data)) == 0)) {
        matched = true;
      }
    }
    if (matched && (decoder.error() == cyf::cobs::ErrorCode::kNone)) {
      ++passed;
    } else {
      CLOGE("FAIL reset_error dropped partial frame");
      ++failed;
    }
  }

  // Two back-to-back frames + idle delimiters: one frame per payload, none for idle delimiters.
  {
    const uint8_t a[3] = {0x01, 0x00, 0x02};
    const uint8_t b[1] = {0x00};
    uint8_t ea[8];
    uint8_t eb[8];
    const size_t la = cyf::cobs::Encode(a, sizeof(a), ea, sizeof(ea));
    const size_t lb = cyf::cobs::Encode(b, sizeof(b), eb, sizeof(eb));
    cyf::cobs::Decoder<kMaxPayloadSize> decoder;
    size_t frames = 0;
    uint8_t last = 0xFF;
    size_t last_length = 0;
    const uint8_t idle[3] = {0, 0, 0};
    for (size_t i = 0; i < sizeof(idle); ++i) {
      if (decoder.Decode(idle[i]).data() != nullptr) {
        ++frames;
      }
    }
    for (size_t i = 0; i < la; ++i) {
      const cyf::BufferView v = decoder.Decode(ea[i]);
      if (v.data() != nullptr) {
        ++frames;
        last = v.data()[0];
        last_length = v.size();
      }
    }
    for (size_t i = 0; i < lb; ++i) {
      const cyf::BufferView v = decoder.Decode(eb[i]);
      if (v.data() != nullptr) {
        ++frames;
        last = v.data()[0];
        last_length = v.size();
      }
    }
    if ((frames == 2) && (last == 0) && (last_length == 1)) {
      ++passed;
    } else {
      CLOGE("FAIL multi-frame: frames=%u", (unsigned)frames);
      ++failed;
    }
  }

  // === Corrupted streams: bad frames discarded, next valid frame decodes ===
  {
    const uint8_t good[3] = {0x11, 0x22, 0x33};
    uint8_t good_frame[8];
    const size_t good_len = cyf::cobs::Encode(good, sizeof(good), good_frame, sizeof(good_frame));

    // Helper: feed corrupted bytes followed by a valid frame, which must decode exactly once.
    auto resync = [&](const uint8_t* bad, size_t bad_len, const char* name) {
      cyf::cobs::Decoder<32> decoder;
      for (size_t i = 0; i < bad_len; ++i) decoder.Decode(bad[i]);
      size_t frames = 0;
      bool matched = false;
      for (size_t i = 0; i < good_len; ++i) {
        const cyf::BufferView v = decoder.Decode(good_frame[i]);
        if (v.data() != nullptr) {
          ++frames;
          matched = (v.size() == sizeof(good)) && (memcmp(v.data(), good, sizeof(good)) == 0);
        }
      }
      if ((frames == 1) && matched && (decoder.error() == cyf::cobs::ErrorCode::kNone)) {
        ++passed;
      } else {
        CLOGE("FAIL resync %s: frames=%u", name, (unsigned)frames);
        ++failed;
      }
    };

    const uint8_t truncated[] = {0x04, 0x11, 0x22, 0x00};
    resync(truncated, sizeof(truncated), "truncated");
    const uint8_t injected[] = {0x04, 0x11, 0x00, 0x33, 0x00};
    resync(injected, sizeof(injected), "injected-delim");
    const uint8_t big_code[] = {0xFF, 0x11, 0x22, 0x33, 0x00};
    resync(big_code, sizeof(big_code), "oversized-code");
    const uint8_t small_code[] = {0x02, 0x11, 0x22, 0x33, 0x00};
    resync(small_code, sizeof(small_code), "undersized-code");
    const uint8_t garbage[] = {0x7F, 0x01, 0x02, 0xDE, 0xAD, 0x00};
    resync(garbage, sizeof(garbage), "leading-garbage");
    const uint8_t repeated[] = {0x04, 0x11, 0x00, 0xFF, 0xAA, 0x00};
    resync(repeated, sizeof(repeated), "repeated");
  }

  return (failed == 0);
}

void setup() {
  Serial.begin(115200);
  randomSeed(analogRead(0));
  CLOGI("COBS self-test");
}

void loop() {
  if (RunSuite()) {
    CLOGI("PASS");
  } else {
    CLOGE("FAIL");
  }
  delay(2000);
}
