// _OpenSSLCertVerifyPinSHA256 @ 0x100232008
bool __fastcall OpenSSLCertVerifyPinSHA256(
        __int64 a1,
        __int64 a2,
        UInt8 **a3,
        OSStatus *a4,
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
  __int64 v27; // x0
  __int64 v28; // x22
  __int64 v29; // x1
  __int64 v30; // x4
  __int64 v31; // x5
  __int64 v32; // x6
  __int64 v33; // x7

  v27 = sub_100274428(a1, a2);
  v28 = sub_1003037E4(a1, v27);
  v29 = sub_10027616C(a1);
  return OpenSSLCertVerifyStackX509(
           v28,
           v29,
           a3,
           a4,
           v30,
           v31,
           v32,
           v33,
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
