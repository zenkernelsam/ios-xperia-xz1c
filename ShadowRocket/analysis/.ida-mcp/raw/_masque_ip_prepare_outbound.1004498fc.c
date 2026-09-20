// _masque_ip_prepare_outbound @ 0x1004498fc
__int64 __fastcall masque_ip_prepare_outbound(unsigned __int8 *a1, unsigned __int64 a2)
{
  __int64 result; // x0
  unsigned int v4; // w8
  unsigned __int64 v5; // x8
  unsigned int v6; // w9
  unsigned int v7; // w8

  result = 4294967294LL;
  if ( a1 && a2 )
  {
    v4 = *a1;
    if ( v4 >> 4 == 6 )
    {
      if ( a2 >= 0x28 )
      {
        v7 = a1[7];
        if ( v7 >= 2 )
        {
          a1[7] = v7 - 1;
          return 0;
        }
      }
    }
    else if ( v4 >> 4 == 4 && a2 >= 0x14 && (v4 & 0xF0) == 0x40 )
    {
      v5 = 4LL * (v4 & 0xF);
      if ( (unsigned int)v5 >= 0x14 && v5 <= a2 )
      {
        v6 = a1[8];
        if ( v6 >= 2 )
        {
          a1[8] = v6 - 1;
          *((_WORD *)a1 + 5) = 0;
          *((_WORD *)a1 + 5) = __rev16(masque_ipv4_checksum((__int64)a1, v5));
          return 0;
        }
      }
    }
  }
  return result;
}
