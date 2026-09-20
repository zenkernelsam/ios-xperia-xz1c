// _vless_enc_aead_free @ 0x1004c8fd8
void __fastcall vless_enc_aead_free(_DWORD *a1, __int64 a2)
{
  if ( a1 )
  {
    if ( a1[147] )
      sub_100265520(a1, a2);
    free(a1);
  }
}
