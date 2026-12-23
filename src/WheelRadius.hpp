#pragma once
// Tyre radius of each car style in metres. The models are built to it and a rolling wheel turns by distance over it.
#include <cstdint>
#include <iterator>
namespace pearl {
constexpr float kWheelRadius[] = {0.335f, 0.395f, 0.34f, 0.32f, 0.405f, 0.30f, 0.375f, 0.345f};
constexpr float wheelRadius(uint32_t style) { return kWheelRadius[style % std::size(kWheelRadius)]; }
}
