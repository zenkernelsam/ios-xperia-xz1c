// _crypto_aead_chacha20poly1305_ietf_encrypt_detached @ 0x100409920
__int64 __fastcall crypto_aead_chacha20poly1305_ietf_encrypt_detached(
        __int64 a1,
        __int64 a2,
        _QWORD *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        __int64 a14,
        __int64 a15,
        __int64 a16,
        __int64 a17,
        __int64 a18,
        __int64 a19,
        __int64 a20,
        __int64 a21,
        __int64 a22,
        __int64 a23,
        __int64 a24,
        __int64 a25,
        __int64 a26,
        __int64 a27,
        __int64 a28,
        __int64 a29,
        __int64 a30,
        __int64 a31,
        __int64 a32,
        __int64 a33,
        __int64 a34,
        __int64 a35,
        __int64 a36,
        __int64 a37,
        __int64 a38,
        __int64 a39,
        __int64 a40,
        __int64 a41,
        __int64 a42,
        __int64 a43,
        __int64 a44,
        __int64 a45,
        __int64 a46,
        __int64 a47,
        __int64 a48,
        __int64 a49,
        __int64 a50,
        __int64 a51,
        __int64 a52,
        __int64 a53,
        __int64 a54,
        __int64 a55,
        __int64 a56,
        __int64 a57,
        __int64 a58,
        __int64 a59,
        __int64 a60,
        __int64 a61,
        __int64 a62,
        __int64 a63)
{
  _BYTE v68[64]; // [xsp+10h] [xbp-1A0h] BYREF
  _BYTE v69[264]; // [xsp+50h] [xbp-160h] BYREF

  crypto_stream_chacha20_ietf(v68, 64, a9, a10);
  crypto_onetimeauth_poly1305_init();
  sodium_memzero(v68, 0x40u);
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_update();
  crypto_stream_chacha20_ietf_xor_ic(a1, a4, a5, a9, 1, a10);
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_final();
  sodium_memzero(v69, 0x100u);
  if ( a3 )
    *a3 = 16;
  return 0;
}
