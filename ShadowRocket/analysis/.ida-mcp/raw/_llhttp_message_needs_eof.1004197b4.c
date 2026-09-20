// _llhttp_message_needs_eof @ 0x1004197b4
bool __fastcall llhttp_message_needs_eof(__int64 a1)
{
  int v1; // w9
  __int64 v2; // x8
  __int16 v4; // w8
  _BOOL4 v5; // w9

  if ( *(_BYTE *)(a1 + 72) == 1 )
    return 0;
  v1 = *(unsigned __int16 *)(a1 + 84);
  if ( (unsigned int)(v1 - 100) < 0x64 )
    return 0;
  v2 = 0;
  if ( v1 != 204 && v1 != 304 )
  {
    v4 = *(_WORD *)(a1 + 82);
    v5 = (v4 & 0x208) == 0x200 || (v4 & 0x28) == 0;
    return (v4 & 0x40) == 0 && v5;
  }
  return v2;
}
