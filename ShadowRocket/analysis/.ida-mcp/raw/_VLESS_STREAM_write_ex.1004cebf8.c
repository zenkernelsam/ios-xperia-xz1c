// _VLESS_STREAM_write_ex @ 0x1004cebf8
__int64 __fastcall VLESS_STREAM_write_ex(__int64 a1, __int64 a2, __int64 a3, _OWORD *a4)
{
  __int64 v6; // x21

  if ( a4 )
  {
    a4[1] = 0u;
    a4[2] = 0u;
    *a4 = 0u;
  }
  v6 = VLESS_STREAM_write(a1, a2, a3);
  if ( (v6 & 0x80000000) == 0 )
  {
    if ( (int)sub_1004CEB58(a1, a4) < 0 )
      return 0xFFFFFFFFLL;
    else
      return (unsigned int)v6;
  }
  return v6;
}
