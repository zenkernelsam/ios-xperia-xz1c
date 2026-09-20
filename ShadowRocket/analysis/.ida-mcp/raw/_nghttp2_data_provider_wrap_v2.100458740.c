// _nghttp2_data_provider_wrap_v2 @ 0x100458740
__int64 __fastcall nghttp2_data_provider_wrap_v2(__int64 result, _OWORD *a2)
{
  _BYTE v2[20]; // [xsp+4h] [xbp-1Ch]

  if ( !a2 )
    return 0;
  *(_OWORD *)&v2[4] = *a2;
  *(_DWORD *)result = 2;
  *(_OWORD *)(result + 4) = *(_OWORD *)v2;
  *(_DWORD *)(result + 20) = *(_DWORD *)&v2[16];
  return result;
}
