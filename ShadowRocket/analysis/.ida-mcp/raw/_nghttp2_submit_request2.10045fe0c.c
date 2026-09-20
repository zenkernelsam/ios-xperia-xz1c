// _nghttp2_submit_request2 @ 0x10045fe0c
__int64 __fastcall nghttp2_submit_request2(__int64 a1, __int64 a2, __int64 a3, __int64 a4, _OWORD *a5, __int64 a6)
{
  __int64 v10; // x0
  _BYTE v12[24]; // [xsp+8h] [xbp-38h] BYREF

  v10 = nghttp2_data_provider_wrap_v2((__int64)v12, a5);
  return sub_10045FD8C(a1, a3, a4, v10, a6);
}
