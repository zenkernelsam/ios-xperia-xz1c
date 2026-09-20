// _crypto_sign_verify_detached @ 0x1004138bc
// attributes: thunk
__int64 __fastcall crypto_sign_verify_detached(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  return crypto_sign_ed25519_verify_detached(a1, a2, a3, a4);
}
