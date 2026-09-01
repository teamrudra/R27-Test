#include "en_dc.h"
#include <stdlib.h>

#ifndef FALSE
#define FALSE (0)
#endif
#ifndef TRUE
#define TRUE (!FALSE)
#endif

/* Encode */
encode_result frame_encode(void *dst_buf_ptr, size_t dst_buf_len,
                           const void *src_ptr, size_t src_len) {
  encode_result result = {0u, ENCODE_OK};
  const uint8_t *src_read_ptr = src_ptr;
  uint8_t *dst_buf_start_ptr = dst_buf_ptr;
  uint8_t *dst_write_ptr = dst_buf_ptr;
  size_t code_index = 0u;
  uint8_t code = 1u;

  /*
   * COBS uses a leading code byte for every run of non-zero bytes.  The
   * original loop was bounded by an uninitialised length and wrote through an
   * undeclared pointer; keep the same interface, but make each access checked.
   */
  if ((dst_buf_ptr == NULL) || (src_ptr == NULL)) {
    result.status = ENCODE_NULL_POINTER;
    return result;
  }
  if (dst_buf_len == 0u) {
    result.status = ENCODE_OUT_BUFFER_OVERFLOW;
    return result;
  }
  *dst_write_ptr++ = 0u;
  for (size_t i = 0u; i < src_len; ++i) {
    if (src_read_ptr[i] == 0u) {
      dst_buf_start_ptr[code_index] = code;
      code_index = (size_t)(dst_write_ptr - dst_buf_start_ptr);
      if (code_index >= dst_buf_len) { result.status = ENCODE_OUT_BUFFER_OVERFLOW; result.out_len = code_index; return result; }
      *dst_write_ptr++ = 0u;
      code = 1u;
    } else {
      if ((size_t)(dst_write_ptr - dst_buf_start_ptr) >= dst_buf_len) { result.status = ENCODE_OUT_BUFFER_OVERFLOW; result.out_len = (size_t)(dst_write_ptr - dst_buf_start_ptr); return result; }
      *dst_write_ptr++ = src_read_ptr[i];
      if (++code == 0xffu) {
        dst_buf_start_ptr[code_index] = code;
        code_index = (size_t)(dst_write_ptr - dst_buf_start_ptr);
        if (code_index >= dst_buf_len) { result.status = ENCODE_OUT_BUFFER_OVERFLOW; result.out_len = code_index; return result; }
        *dst_write_ptr++ = 0u;
        code = 1u;
      }
    }
  }
  dst_buf_start_ptr[code_index] = code;
  result.out_len = (size_t)(dst_write_ptr - dst_buf_start_ptr);
  return result;
}

/* Decode */
decode_result frame_decode(void *dst_buf_ptr, size_t dst_buf_len,
                           const void *src_ptr, size_t src_len) {
  decode_result result = {0u, DECODE_OK};
  const uint8_t *src_read_ptr = src_ptr;
  uint8_t *dst_buf_start_ptr = dst_buf_ptr;
  uint8_t *dst_write_ptr = dst_buf_ptr;

  if ((dst_buf_ptr == NULL) || (src_ptr == NULL)) { result.status = DECODE_NULL_POINTER; return result; }
  for (size_t index = 0u; index < src_len;) {
    uint8_t len_code = src_read_ptr[index++];
    if (len_code == 0u) { result.status |= DECODE_ZERO_BYTE_IN_INPUT; break; }
    size_t data_length = (size_t)len_code - 1u;
    if (data_length > src_len - index) { result.status |= DECODE_INPUT_TOO_SHORT; break; }
    if (data_length > dst_buf_len - (size_t)(dst_write_ptr - dst_buf_start_ptr)) { result.status |= DECODE_OUT_BUFFER_OVERFLOW; break; }
    for (size_t i = 0u; i < data_length; ++i) {
      if (src_read_ptr[index] == 0u) { result.status |= DECODE_ZERO_BYTE_IN_INPUT; result.out_len = (size_t)(dst_write_ptr - dst_buf_start_ptr); return result; }
      *dst_write_ptr++ = src_read_ptr[index++];
    }
    if (len_code != 0xffu && index < src_len) {
      if ((size_t)(dst_write_ptr - dst_buf_start_ptr) >= dst_buf_len) { result.status |= DECODE_OUT_BUFFER_OVERFLOW; break; }
      *dst_write_ptr++ = 0u;
    }
  }
  result.out_len = (size_t)(dst_write_ptr - dst_buf_start_ptr);
  return result;
}
