// _VLESS_STREAM_feed_network_ex @ 0x1004cea64
__int64 __fastcall VLESS_STREAM_feed_network_ex(__int64 a1, __int64 a2, __int64 a3, _OWORD *a4, _OWORD *a5)
{
  __int64 result; // x0
  unsigned int v9; // w22
  __int64 v10; // [xsp+8h] [xbp-58h] BYREF
  _QWORD v11[5]; // [xsp+10h] [xbp-50h] BYREF

  if ( a4 )
  {
    a4[1] = 0u;
    a4[2] = 0u;
    *a4 = 0u;
  }
  if ( a5 )
  {
    a5[1] = 0u;
    a5[2] = 0u;
    *a5 = 0u;
  }
  result = VLESS_STREAM_feed_network(a1, a2, a3);
  v9 = result;
  if ( (result & 0x80000000) == 0 )
  {
    if ( a4 )
    {
      a4[1] = 0u;
      a4[2] = 0u;
      *a4 = 0u;
      memset(v11, 0, 32);
      v10 = 0;
      result = VLESS_STREAM_get_plaintext_sg(a1, v11, &v10);
      if ( (int)result < 1 )
      {
        if ( (result & 0x80000000) != 0 )
          return result;
      }
      else
      {
        sub_1004CED44(a4, v11, v10);
      }
    }
    if ( (int)sub_1004CEB58(a1, a5) < 0 )
      return 0xFFFFFFFFLL;
    else
      return v9;
  }
  return result;
}
