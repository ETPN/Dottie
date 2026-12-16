#pragma once

#include <cstddef>
#include <cstdint>

#include "PersonalityEngine.h"

namespace GifSlot {

constexpr size_t kSlotCount = 10;

const char* slotName(size_t index);
bool isValidSlotName(const char* name);
bool isValidPackId(const char* packId);
bool isValidGifHeader(const uint8_t* data, size_t len);
const char* primarySlotFor(ReactionState state, IdleMood mood);
void formatGifPath(const char* slot, char* out, size_t outSize);
void formatPackGifPath(const char* packId, const char* slot, char* out, size_t outSize);

}  // namespace GifSlot
