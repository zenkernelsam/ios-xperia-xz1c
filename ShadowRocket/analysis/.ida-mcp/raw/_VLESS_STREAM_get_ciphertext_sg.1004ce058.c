// _VLESS_STREAM_get_ciphertext_sg @ 0x1004ce058
__int64 __fastcall VLESS_STREAM_get_ciphertext_sg(_QWORD *a1, _QWORD *a2, __int64 *a3)
{
  unsigned __int64 v6; // x8
  __int64 v7; // x9
  __int64 v8; // x11
  unsigned __int64 v9; // x10
  bool v10; // cf
  __int64 v11; // x8
  __int64 result; // x0
  __int64 v13; // x9
  __int64 v14; // [xsp+0h] [xbp-30h] BYREF
  __int64 v15; // [xsp+8h] [xbp-28h] BYREF

  if ( a1 && a2 && a3 )
  {
    *a3 = 0;
    v6 = a1[25];
    if ( v6 )
    {
      v7 = a1[23];
      v8 = a1[24];
      v9 = a1[26] - v8;
      v10 = v9 >= v6;
      if ( v9 >= v6 )
        v9 = a1[25];
      *a2 = v7 + v8;
      a2[1] = v9;
      if ( v10 )
      {
        v11 = 1;
      }
      else
      {
        a2[2] = v7;
        a2[3] = v6 - v9;
        v11 = 2;
      }
      *a3 = v11;
      return 1;
    }
    else
    {
      result = sub_1004CDFE8(a1);
      if ( (_DWORD)result )
      {
        v14 = 0;
        v15 = 0;
        result = VLESS_STREAM_get_ciphertext(a1, &v15, &v14);
        if ( (int)result >= 1 )
        {
          v13 = v14;
          *a2 = v15;
          a2[1] = v13;
          *a3 = 1;
        }
      }
    }
  }
  else
  {
    if ( a1 )
      a1[6] = 0xFFFFFFFFLL;
    return 0xFFFFFFFFLL;
  }
  return result;
}
