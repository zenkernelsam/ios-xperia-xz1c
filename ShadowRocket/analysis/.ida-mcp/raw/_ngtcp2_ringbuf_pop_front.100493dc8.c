// _ngtcp2_ringbuf_pop_front @ 0x100493dc8
_QWORD *__fastcall ngtcp2_ringbuf_pop_front(_QWORD *result)
{
  __int64 v1; // x9

  v1 = result[5] - 1LL;
  result[4] = (result[4] + 1LL) & result[2];
  result[5] = v1;
  return result;
}
