// _vless_enc_aead_is_max_nonce @ 0x1004cbd38
bool __fastcall vless_enc_aead_is_max_nonce(__int64 a1)
{
  return *(_QWORD *)a1 == -1 && *(_DWORD *)(a1 + 8) == -1;
}
