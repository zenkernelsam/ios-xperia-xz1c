// _nghttp2_session_add_item @ 0x1004597ec size=0x180
__int64 __fastcall nghttp2_session_add_item(__int64 a1, __int64 a2)
{
  __int64 v4; // x0
  __int64 v5; // x21
  unsigned int v6; // w8
  __int64 v7; // x20
  _BYTE *v8; // x8
  __int64 v9; // x0

  v4 = nghttp2_map_find(a1, *(unsigned int *)(a2 + 8));
  if ( !v4 || (*(_BYTE *)(v4 + 116) & 2) != 0 )
  {
    v5 = 0;
  }
  else if ( *(_DWORD *)v4 == 5 )
  {
    v5 = 0;
  }
  else
  {
    v5 = v4;
  }
  v6 = *(unsigned __int8 *)(a2 + 12);
  if ( v6 > 3 )
  {
    if ( *(unsigned __int8 *)(a2 + 12) <= 5u )
    {
      if ( v6 != 4 )
      {
        if ( v6 == 5 )
        {
          if ( v5 )
          {
            if ( !nghttp2_session_open_stream(a1, *(unsigned int *)(a2 + 40), 0, 4, *(_QWORD *)(a2 + 120)) )
              return 4294966395LL;
            goto LABEL_34;
          }
          return 4294966786LL;
        }
        goto LABEL_34;
      }
      goto LABEL_24;
    }
    if ( v6 == 6 )
    {
LABEL_24:
      v9 = a1 + 56;
LABEL_35:
      nghttp2_outbound_queue_push(v9, a2);
      v7 = 0;
      *(_BYTE *)(a2 + 152) = 1;
      return v7;
    }
    if ( v6 == 8 )
    {
      if ( v5 )
      {
        v8 = (_BYTE *)(v5 + 119);
      }
      else
      {
        if ( *(_DWORD *)(a2 + 8) )
          goto LABEL_34;
        v8 = (_BYTE *)(a1 + 2741);
      }
      *v8 = 1;
    }
LABEL_34:
    v9 = a1 + 80;
    goto LABEL_35;
  }
  if ( *(_BYTE *)(a2 + 12) )
  {
    if ( v6 != 1 )
    {
      if ( v6 == 3 && v5 )
        *(_DWORD *)v5 = 3;
      goto LABEL_34;
    }
    if ( !*(_DWORD *)(a2 + 56) || v5 && *(_DWORD *)v5 == 4 )
    {
      v9 = a1 + 104;
      goto LABEL_35;
    }
    goto LABEL_34;
  }
  if ( !v5 )
    return 4294966786LL;
  if ( *(_QWORD *)(v5 + 64) )
    return 4294966767LL;
  nghttp2_stream_attach_item(v5, a2);
  v7 = sub_10045F344(a1, v5);
  if ( (_DWORD)v7 )
    nghttp2_stream_detach_item(v5);
  return v7;
}