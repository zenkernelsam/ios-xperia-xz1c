// _llhttp__after_headers_complete @ 0x10041969c
__int64 __fastcall llhttp__after_headers_complete(__int64 a1, __int64 a2)
{
  __int16 v2; // w9
  bool v3; // w8
  int v4; // w10
  int v5; // w11
  __int64 v6; // x8

  v2 = *(_WORD *)(a1 + 82);
  v3 = (v2 & 8) != 0 || *(_QWORD *)(a1 + 64) != 0;
  if ( *(_BYTE *)(a1 + 80) && (*(_BYTE *)(a1 + 73) == 5 || (v2 & 0x40) != 0 || !v3) )
    return 1;
  v4 = *(unsigned __int8 *)(a1 + 72);
  if ( v4 != 2 )
  {
    if ( (v2 & 0x40) != 0 )
      return 0;
LABEL_12:
    if ( (v2 & 8) != 0 )
      return 2;
    if ( (*(_WORD *)(a1 + 82) & 0x200) != 0 )
    {
      if ( v4 == 1 && (*(_WORD *)(a1 + 78) & 0xA) == 0 )
        return 5;
      else
        return 4;
    }
    else if ( (v2 & 0x20) != 0 )
    {
      if ( *(_QWORD *)(a1 + 64) )
        return 3;
      else
        return 0;
    }
    else
    {
      return 4 * (unsigned int)((unsigned int)llhttp_message_needs_eof(a1, a2) != 0);
    }
  }
  v5 = *(unsigned __int16 *)(a1 + 84);
  if ( v5 == 101 )
    return 1;
  v6 = 0;
  if ( (v2 & 0x40) == 0 && v5 != 100 )
  {
    v6 = 0;
    if ( (unsigned int)(v5 - 102) >= 2 && v5 != 204 && v5 != 304 )
      goto LABEL_12;
  }
  return v6;
}
