// metrohash128.h
//
// Copyright 2015-2018 J. Andrew Rogers
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef METROHASH_METROHASH_128_H
#define METROHASH_METROHASH_128_H

#include <stdint.h>
#include <string.h>
#include <type_traits>
#include <utility>
#include "platform.h"

typedef std::pair<uint64_t, uint64_t> _uint128_t;

class MetroHash128
{
public:
    static const uint32_t bits = 128;

    // Constructor initializes the same as Initialize()
    inline MetroHash128(const uint64_t seed=0)
    {
        Initialize(seed);
    }

    // Initializes internal state for new hash with optional seed
    inline void Initialize(const uint64_t seed=0)
    {
        state.v[0] = (static_cast<uint64_t>(seed) - k0) * k3;
        state.v[1] = (static_cast<uint64_t>(seed) + k1) * k2;
        state.v[2] = (static_cast<uint64_t>(seed) + k0) * k2;
        state.v[3] = (static_cast<uint64_t>(seed) - k1) * k3;
        bytes = 0;
    }

    // Update the hash state with a string of bytes. If the length
    // is sufficiently long, the implementation switches to a bulk
    // hashing algorithm directly on the argument buffer for speed.
    inline void Update(const void* buffer, const uint64_t length) {
      Update(reinterpret_cast<const uint8_t*>(buffer), length);
    }

    inline void Update(const uint8_t* buffer, const uint64_t length)
    {
        const uint8_t * ptr = buffer;
        const uint8_t * const end = ptr + length;

        const uint64_t rem = bytes & 31;
        if (rem + length < 32)
        {
            memcpy(input.b + rem, ptr, static_cast<size_t>(length));
            bytes += length;
            return;
        }

        // input buffer may be partially filled
        if (rem)
        {
            const uint64_t fill = 32 - rem;
            memcpy(input.b + rem, ptr, static_cast<size_t>(fill));
            ptr   += fill;
            bytes += fill;

            // process full input buffer
            state.v[0] += read_u64(&input.b[ 0]) * k0; state.v[0] = rotate_right(state.v[0],29) + state.v[2];
            state.v[1] += read_u64(&input.b[ 8]) * k1; state.v[1] = rotate_right(state.v[1],29) + state.v[3];
            state.v[2] += read_u64(&input.b[16]) * k2; state.v[2] = rotate_right(state.v[2],29) + state.v[0];
            state.v[3] += read_u64(&input.b[24]) * k3; state.v[3] = rotate_right(state.v[3],29) + state.v[1];
        }

        // bulk update
        bytes += static_cast<uint64_t>(end - ptr);
        while ((end - ptr) >= 32)
        {
            // process directly from the source, bypassing the input buffer
            state.v[0] += read_u64(ptr) * k0; ptr += 8; state.v[0] = rotate_right(state.v[0],29) + state.v[2];
            state.v[1] += read_u64(ptr) * k1; ptr += 8; state.v[1] = rotate_right(state.v[1],29) + state.v[3];
            state.v[2] += read_u64(ptr) * k2; ptr += 8; state.v[2] = rotate_right(state.v[2],29) + state.v[0];
            state.v[3] += read_u64(ptr) * k3; ptr += 8; state.v[3] = rotate_right(state.v[3],29) + state.v[1];
        }

        // store remaining bytes in input buffer
        if (ptr < end)
            memcpy(input.b, ptr, static_cast<size_t>(end - ptr));
    }

    template <class T>
    inline void Update(const T& x) {
      if constexpr (std::is_trivially_copyable_v<T> && sizeof(T) <= 8)
      {
          const uint64_t rem = bytes & 31;
          if (rem + sizeof(T) < 32)
          {
              memcpy(input.b + rem, &x, sizeof(T));
              bytes += sizeof(T);
              return;
          }
      }
      Update(reinterpret_cast<const uint8_t*>(&x), sizeof(x));
    }

    // Constructs the final hash and writes it to the argument buffer.
    // After a hash is finalized, this instance must be Initialized()-ed
    // again or the behavior of Update() and Finalize() is undefined.
    inline void Finalize(uint8_t * const hash)
    {
        // finalize bulk loop, if used
        if (bytes >= 32)
        {
            state.v[2] ^= rotate_right(((state.v[0] + state.v[3]) * k0) + state.v[1], 21) * k1;
            state.v[3] ^= rotate_right(((state.v[1] + state.v[2]) * k1) + state.v[0], 21) * k0;
            state.v[0] ^= rotate_right(((state.v[0] + state.v[2]) * k0) + state.v[3], 21) * k1;
            state.v[1] ^= rotate_right(((state.v[1] + state.v[3]) * k1) + state.v[2], 21) * k0;
        }

        // process any bytes remaining in the input buffer
        const uint8_t * ptr = reinterpret_cast<const uint8_t*>(input.b);
        const uint8_t * const end = ptr + (bytes & 31);

        if ((end - ptr) >= 16)
        {
            state.v[0] += read_u64(ptr) * k2; ptr += 8; state.v[0] = rotate_right(state.v[0],33) * k3;
            state.v[1] += read_u64(ptr) * k2; ptr += 8; state.v[1] = rotate_right(state.v[1],33) * k3;
            state.v[0] ^= rotate_right((state.v[0] * k2) + state.v[1], 45) * k1;
            state.v[1] ^= rotate_right((state.v[1] * k3) + state.v[0], 45) * k0;
        }

        if ((end - ptr) >= 8)
        {
            state.v[0] += read_u64(ptr) * k2; ptr += 8; state.v[0] = rotate_right(state.v[0],33) * k3;
            state.v[0] ^= rotate_right((state.v[0] * k2) + state.v[1], 27) * k1;
        }

        if ((end - ptr) >= 4)
        {
            state.v[1] += read_u32(ptr) * k2; ptr += 4; state.v[1] = rotate_right(state.v[1],33) * k3;
            state.v[1] ^= rotate_right((state.v[1] * k3) + state.v[0], 46) * k0;
        }

        if ((end - ptr) >= 2)
        {
            state.v[0] += read_u16(ptr) * k2; ptr += 2; state.v[0] = rotate_right(state.v[0],33) * k3;
            state.v[0] ^= rotate_right((state.v[0] * k2) + state.v[1], 22) * k1;
        }

        if ((end - ptr) >= 1)
        {
            state.v[1] += read_u8 (ptr) * k2; state.v[1] = rotate_right(state.v[1],33) * k3;
            state.v[1] ^= rotate_right((state.v[1] * k3) + state.v[0], 58) * k0;
        }

        state.v[0] += rotate_right((state.v[0] * k0) + state.v[1], 13);
        state.v[1] += rotate_right((state.v[1] * k1) + state.v[0], 37);
        state.v[0] += rotate_right((state.v[0] * k2) + state.v[1], 13);
        state.v[1] += rotate_right((state.v[1] * k3) + state.v[0], 37);

        bytes = 0;

        memcpy(hash, state.v, 16);
    }

    // A non-incremental function implementation. This can be significantly
    // faster than the incremental implementation for some usage patterns.
    static void Hash(const uint8_t * buffer, const uint64_t length, uint8_t * const hash, const uint64_t seed=0);

    // Does implementation correctly execute test vectors?
    static bool ImplementationVerified();

    // test vectors -- Hash(test_string, seed=0) => test_seed_0
    static const char * test_string;
    static const uint8_t test_seed_0[16];
    static const uint8_t test_seed_1[16];

private:
    static const uint64_t k0 = 0xC83A91E1;
    static const uint64_t k1 = 0x8648DBDB;
    static const uint64_t k2 = 0x7BDEC03B;
    static const uint64_t k3 = 0x2F5870A5;

    struct { uint64_t v[4]; } state;
    struct { uint8_t b[32]; } input;
    uint64_t bytes;
};


// Legacy 128-bit hash functions -- do not use
void metrohash128_1(const uint8_t * key, uint64_t len, uint32_t seed, uint8_t * out);
void metrohash128_2(const uint8_t * key, uint64_t len, uint32_t seed, uint8_t * out);


#endif // #ifndef METROHASH_METROHASH_128_H
