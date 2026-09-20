// _ngtcp2_pmtud_probelen @ 0x100490db0
__int64 __fastcall ngtcp2_pmtud_probelen(_QWORD *a1, __int64 a2)
{
  unsigned __int64 v2; // x8

  v2 = a1[1];
  if ( v2 >= a1[9] )
    sub_10052B458(a1, a2);
  return *(unsigned __int16 *)(a1[8] + 2 * v2);
}
