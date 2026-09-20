// _nghttp2_session_pop_next_ob_item @ 0x100459ef8 size=0xa8
__int64 __fastcall nghttp2_session_pop_next_ob_item(__int64 a1)
{
  __int64 v1; // x8
  __int64 v2; // x19
  __int64 v4; // x20
  __int64 v5; // x21
  __int64 v6; // x0

  v1 = a1 + 56;
  v2 = *(_QWORD *)(a1 + 56);
  if ( v2
    || (v1 = a1 + 80, (v2 = *(_QWORD *)(a1 + 80)) != 0)
    || *(_QWORD *)(a1 + 2504) < (unsigned __int64)*(unsigned int *)(a1 + 2668)
    && (v1 = a1 + 104, (v2 = *(_QWORD *)(a1 + 104)) != 0) )
  {
    nghttp2_outbound_queue_pop(v1);
    *(_BYTE *)(v2 + 152) = 0;
  }
  else if ( *(int *)(a1 + 2636) < 1 )
  {
    return 0;
  }
  else
  {
    v4 = a1 + 128;
    v5 = 8;
    while ( 1 )
    {
      v6 = nghttp2_pq_top(v4);
      if ( v6 )
        break;
      v2 = 0;
      v4 += 40;
      if ( !--v5 )
        return v2;
    }
    return *(_QWORD *)(v6 + 56);
  }
  return v2;
}