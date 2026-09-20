// _nghttp3_stream_outq_add @ 0x10046d478
__int64 __fastcall nghttp3_stream_outq_add(_QWORD *a1, __int64 a2)
{
  __int64 v4; // x22
  unsigned __int64 v5; // x0
  __int64 v6; // x8
  __int64 v7; // x8
  __int64 v8; // x0
  bool v9; // zf
  unsigned __int64 v10; // x1
  __int64 v11; // x0
  __int64 v12; // x9
  __int128 v13; // q0
  __int64 v15; // x8
  __int64 v16; // x9

  v4 = a1[26];
  v5 = nghttp3_buf_len(a2);
  v6 = a1[74];
  if ( v5 > 0x3FFFFFFFFFFFFFFFLL - v6 )
    return 4294967184LL;
  a1[74] = v6 + v5;
  a1[58] += v5;
  if ( v4
    && ((v8 = nghttp3_ringbuf_get(a1 + 21, v4 - 1), *(_DWORD *)(v8 + 32) == 1)
      ? (v9 = *(_DWORD *)(a2 + 32) == 1)
      : (v9 = 0),
        v9 && *(_QWORD *)(v8 + 8) == *(_QWORD *)(a2 + 8) && *(_QWORD *)(v8 + 24) == *(_QWORD *)(a2 + 16)) )
  {
    if ( v4 == a1[59] )
    {
      a1[59] = v4 - 1;
      v15 = *(_QWORD *)(v8 + 8);
      v16 = *(_QWORD *)(a2 + 8);
      *(_QWORD *)(v8 + 24) = *(_QWORD *)(a2 + 24);
      if ( v15 != v16 )
        sub_100527448();
      return 0;
    }
    else
    {
      v7 = 0;
      *(_QWORD *)(v8 + 24) = *(_QWORD *)(a2 + 24);
    }
  }
  else if ( !nghttp3_ringbuf_full((__int64)(a1 + 21))
         || ((unsigned __int64)(2 * v4) <= 4 ? (v10 = 4) : (v10 = 2 * v4),
             v7 = nghttp3_ringbuf_reserve(a1 + 21, v10),
             !(_DWORD)v7) )
  {
    v11 = nghttp3_ringbuf_push_back(a1 + 21);
    v7 = 0;
    v12 = *(_QWORD *)(a2 + 32);
    v13 = *(_OWORD *)(a2 + 16);
    *(_OWORD *)v11 = *(_OWORD *)a2;
    *(_OWORD *)(v11 + 16) = v13;
    *(_QWORD *)(v11 + 32) = v12;
  }
  return v7;
}
