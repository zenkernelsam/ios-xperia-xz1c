// _nghttp2_hd_deflate_change_table_size @ 0x100454994
__int64 __fastcall nghttp2_hd_deflate_change_table_size(__int64 a1, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8

  v2 = *(_QWORD *)(a1 + 1088);
  if ( a2 < v2 )
    v2 = a2;
  *(_QWORD *)(a1 + 48) = v2;
  if ( *(_QWORD *)(a1 + 1096) < v2 )
    v2 = *(_QWORD *)(a1 + 1096);
  *(_QWORD *)(a1 + 1096) = v2;
  *(_BYTE *)(a1 + 1104) = 1;
  sub_1004549D8(a1, a1 + 64);
  return 0;
}
