// _nghttp2_hd_inflate_init @ 0x100454864
__int64 __fastcall nghttp2_hd_inflate_init(__int64 a1, __int64 a2)
{
  __int64 v3; // x20

  v3 = sub_100454804(a1, a2);
  if ( !(_DWORD)v3 )
  {
    *(_OWORD *)(a1 + 200) = xmmword_100664AA0;
    *(_OWORD *)(a1 + 168) = 0u;
    *(_QWORD *)(a1 + 224) = &_mh_execute_header;
    nghttp2_buf_init(a1 + 72);
    nghttp2_buf_init(a1 + 112);
    *(_WORD *)(a1 + 232) = 0;
    *(_QWORD *)(a1 + 216) = 0;
    *(_BYTE *)(a1 + 234) = 0;
    *(_QWORD *)(a1 + 152) = 0;
    *(_QWORD *)(a1 + 160) = 0;
    *(_QWORD *)(a1 + 184) = 0;
    *(_QWORD *)(a1 + 192) = 0;
  }
  return v3;
}
