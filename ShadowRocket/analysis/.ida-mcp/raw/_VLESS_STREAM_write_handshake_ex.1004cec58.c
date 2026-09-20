// _VLESS_STREAM_write_handshake_ex @ 0x1004cec58
__int64 __fastcall VLESS_STREAM_write_handshake_ex(__int64 a1, __int64 a2, __int64 a3, _OWORD *a4)
{
  __int64 v6; // x21
  int v7; // w0

  if ( a4 )
  {
    a4[1] = 0u;
    a4[2] = 0u;
    *a4 = 0u;
  }
  v6 = VLESS_STREAM_write_handshake(a1, a2, a3);
  if ( (v6 & 0x80000000) == 0 )
  {
    v7 = sub_1004CEB58(a1, a4);
    if ( v7 >= 0 )
      return (unsigned int)v6;
    else
      return (unsigned int)v7;
  }
  return v6;
}
