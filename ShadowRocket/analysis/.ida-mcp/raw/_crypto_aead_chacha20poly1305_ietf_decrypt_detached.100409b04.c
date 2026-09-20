// _crypto_aead_chacha20poly1305_ietf_decrypt_detached @ 0x100409b04
__int64 __fastcall crypto_aead_chacha20poly1305_ietf_decrypt_detached(
        void *a1,
        __int64 a2,
        __int64 a3,
        size_t a4,
        __int64 a5,
        __int64 a6,
        size_t a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        size_t a12,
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
  __int64 v68; // x24
  _BYTE v70[16]; // [xsp+8h] [xbp-1B8h] BYREF
  size_t v71; // [xsp+18h] [xbp-1A8h]
  _BYTE v72[64]; // [xsp+20h] [xbp-1A0h] BYREF
  _BYTE v73[264]; // [xsp+60h] [xbp-160h] BYREF

  crypto_stream_chacha20_ietf(v72, 64, a8, a9);
  crypto_onetimeauth_poly1305_init();
  sodium_memzero(v72, 0x40u);
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_update();
  v71 = a4;
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_final();
  sodium_memzero(v73, 0x100u);
  v68 = crypto_verify_16((__int64)v70, a5);
  sodium_memzero(v70, 0x10u);
  if ( a1 )
  {
    if ( (_DWORD)v68 )
    {
      bzero(a1, a4);
      return 0xFFFFFFFFLL;
    }
    else
    {
      crypto_stream_chacha20_ietf_xor_ic(a1, a3, a4, a8, 1, a9);
    }
  }
  return v68;
}
