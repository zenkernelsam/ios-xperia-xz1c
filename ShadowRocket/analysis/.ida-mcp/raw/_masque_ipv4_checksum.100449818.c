// _masque_ipv4_checksum @ 0x100449818
__int64 __fastcall masque_ipv4_checksum(__int64 a1, unsigned __int64 a2)
{
  __int64 v2; // x11
  unsigned int v3; // w8
  __int64 v4; // x9
  __int64 v5; // x10
  unsigned __int64 v6; // x12

  if ( a2 < 2 )
  {
    v3 = 0;
    if ( (a2 & 1) != 0 )
LABEL_7:
      v3 += *(unsigned __int8 *)(a1 + a2 - 1) << 8;
  }
  else
  {
    v2 = 0;
    v3 = 0;
    v4 = a1 + 1;
    v5 = 10;
    do
    {
      if ( v5 )
        v3 += bswap32(*(unsigned __int16 *)(v4 - 1)) >> 16;
      v6 = v2 + 3;
      v2 += 2;
      v4 += 2;
      v5 -= 2;
    }
    while ( v6 < a2 );
    if ( (a2 & 1) != 0 )
      goto LABEL_7;
  }
  if ( v3 >= 0x10000 )
  {
    do
      v3 = HIWORD(v3) + (unsigned __int16)v3;
    while ( HIWORD(v3) );
  }
  return (unsigned __int16)~(_WORD)v3;
}
