// _VLESS_STREAM_get_plaintext_sg @ 0x1004cddd4
__int64 __fastcall VLESS_STREAM_get_plaintext_sg(__int64 a1, _QWORD *a2, _QWORD *a3)
{
  __int64 result; // x0
  __int64 v6; // x9
  __int64 v7; // [xsp+0h] [xbp-20h] BYREF
  __int64 v8; // [xsp+8h] [xbp-18h] BYREF

  if ( a1 && a2 && a3 )
  {
    *a3 = 0;
    v7 = 0;
    v8 = 0;
    result = VLESS_STREAM_get_plaintext(a1, &v8, &v7);
    if ( (int)result >= 1 )
    {
      v6 = v7;
      *a2 = v8;
      a2[1] = v6;
      *a3 = 1;
      return 1;
    }
  }
  else
  {
    if ( a1 )
      *(_QWORD *)(a1 + 48) = 0xFFFFFFFFLL;
    return 0xFFFFFFFFLL;
  }
  return result;
}
