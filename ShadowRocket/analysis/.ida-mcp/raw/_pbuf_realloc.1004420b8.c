// _pbuf_realloc @ 0x1004420b8
__int64 __fastcall pbuf_realloc(__int64 result, unsigned int a2)
{
  unsigned int v2; // w8
  bool v3; // cf
  __int16 v4; // w8
  unsigned __int16 v5; // w20
  unsigned __int64 v6; // x19
  unsigned int v7; // w9
  bool v8; // zf

  v2 = *(unsigned __int16 *)(result + 16);
  v3 = a2 >= v2;
  v4 = a2 - v2;
  if ( !v3 )
  {
    v5 = a2;
    v6 = result;
    v7 = *(unsigned __int16 *)(result + 18);
    if ( v7 < a2 )
    {
      do
      {
        v5 -= v7;
        *(_WORD *)(v6 + 16) += v4;
        v6 = *(_QWORD *)v6;
        v7 = *(unsigned __int16 *)(v6 + 18);
      }
      while ( v7 < v5 );
    }
    v8 = v7 != v5 && (*(_BYTE *)(v6 + 20) & 0xF) == 0;
    if ( v8 && (*(_BYTE *)(v6 + 21) & 2) == 0 )
      mem_trim(v6, *(_DWORD *)(v6 + 8) - v6 + v5);
    *(_WORD *)(v6 + 18) = v5;
    *(_WORD *)(v6 + 16) = v5;
    result = *(_QWORD *)v6;
    if ( *(_QWORD *)v6 )
      result = pbuf_free(result);
    *(_QWORD *)v6 = 0;
  }
  return result;
}
