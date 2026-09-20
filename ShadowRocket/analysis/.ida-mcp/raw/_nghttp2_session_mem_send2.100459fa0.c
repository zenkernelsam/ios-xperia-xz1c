// _nghttp2_session_mem_send2 @ 0x100459fa0 size=0x5c
__int64 __fastcall nghttp2_session_mem_send2(__int64 a1, _QWORD *a2)
{
  __int64 v3; // x19
  unsigned int v4; // w0

  *a2 = 0;
  v3 = sub_100459FFC();
  if ( v3 >= 1 )
  {
    if ( *(_QWORD *)(a1 + 448) )
    {
      v4 = sub_10045AB28(a1);
      if ( (v4 & 0x80000000) != 0 )
      {
        if ( v4 >= 0xFFFFFC7C )
          sub_100525300();
        return (int)v4;
      }
    }
  }
  return v3;
}