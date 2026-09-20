// _crypto_pwhash @ 0x100413504
__int64 __fastcall crypto_pwhash(
        void *a1,
        size_t a2,
        void *a3,
        unsigned __int64 a4,
        __int64 a5,
        unsigned __int64 a6,
        unsigned __int64 a7,
        int a8,
        __int64 a9)
{
  if ( a8 == 2 )
    return crypto_pwhash_argon2id(a1, a2, a3, a4, a5, a6, a7, 2);
  if ( a8 == 1 )
    return crypto_pwhash_argon2i(a1, a2, a3, a4, a5, a6, a7, 1);
  *__error() = 22;
  return 0xFFFFFFFFLL;
}
