// _nghttp3_ringbuf_pop_front @ 0x10046c4dc
_QWORD *__fastcall nghttp3_ringbuf_pop_front(_QWORD *result)
{
  __int64 v1; // x9

  v1 = result[5] - 1LL;
  result[4] = (result[2] - 1LL) & (result[4] + 1LL);
  result[5] = v1;
  return result;
}
