// _nghttp3_http_on_response_headers @ 0x10046542c
__int64 __fastcall nghttp3_http_on_response_headers(__int64 a1)
{
  int v1; // w9
  __int64 v2; // x8
  int v3; // w8

  v1 = *(_DWORD *)(a1 + 28);
  if ( (v1 & 0x20) == 0 )
    return 4294967191LL;
  v3 = *(_DWORD *)(a1 + 24);
  if ( (unsigned int)(v3 - 100) > 0x63 )
  {
    *(_DWORD *)(a1 + 28) = v1 & 0xFFFFDFFF;
    if ( (v1 & 0x100) != 0 || v3 == 304 || v3 == 204 )
    {
      v2 = 0;
      *(_QWORD *)a1 = 0;
    }
    else
    {
      v2 = 0;
      if ( (v1 & 0x80) != 0 )
        *(_QWORD *)a1 = -1;
    }
  }
  else
  {
    v2 = 0;
    *(_QWORD *)a1 = -1;
    *(_DWORD *)(a1 + 24) = -1;
    *(_DWORD *)(a1 + 28) = v1 & 0x380 | 0x2000;
  }
  return v2;
}
