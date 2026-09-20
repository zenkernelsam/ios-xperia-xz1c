// _vless_enc_aead_increase_nonce @ 0x1004cbd10
__int64 __fastcall vless_enc_aead_increase_nonce(__int64 result)
{
  unsigned int v1; // w8
  bool v3; // zf

  v1 = 11;
  do
  {
    if ( ++*(_BYTE *)(result + v1) )
      v3 = 1;
    else
      v3 = v1 == 0;
    --v1;
  }
  while ( !v3 );
  return result;
}
