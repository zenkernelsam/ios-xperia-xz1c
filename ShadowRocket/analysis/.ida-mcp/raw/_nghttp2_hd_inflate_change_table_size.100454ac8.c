// _nghttp2_hd_inflate_change_table_size @ 0x100454ac8
__int64 __fastcall nghttp2_hd_inflate_change_table_size(__int64 a1, unsigned __int64 a2)
{
  if ( *(_DWORD *)(a1 + 228) > 1u )
    return 4294966777LL;
  *(_QWORD *)(a1 + 200) = a2;
  if ( *(_QWORD *)(a1 + 48) > a2 )
  {
    *(_DWORD *)(a1 + 228) = 0;
    *(_QWORD *)(a1 + 208) = a2;
    *(_QWORD *)(a1 + 48) = a2;
    sub_1004549D8(a1, 0);
  }
  return 0;
}
