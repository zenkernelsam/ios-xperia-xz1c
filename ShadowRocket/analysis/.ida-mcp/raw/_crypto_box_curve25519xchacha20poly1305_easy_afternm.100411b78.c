// _crypto_box_curve25519xchacha20poly1305_easy_afternm @ 0x100411b78
__int64 __fastcall crypto_box_curve25519xchacha20poly1305_easy_afternm(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  if ( a3 >= 0xFFFFFFFFFFFFFFF0LL )
    sodium_misuse(a1, a2, a3);
  return crypto_secretbox_xchacha20poly1305_detached(a1 + 16, a1, a2, a3, a4, a5);
}
