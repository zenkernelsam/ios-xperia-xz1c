// _nghttp2_http_on_response_headers @ 0x100457ed8
__int64 __fastcall nghttp2_http_on_response_headers(__int64 a1)
{
  int v1; // w9
  __int64 v2; // x8
  int v3; // w8

  v1 = *(_DWORD *)(a1 + 112);
  if ( (v1 & 0x20) == 0 )
    return 0xFFFFFFFFLL;
  v3 = *(_DWORD *)(a1 + 108);
  if ( (unsigned int)(v3 - 100) > 0x63 )
  {
    *(_DWORD *)(a1 + 112) = v1 & 0xFFFFBFFF;
    if ( (v1 & 0x100) != 0 || v3 == 304 || v3 == 204 )
    {
      v2 = 0;
      *(_QWORD *)(a1 + 16) = 0;
    }
    else
    {
      v2 = 0;
      if ( (v1 & 0x480) != 0 )
        *(_QWORD *)(a1 + 16) = -1;
    }
  }
  else
  {
    v2 = 0;
    *(_QWORD *)(a1 + 16) = -1;
    *(_DWORD *)(a1 + 108) = -1;
    *(_DWORD *)(a1 + 112) = v1 & 0x780 | 0x4000;
  }
  return v2;
}
