// _geneve_decode @ 0x10039d85c
__int64 __fastcall geneve_decode(__int64 a1, unsigned __int64 a2, __int64 a3)
{
  __int64 v3; // x8
  int v4; // w8

  v3 = 0;
  if ( a2 >= 8 && a1 && a3 )
  {
    if ( *(_BYTE *)a1 )
      return 0;
    v4 = *(unsigned __int8 *)(a1 + 1);
    if ( (v4 & 0x7F) != 0 || *(_BYTE *)(a1 + 7) )
    {
      return 0;
    }
    else
    {
      *(_BYTE *)(a3 + 8) = v4 != 0;
      *(_WORD *)a3 = bswap32(*(unsigned __int16 *)(a1 + 2)) >> 16;
      *(_DWORD *)(a3 + 4) = (*(unsigned __int8 *)(a1 + 4) << 16)
                          | (*(unsigned __int8 *)(a1 + 5) << 8)
                          | *(unsigned __int8 *)(a1 + 6);
      return 1;
    }
  }
  return v3;
}
