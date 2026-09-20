// _nghttp2_data_provider_wrap_v1 @ 0x1004586d0
__int64 __fastcall nghttp2_data_provider_wrap_v1(__int64 result, _OWORD *a2)
{
  _BYTE v2[20]; // [xsp+4h] [xbp-1Ch]

  if ( !a2 )
    return 0;
  *(_OWORD *)&v2[4] = *a2;
  *(_DWORD *)result = 1;
  *(_OWORD *)(result + 4) = *(_OWORD *)v2;
  *(_DWORD *)(result + 20) = *(_DWORD *)&v2[16];
  return result;
}
