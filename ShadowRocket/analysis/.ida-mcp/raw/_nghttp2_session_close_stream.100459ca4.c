// _nghttp2_session_close_stream @ 0x100459ca4 size=0x120
__int64 __fastcall nghttp2_session_close_stream(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x0
  __int64 v7; // x20
  unsigned int (__fastcall *v9)(__int64, __int64, __int64, _QWORD); // x8
  __int64 v10; // x22
  char v11; // w8
  __int64 v12; // x9

  v6 = nghttp2_map_find(a1, a2);
  if ( !v6 )
    return 4294966795LL;
  v7 = v6;
  if ( (*(_BYTE *)(v6 + 116) & 2) != 0 || *(_DWORD *)v6 == 5 )
    return 4294966795LL;
  v9 = *(unsigned int (__fastcall **)(__int64, __int64, __int64, _QWORD))(a1 + 2224);
  if ( v9 && v9(a1, a2, a3, *(_QWORD *)(a1 + 2416)) )
    return 4294966394LL;
  v10 = *(_QWORD *)(v7 + 64);
  if ( v10 )
  {
    sub_100459DC4(a1, v7);
    if ( !*(_BYTE *)(v10 + 152) && v10 != *(_QWORD *)(a1 + 448) )
    {
      nghttp2_outbound_item_free(v10, a1 + 2376);
      nghttp2_mem_free(a1 + 2376, v10);
    }
  }
  if ( !(_DWORD)a2 )
  {
    v11 = *(_BYTE *)(v7 + 116);
    if ( (v11 & 1) == 0 )
      goto LABEL_17;
    goto LABEL_19;
  }
  v11 = *(_BYTE *)(v7 + 116);
  if ( (v11 & 1) == 0 )
  {
    if ( (((*(_BYTE *)(a1 + 2739) == 0) ^ (unsigned __int8)a2) & 1) == 0 )
    {
      v12 = 2504;
LABEL_20:
      --*(_QWORD *)(a1 + v12);
      goto LABEL_21;
    }
LABEL_17:
    v12 = 2512;
    goto LABEL_20;
  }
  if ( (((*(_BYTE *)(a1 + 2739) == 0) ^ (unsigned __int8)a2) & 1) != 0 )
  {
LABEL_19:
    v12 = 2520;
    goto LABEL_20;
  }
LABEL_21:
  *(_BYTE *)(v7 + 116) = v11 | 2;
  nghttp2_session_destroy_stream(a1, v7);
  return 0;
}