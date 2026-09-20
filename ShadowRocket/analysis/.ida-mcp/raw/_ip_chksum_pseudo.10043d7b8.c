// _ip_chksum_pseudo @ 0x10043d7b8
__int64 __fastcall ip_chksum_pseudo(__int64 a1, __int64 a2, __int64 a3, int8x16_t *a4, int8x16_t *a5)
{
  unsigned int v6; // w8

  if ( a5 && a5[1].i8[4] == 6 )
    return ip6_chksum_pseudo(a1, a2, a3, a4, a5);
  v6 = HIWORD(a4->i32[0]) + (unsigned __int16)a4->i32[0] + (unsigned __int16)a5->i32[0] + HIWORD(a5->i32[0]);
  return sub_10043D6B0(
           a1,
           a2,
           a3,
           ((unsigned int)(HIWORD(v6) + (unsigned __int16)v6) >> 16) + (unsigned __int16)(HIWORD(v6) + v6));
}
