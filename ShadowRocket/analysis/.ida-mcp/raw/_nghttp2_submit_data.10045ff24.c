// _nghttp2_submit_data @ 0x10045ff24
__int64 __fastcall nghttp2_submit_data(__int64 a1, char a2, int a3, _OWORD *a4)
{
  __int128 *v7; // x0
  _BYTE v9[24]; // [xsp+8h] [xbp-38h] BYREF

  if ( !a4 )
    sub_1005259B8();
  v7 = (__int128 *)nghttp2_data_provider_wrap_v1((__int64)v9, a4);
  return nghttp2_submit_data_shared(a1, a2, a3, v7);
}
