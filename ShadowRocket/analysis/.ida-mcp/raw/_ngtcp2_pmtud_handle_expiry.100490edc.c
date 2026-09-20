// _ngtcp2_pmtud_handle_expiry @ 0x100490edc
_QWORD *__fastcall ngtcp2_pmtud_handle_expiry(_QWORD *result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8

  if ( result[3] <= a2 )
  {
    result[3] = -1;
    if ( result[2] >= 3u )
    {
      v2 = result[7];
      if ( v2 >= *(unsigned __int16 *)(result[8] + 2LL * result[1]) )
        v2 = *(unsigned __int16 *)(result[8] + 2LL * result[1]);
      result[7] = v2;
      return (_QWORD *)sub_100490E4C();
    }
  }
  return result;
}
