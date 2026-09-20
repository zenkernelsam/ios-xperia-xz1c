// _ngtcp2_pmtud_probe_success @ 0x100490e08
_QWORD *__fastcall ngtcp2_pmtud_probe_success(_QWORD *result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 v3; // x9

  v2 = result[5];
  if ( v2 <= a2 )
    v2 = a2;
  result[5] = v2;
  v3 = result[1];
  if ( v3 >= result[9] )
    sub_10052B480(result, a2);
  if ( v2 >= *(unsigned __int16 *)(result[8] + 2 * v3) )
    return (_QWORD *)sub_100490E4C();
  return result;
}
