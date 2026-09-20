// _nghttp3_http_on_request_headers @ 0x10046539c
__int64 __fastcall nghttp3_http_on_request_headers(__int64 a1)
{
  int v1; // w8

  v1 = *(_DWORD *)(a1 + 28);
  if ( (v1 & 0x4080) == 0x80 )
  {
    if ( (v1 & 0xB) == 1 )
    {
      *(_QWORD *)a1 = -1;
      return 0;
    }
  }
  else
  {
    if ( (~v1 & 0xE) != 0 || (v1 & 0x11) == 0 )
      return 4294967191LL;
    if ( (v1 & 0x4000) != 0 )
    {
      if ( (~v1 & 0x81) != 0 )
        return 4294967191LL;
      *(_QWORD *)a1 = -1;
    }
    if ( (v1 & 0x1400) != 0x1000 || (v1 & 0xA00) == 0xA00 )
      return 0;
  }
  return 4294967191LL;
}
