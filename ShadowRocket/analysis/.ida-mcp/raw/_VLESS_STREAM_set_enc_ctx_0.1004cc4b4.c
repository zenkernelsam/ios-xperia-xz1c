// _VLESS_STREAM_set_enc_ctx_0 @ 0x1004cc4b4
__int64 __fastcall VLESS_STREAM_set_enc_ctx_0(__int64 a1, unsigned int *a2)
{
  _QWORD *v4; // x0
  _DWORD *v5; // x0
  __int64 v6; // x0
  __int64 v7; // x20
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x21
  __int64 v11; // x20
  unsigned __int64 v12; // d0

  if ( !a1 || !a2 )
  {
    if ( !a1 )
      return 0xFFFFFFFFLL;
    v12 = 0xFFFFFFFFLL;
LABEL_19:
    *(_QWORD *)(a1 + 48) = v12;
    return 0xFFFFFFFFLL;
  }
  *(_QWORD *)(a1 + 48) = 0;
  sub_1004CC680(a1);
  sub_1004CC604(a1);
  *(_DWORD *)(a1 + 40) &= 0xFFFF77FF;
  if ( !(unsigned int)VLESS_ENC_CTX_up_ref(a2) )
  {
LABEL_13:
    v12 = 0xFFFFFFF7FFFFFFFALL;
    goto LABEL_19;
  }
  *(_QWORD *)(a1 + 8) = a2;
  v4 = VLESS_ENC_new(a2);
  *(_QWORD *)(a1 + 16) = v4;
  if ( !v4 )
  {
    sub_1004CC680(a1);
    goto LABEL_13;
  }
  v5 = VLESS_ENC_set_enable_padding_gap_timer(v4, HIWORD(*(_DWORD *)(a1 + 40)) & 1);
  v6 = sub_1002A3C54(v5);
  v7 = sub_1002A2DDC(v6);
  v8 = sub_1002A3C54(v7);
  v9 = sub_1002A2DDC(v8);
  v10 = v9;
  if ( !v7 || !v9 )
  {
    if ( v7 )
      sub_1002A2E90(v7);
    if ( v10 )
      sub_1002A2E90(v10);
    sub_1004CC680(a1);
    v12 = 4294967294LL;
    goto LABEL_19;
  }
  VLESS_ENC_set_bio(*(_QWORD *)(a1 + 16), v7, v9);
  v11 = VLESS_ENC_connect(*(_QWORD *)(a1 + 16));
  if ( (unsigned int)(v11 + 12) <= 0xD && ((1 << (v11 + 12)) & 0x2601) != 0 )
    return 0;
  sub_1004CC680(a1);
  *(_DWORD *)(a1 + 48) = -6;
  *(_DWORD *)(a1 + 52) = v11;
  return v11;
}
