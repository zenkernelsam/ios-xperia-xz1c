// _ngtcp2_buf_init @ 0x100471654
_QWORD *__fastcall ngtcp2_buf_init(_QWORD *result, __int64 a2, __int64 a3)
{
  *result = a2;
  result[1] = a2 + a3;
  result[2] = a2;
  result[3] = a2;
  return result;
}
