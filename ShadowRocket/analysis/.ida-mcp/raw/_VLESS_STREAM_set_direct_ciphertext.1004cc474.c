// _VLESS_STREAM_set_direct_ciphertext @ 0x1004cc474
__int64 __fastcall VLESS_STREAM_set_direct_ciphertext(__int64 result, int a2)
{
  if ( result )
    *(_DWORD *)(result + 40) = *(_DWORD *)(result + 40) & 0xFFFFEFFF | ((a2 != 0) << 12);
  return result;
}
