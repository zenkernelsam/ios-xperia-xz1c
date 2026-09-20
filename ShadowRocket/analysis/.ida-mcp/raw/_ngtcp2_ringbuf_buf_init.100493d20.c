// _ngtcp2_ringbuf_buf_init @ 0x100493d20
_QWORD *__fastcall ngtcp2_ringbuf_buf_init(_QWORD *result, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  if ( (a2 ^ (unsigned __int64)(a2 - 1)) <= a2 - 1 )
    sub_10052B6B0(result, a2);
  *result = a4;
  result[1] = a5;
  result[2] = a2 - 1;
  result[3] = a3;
  result[4] = 0;
  result[5] = 0;
  return result;
}
