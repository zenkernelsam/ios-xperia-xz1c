// _VLESS_STREAM_write_handshake @ 0x1004ce944
__int64 __fastcall VLESS_STREAM_write_handshake(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x21
  __int64 v7; // x0
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x0

  v3 = 0xFFFFFFFFLL;
  if ( !a1 || (a3 & 0x80000000) != 0 )
    return v3;
  if ( (*(_QWORD *)(a1 + 16) || *(_QWORD *)(a1 + 32)) && !(unsigned int)VLESS_STREAM_is_enc_finished(a1) )
  {
    v7 = VLESS_STREAM_handshake(a1);
    if ( (int)v7 < 1 )
      return v7;
  }
  v8 = *(_QWORD *)(a1 + 16);
  if ( v8 )
  {
    v9 = VLESS_ENC_write(v8, a2, a3);
LABEL_11:
    v3 = v9;
    if ( (int)v9 >= 1 && (sub_1004CC9F8(a1) & 0x80000000) != 0 )
      return 0xFFFFFFFFLL;
    if ( (*(_BYTE *)(a1 + 41) & 0x20) != 0 )
      goto LABEL_14;
    return v3;
  }
  v10 = *(_QWORD *)(a1 + 32);
  if ( v10 )
  {
    v9 = sub_10035C748(v10);
    goto LABEL_11;
  }
  if ( (unsigned int)sub_1004CE6CC(a1, a2, (unsigned int)a3, 0) )
  {
    if ( (sub_1004CE880(a1) & 0x80000000) == 0 )
    {
      v3 = a3;
      if ( (*(_BYTE *)(a1 + 41) & 0x20) != 0 )
LABEL_14:
        sub_1004CBFD4(a1);
    }
  }
  return v3;
}
