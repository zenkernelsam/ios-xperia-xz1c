// _VLESS_STREAM_is_enc_finished @ 0x1004cc8b8
__int64 __fastcall VLESS_STREAM_is_enc_finished(__int64 a1)
{
  __int64 v2; // x0

  if ( !a1 )
    return 1;
  if ( *(_QWORD *)(a1 + 16) )
    return VLESS_ENC_is_init_finished(*(_QWORD *)(a1 + 16));
  v2 = *(_QWORD *)(a1 + 32);
  if ( v2 )
    return sub_10035F0E4(v2);
  else
    return 1;
}
