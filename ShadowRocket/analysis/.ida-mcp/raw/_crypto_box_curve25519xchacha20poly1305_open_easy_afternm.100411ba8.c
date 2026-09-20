// _crypto_box_curve25519xchacha20poly1305_open_easy_afternm @ 0x100411ba8
__int64 __fastcall crypto_box_curve25519xchacha20poly1305_open_easy_afternm(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5)
{
  if ( a3 >= 0x10 )
    return crypto_secretbox_xchacha20poly1305_open_detached(a1, a2 + 16, a2, a3 - 16, a4, a5);
  else
    return 0xFFFFFFFFLL;
}
