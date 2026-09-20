// _jvp_utf8_is_valid @ 0x1003cf00c
__int64 __fastcall jvp_utf8_is_valid(_BYTE *a1, _BYTE *a2)
{
  int v4; // [xsp+Ch] [xbp-14h] BYREF

  while ( 1 )
  {
    a1 = jvp_utf8_next(a1, a2, &v4);
    if ( !a1 )
      break;
    if ( v4 == -1 )
      return 0;
  }
  return 1;
}
