// _nghttp3_tnode_schedule @ 0x10046e0d8
__int64 __fastcall nghttp3_tnode_schedule(__int64 a1, __int64 *a2, unsigned __int64 a3)
{
  unsigned __int64 v6; // x22
  __int64 v8; // x1
  __int64 v9; // x8
  __int64 v10; // x10
  __int64 v11; // x9

  v6 = a3 / 0x320;
  if ( *(_QWORD *)a1 == -1 )
  {
    if ( nghttp3_pq_empty((__int64)a2) )
    {
      v9 = 0;
      if ( a3 )
      {
LABEL_8:
        if ( v6 <= 1 )
          v10 = 1;
        else
          v10 = v6;
        if ( *(_BYTE *)(a1 + 28) )
          v11 = v10;
        else
          v11 = 0;
        goto LABEL_20;
      }
    }
    else
    {
      v9 = *(_QWORD *)(nghttp3_pq_top(a2, v8) + 16);
      if ( a3 )
        goto LABEL_8;
    }
    v11 = 0;
    goto LABEL_20;
  }
  if ( !a3 || !*(_BYTE *)(a1 + 28) || nghttp3_pq_size((__int64)a2) == 1 )
    return 0;
  nghttp3_pq_remove((__int64)a2, (_QWORD *)a1);
  *(_QWORD *)a1 = -1;
  if ( v6 <= 1 )
    v9 = 1;
  else
    v9 = v6;
  v11 = *(_QWORD *)(a1 + 16);
LABEL_20:
  *(_QWORD *)(a1 + 16) = v11 + v9;
  return nghttp3_pq_push(a2, (unsigned __int64 *)a1);
}
