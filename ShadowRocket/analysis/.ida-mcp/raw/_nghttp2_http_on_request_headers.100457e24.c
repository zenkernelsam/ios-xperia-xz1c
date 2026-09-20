// _nghttp2_http_on_request_headers @ 0x100457e24
__int64 __fastcall nghttp2_http_on_request_headers(__int64 a1, __int64 a2)
{
  int v2; // w9
  __int64 v3; // x8
  bool v4; // zf

  v2 = *(_DWORD *)(a1 + 112);
  if ( (v2 & 0x8080) != 0x80 )
  {
    v4 = (~v2 & 0xE) != 0 || (v2 & 0x11) == 0;
    if ( !v4 && ((v2 & 0x8000) == 0 || (v2 & 0x81) == 0x81) && ((v2 & 0x2800) != 0x2000 || (v2 & 0x1200) == 0x1200) )
      goto LABEL_4;
    return 0xFFFFFFFFLL;
  }
  if ( (v2 & 0xB) != 1 )
    return 0xFFFFFFFFLL;
  *(_QWORD *)(a1 + 16) = -1;
LABEL_4:
  v3 = 0;
  if ( *(_BYTE *)(a2 + 12) == 5 )
  {
    *(_DWORD *)(a1 + 112) = v2 & 0x780;
    *(_QWORD *)(a1 + 16) = -1;
  }
  return v3;
}
