// _VLESS_STREAM_handshake @ 0x1004cc91c
__int64 __fastcall VLESS_STREAM_handshake(__int64 a1)
{
  __int64 v2; // x0
  __int64 v3; // x20
  __int64 v4; // x20
  __int64 v5; // x0
  int v8; // w8
  unsigned int v9; // w8

  if ( !a1 )
    return 0xFFFFFFFFLL;
  *(_QWORD *)(a1 + 48) = 0;
  v2 = *(_QWORD *)(a1 + 16);
  if ( v2 )
  {
    v3 = VLESS_ENC_connect(v2);
  }
  else
  {
    v4 = *(_QWORD *)(a1 + 32);
    if ( v4 && (v5 = sub_10035BDB4(*(_QWORD *)(a1 + 32)), (_DWORD)v5 != 1) )
    {
      v9 = sub_10035CD3C(v4, v5) - 2;
      v3 = v9 > 4 ? 4294967292LL : dword_100673C68[v9];
    }
    else
    {
      v3 = 1;
    }
  }
  if ( (sub_1004CC9F8(a1) & 0x80000000) != 0 )
    return 0xFFFFFFFFLL;
  if ( (unsigned int)(v3 + 12) <= 0xA && ((1 << (v3 + 12)) & 0x601) != 0 )
    return 0;
  if ( (v3 & 0x80000000) != 0 )
  {
    if ( *(_QWORD *)(a1 + 16) )
      v8 = -6;
    else
      v8 = -7;
    *(_DWORD *)(a1 + 48) = v8;
    *(_DWORD *)(a1 + 52) = v3;
  }
  return v3;
}
