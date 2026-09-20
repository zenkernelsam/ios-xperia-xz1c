// _nghttp3_qpack_encoder_shrink_dtable @ 0x10046712c
__int64 __fastcall nghttp3_qpack_encoder_shrink_dtable(__int64 result)
{
  _QWORD *v1; // x19
  __int64 v2; // x20
  __int64 v3; // x21
  _QWORD *v4; // x22
  _QWORD *v5; // x9
  _QWORD *v6; // x8
  _QWORD *v7; // x9

  if ( *(_QWORD *)(result + 56) > *(_QWORD *)(result + 80) )
  {
    v1 = (_QWORD *)result;
    v2 = *(_QWORD *)(result + 48);
    result = nghttp3_pq_empty(result + 808);
    if ( (_DWORD)result )
    {
      v3 = -1;
    }
    else
    {
      result = nghttp3_qpack_encoder_get_min_cnt((__int64)v1);
      v3 = result;
    }
    for ( ; v1[7] > v1[10]; result = nghttp3_mem_free(v2, (__int64)v4) )
    {
      result = nghttp3_ringbuf_get(v1, v1[5] - 1LL);
      v4 = *(_QWORD **)result;
      if ( *(_QWORD *)(*(_QWORD *)result + 40LL) + 1LL == v3 )
        break;
      v1[7] = v1[7] - (*(_QWORD *)(*v4 + 16LL) + *(_QWORD *)(v4[1] + 16LL)) - 32LL;
      nghttp3_ringbuf_pop_back(v1);
      v5 = &v1[((_DWORD)v4[6] & 0x3F) + 14];
      v6 = (_QWORD *)*v5;
      if ( *v5 )
      {
        if ( v6 == v4 )
        {
LABEL_12:
          *v5 = v4[3];
          v4[3] = 0;
        }
        else
        {
          while ( 1 )
          {
            v7 = v6;
            v6 = (_QWORD *)v6[3];
            if ( !v6 )
              break;
            if ( v6 == v4 )
            {
              v5 = v7 + 3;
              goto LABEL_12;
            }
          }
        }
      }
      nghttp3_rcbuf_decref(v4[1]);
      nghttp3_rcbuf_decref(*v4);
    }
  }
  return result;
}
