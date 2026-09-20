// _crypto_box_beforenm @ 0x100413328
// attributes: thunk
__int64 __fastcall crypto_box_beforenm(int *a1, __int64 a2, __int64 a3, __int64 a4)
{
  return crypto_box_curve25519xsalsa20poly1305_beforenm(a1, a2, a3, a4);
}
