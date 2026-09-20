// _ngtcp2_dcidtr_init @ 0x10048698c
__int64 __fastcall ngtcp2_dcidtr_init(__int64 a1)
{
  __int64 result; // x0

  ngtcp2_ringbuf_buf_init(a1, 8, 200, a1 + 48, 0);
  ngtcp2_ringbuf_buf_init(a1 + 1648, 4, 200, a1 + 1696, 0);
  result = ngtcp2_ringbuf_buf_init(a1 + 2496, 2, 200, a1 + 2544, 0);
  *(_QWORD *)(a1 + 3072) = 0;
  return result;
}
