// _nghttp3_qpack_context_dtable_add @ 0x100469c68
__int64 __fastcall nghttp3_qpack_context_dtable_add(__int64 a1, _QWORD *a2, __int64 a3, int a4)
{
  unsigned __int64 v4; // x25
  unsigned __int64 v5; // x8
  __int64 v10; // x21
  __int64 v11; // x8
  __int64 v12; // x0
  __int64 v13; // x24
  __int64 *v14; // x9
  __int64 v15; // x8
  __int64 v16; // x9
  __int64 v17; // x0
  __int64 v18; // x24
  __int64 v19; // x8
  __int64 v20; // x9
  __int64 v21; // x10
  __int64 v22; // x1
  __int64 v23; // x0
  __int64 v24; // x22
  __int64 v25; // x8
  __int64 v26; // x9

  v4 = *(_QWORD *)(*a2 + 16LL) + *(_QWORD *)(a2[1] + 16LL) + 32LL;
  v5 = *(_QWORD *)(a1 + 80);
  if ( v4 > v5 )
    sub_100526D40();
  v10 = *(_QWORD *)(a1 + 48);
  if ( *(_QWORD *)(a1 + 56) + v4 > v5 )
  {
    do
    {
      v11 = *(_QWORD *)(a1 + 40);
      if ( !v11 )
        sub_100526D18();
      v12 = nghttp3_ringbuf_get(a1, v11 - 1);
      v13 = *(_QWORD *)v12;
      *(_QWORD *)(a1 + 56) = *(_QWORD *)(a1 + 56)
                           - (*(_QWORD *)(**(_QWORD **)v12 + 16LL)
                            + *(_QWORD *)(*(_QWORD *)(*(_QWORD *)v12 + 8LL) + 16LL))
                           - 32LL;
      nghttp3_ringbuf_pop_back(a1);
      if ( a3 )
      {
        v14 = (__int64 *)(a3 + 8LL * (*(_DWORD *)(v13 + 48) & 0x3F));
        v15 = *v14;
        if ( *v14 )
        {
          if ( v15 == v13 )
          {
LABEL_10:
            *v14 = *(_QWORD *)(v13 + 24);
            *(_QWORD *)(v13 + 24) = 0;
          }
          else
          {
            while ( 1 )
            {
              v16 = v15;
              v15 = *(_QWORD *)(v15 + 24);
              if ( !v15 )
                break;
              if ( v15 == v13 )
              {
                v14 = (__int64 *)(v16 + 24);
                goto LABEL_10;
              }
            }
          }
        }
      }
      nghttp3_rcbuf_decref(*(_QWORD *)(v13 + 8));
      nghttp3_rcbuf_decref(*(_QWORD *)v13);
      nghttp3_mem_free(v10, v13);
    }
    while ( *(_QWORD *)(a1 + 56) + v4 > *(_QWORD *)(a1 + 80) );
  }
  v17 = nghttp3_mem_malloc(v10, 56);
  if ( !v17 )
    return 4294966395LL;
  v18 = v17;
  v19 = *(_QWORD *)(a1 + 64);
  v20 = *(_QWORD *)(a1 + 96);
  *(_QWORD *)(a1 + 96) = v20 + 1;
  v21 = a2[2];
  *(_OWORD *)v17 = *(_OWORD *)a2;
  *(_QWORD *)(v17 + 16) = v21;
  *(_QWORD *)(v17 + 24) = 0;
  *(_QWORD *)(v17 + 32) = v19;
  *(_QWORD *)(v17 + 40) = v20;
  *(_DWORD *)(v17 + 48) = a4;
  nghttp3_rcbuf_incref(*(_QWORD *)v17);
  nghttp3_rcbuf_incref(*(_QWORD *)(v18 + 8));
  if ( (unsigned int)nghttp3_ringbuf_full(a1)
    && ((unsigned __int64)(2LL * *(_QWORD *)(a1 + 40)) <= 0x80 ? (v22 = 128) : (v22 = 2LL * *(_QWORD *)(a1 + 40)),
        v23 = nghttp3_ringbuf_reserve(a1, v22),
        (_DWORD)v23) )
  {
    v24 = v23;
    nghttp3_rcbuf_decref(*(_QWORD *)(v18 + 8));
    nghttp3_rcbuf_decref(*(_QWORD *)v18);
    nghttp3_mem_free(v10, v18);
  }
  else
  {
    *(_QWORD *)nghttp3_ringbuf_push_front(a1) = v18;
    if ( a3 )
    {
      v25 = *(_DWORD *)(v18 + 48) & 0x3F;
      v26 = *(_QWORD *)(a3 + 8 * v25);
      if ( v26 )
        *(_QWORD *)(v18 + 24) = v26;
      *(_QWORD *)(a3 + 8 * v25) = v18;
    }
    v24 = 0;
    *(int64x2_t *)(a1 + 56) = vaddq_s64(*(int64x2_t *)(a1 + 56), vdupq_n_s64(v4));
  }
  return v24;
}
