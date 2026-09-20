// _OpenSSLCertVerifySSLPinSHA256 @ 0x100231fc8
bool __fastcall OpenSSLCertVerifySSLPinSHA256(
        __int64 a1,
        UInt8 **a2,
        OSStatus *a3,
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
        int a17,
        int a18,
        __SecTrust *a19,
        const char *a20,
        __CFError *a21,
        __int64 a22,
        __int64 a23,
        __int64 a24)
{
  __int64 v27; // x1
  __int64 v28; // x4
  __int64 v29; // x5
  __int64 v30; // x6
  __int64 v31; // x7

  v27 = sub_100369018();
  return OpenSSLCertVerifyStackX509(
           a1,
           v27,
           a2,
           a3,
           v28,
           v29,
           v30,
           v31,
           a9,
           a10,
           a11,
           a12,
           a13,
           a14,
           a15,
           a16,
           a17,
           a18,
           a19,
           a20,
           a21,
           a22,
           a23,
           a24);
}
