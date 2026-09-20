// _ngtcp2_range_cut @ 0x100493c38
_QWORD *__fastcall ngtcp2_range_cut(_QWORD *result, _QWORD *a2, _QWORD *a3, __int64 *a4)
{
  __int64 v4; // x9
  __int64 v5; // x9

  v4 = *a4;
  *result = *a3;
  result[1] = v4;
  v5 = a3[1];
  *a2 = a4[1];
  a2[1] = v5;
  return result;
}
