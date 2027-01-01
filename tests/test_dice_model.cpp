#include "dice_model.h"

#include <cassert>
#include <cstdio>

namespace {

using app::DiceModel;
using app::Snapshot;

constexpr uint32_t kPixelId = 0x12345678;
constexpr uint32_t kModernFirmware = 1750000000U;

pixels::Advertisement MakeAdvert(pixels::RollState state, uint8_t face_index) {
  pixels::Advertisement advert;
  advert.pixel_id = kPixelId;
  advert.firmware_timestamp = kModernFirmware;
  advert.die_type = pixels::DieType::kD20;
  advert.led_count = 20;
  advert.roll_state = state;
  advert.face_index = face_index;
  advert.battery_percent = 80;
  advert.has_identity = true;
  advert.has_status = true;
  return advert;
}

DiceModel PairedModel(uint64_t *now_ms) {
  DiceModel model;
  model.Ingest(MakeAdvert(pixels::RollState::kOnFace, 4), *now_ms);
  assert(model.Pair(kPixelId));
  *now_ms += 100;
  return model;
}

void Feed(DiceModel *model, uint64_t *now_ms, pixels::RollState state,
          uint8_t face_index) {
  model->Ingest(MakeAdvert(state, face_index), *now_ms);
  *now_ms += 100;
}

void TestRollCountedOnce() {
  uint64_t now_ms = 1000;
  DiceModel model = PairedModel(&now_ms);
  Feed(&model, &now_ms, pixels::RollState::kHandling, 4);
  Feed(&model, &now_ms, pixels::RollState::kRolling, 9);
  Feed(&model, &now_ms, pixels::RollState::kRolled, 14);
  // The die keeps advertising the same settled roll.
  Feed(&model, &now_ms, pixels::RollState::kRolled, 14);
  Feed(&model, &now_ms, pixels::RollState::kRolled, 14);
  const Snapshot snapshot = model.GetSnapshot(now_ms);
  assert(snapshot.aggregate_roll_count == 1);
  assert(snapshot.aggregate_value == 15);
  assert(snapshot.dice[0].last_roll == 15);
}

void TestHandlingThenOnFaceIsNotARoll() {
  uint64_t now_ms = 1000;
  DiceModel model = PairedModel(&now_ms);
  Feed(&model, &now_ms, pixels::RollState::kRolling, 2);
  Feed(&model, &now_ms, pixels::RollState::kRolled, 7);
  assert(model.GetSnapshot(now_ms).aggregate_roll_count == 1);

  // Picking the die up, fidgeting and putting it down on a new face: the
  // firmware reports OnFace rather than Rolled, so nothing is added.
  Feed(&model, &now_ms, pixels::RollState::kHandling, 7);
  Feed(&model, &now_ms, pixels::RollState::kOnFace, 11);
  Feed(&model, &now_ms, pixels::RollState::kHandling, 11);
  Feed(&model, &now_ms, pixels::RollState::kCrooked, 3);
  Feed(&model, &now_ms, pixels::RollState::kOnFace, 19);
  const Snapshot snapshot = model.GetSnapshot(now_ms);
  assert(snapshot.aggregate_roll_count == 1);
  assert(snapshot.aggregate_value == 8);
  // The tile still shows whichever face is up, it just is not counted.
  assert(snapshot.dice[0].last_roll == 20);
}

void TestBackToBackRollsWithMissedTransition() {
  uint64_t now_ms = 1000;
  DiceModel model = PairedModel(&now_ms);
  Feed(&model, &now_ms, pixels::RollState::kRolling, 1);
  Feed(&model, &now_ms, pixels::RollState::kRolled, 5);
  // Intermediate handling/rolling packets lost; only the new Rolled seen.
  Feed(&model, &now_ms, pixels::RollState::kRolled, 12);
  const Snapshot snapshot = model.GetSnapshot(now_ms);
  assert(snapshot.aggregate_roll_count == 2);
  assert(snapshot.aggregate_value == 6 + 13);
}

void TestInitialRolledStateIsNotCounted() {
  uint64_t now_ms = 1000;
  DiceModel model;
  // A die that was already sitting on a Rolled face when the hub booted.
  model.Ingest(MakeAdvert(pixels::RollState::kRolled, 6), now_ms);
  assert(model.Pair(kPixelId));
  now_ms += 100;
  Feed(&model, &now_ms, pixels::RollState::kRolled, 6);
  const Snapshot snapshot = model.GetSnapshot(now_ms);
  assert(snapshot.aggregate_roll_count == 0);
  assert(snapshot.dice[0].has_roll);
  assert(snapshot.dice[0].last_roll == 7);
}

} // namespace

int main() {
  TestRollCountedOnce();
  TestHandlingThenOnFaceIsNotARoll();
  TestBackToBackRollsWithMissedTransition();
  TestInitialRolledStateIsNotCounted();
  std::puts("dice model tests passed");
  return 0;
}
