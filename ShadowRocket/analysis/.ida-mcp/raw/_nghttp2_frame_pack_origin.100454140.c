// _nghttp2_frame_pack_origin @ 0x100454140
__int64 __fastcall nghttp2_frame_pack_origin(__int64 *a1, _QWORD *a2)
{
  __int64 v2; // x20
  unsigned __int64 *v5; // x21
  __int64 v6; // x0
  __int64 v7; // x0
  __int64 v8; // x22
  unsigned __int64 v9; // x23
  void *v10; // x0

  v2 = *a1;
  if ( *(_QWORD *)(*a1 + 16) - *(_QWORD *)(*a1 + 32) < *a2 )
    return 4294966774LL;
  v5 = (unsigned __int64 *)a2[2];
  v6 = *(_QWORD *)(v2 + 24) - 9LL;
  *(_QWORD *)(v2 + 24) = v6;
  nghttp2_frame_pack_frame_hd(v6, (__int64)a2);
  v7 = *(_QWORD *)(v2 + 32);
  if ( *v5 )
  {
    v8 = 0;
    v9 = 0;
    do
    {
      nghttp2_put_uint16be(v7, *(unsigned __int16 *)(v5[1] + v8 + 8));
      v10 = (void *)(*(_QWORD *)(v2 + 32) + 2LL);
      *(_QWORD *)(v2 + 32) = v10;
      v7 = nghttp2_cpymem(v10);
      *(_QWORD *)(v2 + 32) = v7;
      ++v9;
      v8 += 16;
    }
    while ( v9 < *v5 );
  }
  if ( v7 - *(_QWORD *)(v2 + 24) != *a2 + 9LL )
    sub_100524FE0();
  return 0;
}
