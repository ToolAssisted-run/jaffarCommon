#pragma once

/**
 * @file contiguous.hpp
 * @brief Contains the contiguous data serializer
 */

#include "../exceptions.hpp"
#include "base.hpp"
#include <limits>
#include <string.h>

namespace jaffarCommon
{

namespace serializer
{

/**
 * The contiguous serialization class assumes that both the input elements and output buffers are contiguous and
 * haven't been through any compression.
 */
class Contiguous final : public serializer::Base
{
public:
  /**
   * Default constructor for the contiguous serializer class
   *
   * @param[in] outputDataBuffer The output buffer onto which to write the output data
   * @param[in] outputDataBufferSize The size of the output buffer (not to be exceeded)
   */
  Contiguous(void* __restrict outputDataBuffer = nullptr, const size_t outputDataBufferSize = std::numeric_limits<uint32_t>::max())
      : serializer::Base(outputDataBuffer, outputDataBufferSize)
  {
  }

  ~Contiguous() = default;

  __JAFFAR_COMMON_INLINE__ void pushContiguous(const void* const __restrict inputDataBuffer = nullptr, const size_t inputDataSize = 0) override
  {
    // Making sure we do not exceed the maximum size estipulated
    if (_outputDataBufferPos + inputDataSize > _outputDataBufferSize)
      JAFFAR_THROW_RUNTIME("Maximum output data position (%lu) reached before contiguous serialization from pos (%lu) and input size (%lu)", _outputDataBufferSize,
                           _outputDataBufferPos, inputDataSize);

    // Only perform memcpy if the output block is not null
    if (_outputDataBuffer != nullptr && inputDataBuffer != nullptr) memcpy(&_outputDataBuffer[_outputDataBufferPos], inputDataBuffer, inputDataSize);

    // Moving output data pointer position
    _outputDataBufferPos += inputDataSize;
  }

  __JAFFAR_COMMON_INLINE__ void push(const void* const __restrict inputDataBuffer, const size_t inputDataSize) override { pushContiguous(inputDataBuffer, inputDataSize); }

  /**
   * Reserves contiguous output bytes in the underlying contiguous buffer.
   *
   * @param[in] size Number of bytes to reserve.
   * @return Pointer to the reserved region, or nullptr when probing size on a null buffer.
   */
  __JAFFAR_COMMON_INLINE__ void* reserveContiguous(const size_t size) override
  {
    if (_outputDataBufferPos + size > _outputDataBufferSize)
      JAFFAR_THROW_RUNTIME("Maximum output data position (%lu) reached before contiguous reservation from pos (%lu) and size (%lu)", _outputDataBufferSize,
                           _outputDataBufferPos, size);
    if (_outputDataBuffer == nullptr) return nullptr;
    void* ptr = &_outputDataBuffer[_outputDataBufferPos];
    _outputDataBufferPos += size;
    return ptr;
  }
};

} // namespace serializer

} // namespace jaffarCommon