// _nghttp2_session_add_settings @ 0x10045bb20 size=0x2bc
__int64 __fastcall nghttp2_session_add_settings(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v4; // x20
  int v8; // w26
  bool v9; // w27
  _DWORD *v10; // x8
  __int64 v11; // x9
  __int64 v12; // x25
  __int64 v13; // x0
  __int64 v14; // x23
  __int64 v15; // x25
  __int64 v16; // x0
  _QWORD *v17; // x24
  __int64 v18; // x0
  __int64 v19; // x0
  _QWORD *v20; // x8
  _QWORD *v21; // x9
  _DWORD *v22; // x8
  _DWORD *v23; // x9
  __int64 v24; // x10
  _DWORD *v25; // x9
  __int64 v26; // x10
  char v27; // w8

  v4 = a4;
  v8 = *(unsigned __int8 *)(a1 + 2738);
  if ( (a2 & 1) != 0 )
  {
    if ( !a4 )
    {
      if ( *(_QWORD *)(a1 + 2560) >= *(_QWORD *)(a1 + 2568) )
        return 4294966392LL;
      if ( (unsigned int)nghttp2_iv_check(a3, 0) )
        goto LABEL_15;
    }
    return 4294966795LL;
  }
  if ( !(unsigned int)nghttp2_iv_check(a3, a4) )
    return 4294966795LL;
  v9 = v4 == 0;
  if ( !v4 )
  {
LABEL_15:
    v9 = 1;
    goto LABEL_16;
  }
  v10 = (_DWORD *)(a3 + 4);
  v11 = v4;
  do
  {
    if ( *(v10 - 1) == 9 )
    {
      if ( v8 == 255 )
      {
        v8 = *(unsigned __int8 *)v10;
      }
      else if ( *v10 != v8 )
      {
        return 4294966795LL;
      }
    }
    v10 += 2;
    --v11;
  }
  while ( v11 );
LABEL_16:
  v13 = nghttp2_mem_malloc(a1 + 2376, 160);
  if ( !v13 )
    return 4294966395LL;
  v14 = v13;
  if ( v9 )
  {
    v15 = 0;
  }
  else
  {
    v15 = nghttp2_frame_iv_copy(a3, v4, a1 + 2376);
    if ( !v15 )
    {
LABEL_57:
      nghttp2_mem_free(a1 + 2376, v14);
      return 4294966395LL;
    }
  }
  if ( (a2 & 1) != 0 )
  {
    v17 = 0;
    goto LABEL_28;
  }
  v16 = nghttp2_mem_malloc(a1 + 2376, 24);
  if ( !v16 )
  {
LABEL_56:
    nghttp2_mem_free(a1 + 2376, v15);
    goto LABEL_57;
  }
  v17 = (_QWORD *)v16;
  if ( !v9 )
  {
    v18 = nghttp2_frame_iv_copy(a3, v4, a1 + 2376);
    v17[1] = v18;
    if ( v18 )
      goto LABEL_27;
    nghttp2_mem_free(a1 + 2376, v17);
    goto LABEL_56;
  }
  *(_QWORD *)(v16 + 8) = 0;
LABEL_27:
  v17[2] = v4;
  *v17 = 0;
LABEL_28:
  nghttp2_outbound_item_init(v14);
  nghttp2_frame_settings_init(v14, a2, v15, v4);
  v19 = nghttp2_session_add_item(a1, v14);
  if ( (_DWORD)v19 )
  {
    v12 = v19;
    if ( (int)v19 >= -900 )
      sub_100525580();
    sub_1004594EC(v17, a1 + 2376);
    nghttp2_frame_settings_free(v14, a1 + 2376);
    nghttp2_mem_free(a1 + 2376, v14);
  }
  else
  {
    if ( (a2 & 1) != 0 )
    {
      ++*(_QWORD *)(a1 + 2560);
    }
    else
    {
      v20 = (_QWORD *)(a1 + 2424);
      do
      {
        v21 = v20;
        v20 = (_QWORD *)*v20;
      }
      while ( v20 );
      *v21 = v17;
    }
    if ( !v9 )
    {
      v22 = (_DWORD *)(a3 + 8 * v4 - 4);
      v23 = v22;
      v24 = v4;
      while ( *(v23 - 1) != 3 )
      {
        v23 -= 2;
        if ( !--v24 )
          goto LABEL_42;
      }
      *(_DWORD *)(a1 + 2728) = *v23;
LABEL_42:
      v25 = (_DWORD *)(a3 + 8 * v4 - 4);
      v26 = v4;
      do
      {
        if ( *(v25 - 1) == 2 )
        {
          *(_BYTE *)(a1 + 2736) = *v25;
          break;
        }
        v25 -= 2;
        --v26;
      }
      while ( v26 );
      while ( *(v22 - 1) != 8 )
      {
        v22 -= 2;
        if ( !--v4 )
          goto LABEL_51;
      }
      *(_BYTE *)(a1 + 2737) = *v22;
    }
LABEL_51:
    v12 = 0;
    if ( v8 == 255 )
      v27 = 0;
    else
      v27 = v8;
    *(_BYTE *)(a1 + 2738) = v27;
  }
  return v12;
}