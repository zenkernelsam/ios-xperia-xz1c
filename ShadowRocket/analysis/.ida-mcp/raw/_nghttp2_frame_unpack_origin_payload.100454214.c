// _nghttp2_frame_unpack_origin_payload @ 0x100454214
__int64 __fastcall nghttp2_frame_unpack_origin_payload(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v5; // x19
  __int64 v6; // x24
  __int64 v7; // x25
  _QWORD *v8; // x22
  __int64 v9; // x23
  __int64 v10; // x21
  unsigned __int64 v11; // x26
  bool v12; // cc
  unsigned int uint16; // w0
  __int64 v14; // x0
  _QWORD *v15; // x20
  void *v16; // x21
  unsigned int v17; // w0
  unsigned int v18; // w22
  _BYTE *v19; // x0

  v5 = a2;
  v6 = 0;
  v7 = 0;
  v8 = *(_QWORD **)(a1 + 16);
  v9 = a2 + a3;
  v10 = a2;
LABEL_2:
  v11 = v9 - v10;
  while ( v10 != v9 )
  {
    v12 = (__int64)v11 < 2;
    v11 -= 2LL;
    if ( v12 )
      return 4294966774LL;
    uint16 = nghttp2_get_uint16(v10);
    v10 += 2;
    if ( uint16 )
    {
      if ( v11 >= uint16 )
      {
        v10 += uint16;
        v7 += uint16 + 1LL;
        ++v6;
        goto LABEL_2;
      }
      return 4294966774LL;
    }
  }
  if ( v6 )
  {
    v14 = nghttp2_mem_malloc(a4, v7 + 16 * v6);
    if ( v14 )
    {
      v15 = (_QWORD *)v14;
      *v8 = v6;
      v8[1] = v14;
      v16 = (void *)(v14 + 16 * v6);
      while ( v5 != v9 )
      {
        v17 = nghttp2_get_uint16(v5);
        v5 += 2;
        if ( v17 )
        {
          v18 = v17;
          *v15 = v16;
          v15[1] = v17;
          v15 += 2;
          v19 = (_BYTE *)nghttp2_cpymem(v16);
          *v19 = 0;
          v16 = v19 + 1;
          v5 += v18;
        }
      }
      return 0;
    }
    else
    {
      return 4294966395LL;
    }
  }
  else
  {
    *v8 = 0;
    v8[1] = 0;
    return 0;
  }
}
