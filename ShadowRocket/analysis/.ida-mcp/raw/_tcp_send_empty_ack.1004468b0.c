// _tcp_send_empty_ack @ 0x1004468b0
__int64 __fastcall tcp_send_empty_ack(__int64 a1)
{
  __int64 v2; // x0
  int v3; // w0
  __int16 v4; // w8
  __int16 v5; // w8

  v2 = sub_100446DCC();
  if ( v2 )
  {
    v3 = sub_100446C24(a1, v2, a1, a1 + 24);
    v4 = *(_WORD *)(a1 + 82);
    if ( v3 )
      v5 = v4 | 3;
    else
      v5 = v4 & 0xFFFC;
    *(_WORD *)(a1 + 82) = v5;
  }
  else
  {
    *(_WORD *)(a1 + 82) |= 3u;
    LOBYTE(v3) = -2;
  }
  return (unsigned int)(char)v3;
}
