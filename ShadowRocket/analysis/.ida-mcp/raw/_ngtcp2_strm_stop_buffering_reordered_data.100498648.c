// _ngtcp2_strm_stop_buffering_reordered_data @ 0x100498648
_QWORD *__fastcall ngtcp2_strm_stop_buffering_reordered_data(_QWORD *result)
{
  int v1; // w8

  v1 = *((_DWORD *)result + 50);
  if ( (v1 & 0x2000) == 0 )
  {
    *((_DWORD *)result + 50) = v1 | 0x2000;
    result = (_QWORD *)result[14];
    if ( result )
      return ngtcp2_rob_discard_data((__int64)result);
  }
  return result;
}
