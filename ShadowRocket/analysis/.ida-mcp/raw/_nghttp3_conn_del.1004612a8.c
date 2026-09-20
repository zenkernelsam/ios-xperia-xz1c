// _nghttp3_conn_del @ 0x1004612a8
__int64 __fastcall nghttp3_conn_del(__int64 result)
{
  __int64 v1; // x19
  __int64 i; // x20

  if ( result )
  {
    v1 = result;
    nghttp3_buf_free(result + 2472, *(_QWORD *)(result + 2088));
    nghttp3_buf_free(v1 + 2440, *(_QWORD *)(v1 + 2088));
    nghttp3_idtr_free(v1 + 2208);
    for ( i = 1768; i != 2088; i += 40 )
      nghttp3_pq_free(v1 + i);
    nghttp3_pq_free(v1 + 1688);
    nghttp3_qpack_encoder_free(v1 + 656);
    nghttp3_qpack_decoder_free(v1 + 344);
    nghttp3_map_each(v1 + 288, sub_10046135C, 0);
    nghttp3_map_free(v1 + 288);
    nghttp3_objalloc_free(v1 + 64);
    nghttp3_objalloc_free(v1);
    nghttp3_mem_free(*(_QWORD *)(v1 + 2088));
    return nghttp3_mem_free(*(_QWORD *)(v1 + 2088));
  }
  return result;
}
