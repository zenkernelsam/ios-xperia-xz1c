// _tcp_rexmit_rto_prepare @ 0x100446964
__int64 __fastcall tcp_rexmit_rto_prepare(__int64 a1)
{
  __int64 v1; // x9
  __int64 **v2; // x10
  int v3; // w8
  char v4; // w8
  __int64 *v5; // x11
  __int16 v6; // w12
  unsigned int v7; // w9

  v1 = *(_QWORD *)(a1 + 176);
  if ( !v1 )
    return (unsigned int)-6;
  v2 = *(__int64 ***)(a1 + 176);
  while ( 1 )
  {
    v3 = *((unsigned __int8 *)v2[1] + 22);
    if ( !*v2 )
      break;
    v2 = (__int64 **)*v2;
    if ( v3 != 1 )
      return (unsigned int)-6;
  }
  if ( v3 == 1 )
  {
    v4 = 0;
    *v2 = *(__int64 **)(a1 + 168);
    *(_WORD *)(a1 + 82) |= 0x800u;
    v5 = v2[3];
    v6 = *((_WORD *)v5 + 6);
    *(_QWORD *)(a1 + 168) = v1;
    *(_QWORD *)(a1 + 176) = 0;
    v7 = bswap32(*((_DWORD *)v5 + 1)) + *((unsigned __int16 *)v2 + 8);
    if ( (v6 & 0x300) != 0 )
      ++v7;
    *(_DWORD *)(a1 + 132) = v7;
    *(_DWORD *)(a1 + 108) = 0;
  }
  else
  {
    return (unsigned int)-6;
  }
  return (unsigned int)v4;
}
