// _nghttp2_frame_add_pad @ 0x100454660
void __fastcall nghttp2_frame_add_pad(__int64 *a1, __int64 a2, __int64 a3, int a4)
{
  __int64 v5; // x23
  size_t v6; // x21
  __int64 v9; // x8
  __int64 v10; // x8
  unsigned int uint32; // w0

  if ( a3 )
  {
    v5 = *a1;
    v6 = a3 - 1;
    if ( *(_QWORD *)(*a1 + 16) - *(_QWORD *)(*a1 + 32) < (unsigned __int64)(a3 - 1) )
      sub_100525080();
    v9 = *(_QWORD *)(v5 + 24);
    *(_QWORD *)(v9 - 1) = *(_QWORD *)v9;
    *(_BYTE *)(v9 + 7) = *(_BYTE *)(v9 + 8);
    v10 = *(_QWORD *)(v5 + 24);
    *(_QWORD *)(v5 + 24) = v10 - 1;
    *(_BYTE *)(v10 + 3) |= 8u;
    uint32 = nghttp2_get_uint32(*(_QWORD *)(v5 + 24));
    nghttp2_put_uint32be(
      *(_QWORD *)(v5 + 24),
      *(unsigned __int8 *)(*(_QWORD *)(v5 + 24) + 3LL) | (((unsigned int)a3 + (uint32 >> 8)) << 8));
    if ( !a4 )
    {
      *(_BYTE *)(*(_QWORD *)(v5 + 24) + 9LL) = v6;
      bzero(*(void **)(v5 + 32), v6);
      *(_QWORD *)(v5 + 32) += v6;
    }
    *(_QWORD *)a2 += a3;
    *(_BYTE *)(a2 + 13) |= 8u;
  }
}
