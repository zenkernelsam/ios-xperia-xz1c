// _nghttp2_session_on_settings_received @ 0x10045b714 size=0x40c
__int64 __fastcall nghttp2_session_on_settings_received(__int64 a1, __int64 a2, int a3)
{
  const char *v5; // x3
  __int64 v6; // x2
  __int64 v9; // x24
  unsigned __int64 i; // x25
  __int64 v11; // x8
  int v12; // w9
  unsigned int v13; // w8
  bool v14; // zf
  __int64 v15; // x28
  int v16; // w8
  int v17; // w9
  __int64 v18; // x0
  __int64 updated; // x23
  unsigned int v20; // w8
  int v21; // w9
  __int64 v22; // x28
  __int64 v23; // x0
  int v24; // w8
  unsigned int v25; // w8
  __int64 v27; // x0
  __int64 v28; // x0
  __int64 v29; // x1
  __int64 v30; // x2
  _QWORD *v31; // x21
  __int64 v32; // x1
  unsigned int (__fastcall *v33)(__int64, __int64, _QWORD); // x8
  const char *v34; // x3
  __int64 v35; // [xsp+0h] [xbp-60h] BYREF
  int v36; // [xsp+8h] [xbp-58h]
  int v37; // [xsp+Ch] [xbp-54h]

  if ( *(_DWORD *)(a2 + 8) )
  {
    v5 = "SETTINGS: stream_id != 0";
LABEL_3:
    v6 = 4294966791LL;
    return sub_10045B4C8(a1, a2, v6, v5);
  }
  if ( (*(_BYTE *)(a2 + 13) & 1) == 0 )
  {
    if ( !*(_BYTE *)(a1 + 2656) )
    {
      *(_DWORD *)(a1 + 2668) = -1;
      *(_BYTE *)(a1 + 2656) = 1;
    }
    if ( *(_QWORD *)(a2 + 16) )
    {
      v9 = 0;
      for ( i = 0; i < *(_QWORD *)(a2 + 16); ++i )
      {
        v11 = *(_QWORD *)(a2 + 24);
        v12 = *(_DWORD *)(v11 + v9);
        if ( v12 > 4 )
        {
          if ( v12 > 7 )
          {
            if ( v12 == 8 )
            {
              v25 = *(_DWORD *)(v11 + v9 + 4);
              if ( v25 >= 2 )
              {
                v34 = "SETTINGS: invalid SETTINGS_ENABLE_CONNECT_PROTOCOL";
                goto LABEL_78;
              }
              if ( !*(_BYTE *)(a1 + 2739) && !v25 && *(_DWORD *)(a1 + 2684) != 0 )
              {
                v34 = "SETTINGS: server attempted to disable SETTINGS_ENABLE_CONNECT_PROTOCOL";
LABEL_78:
                v28 = a1;
                v29 = a2;
                v30 = 4294966791LL;
                return sub_10045B4C8(v28, v29, v30, v34);
              }
              *(_DWORD *)(a1 + 2684) = v25;
            }
            else if ( v12 == 9 )
            {
              v20 = *(_DWORD *)(v11 + v9 + 4);
              if ( v20 >= 2 )
              {
                v34 = "SETTINGS: invalid SETTINGS_NO_RFC7540_PRIORITIES";
                goto LABEL_78;
              }
              v21 = *(_DWORD *)(a1 + 2688);
              if ( v21 != -1 && v21 != v20 )
              {
                v34 = "SETTINGS: SETTINGS_NO_RFC7540_PRIORITIES cannot be changed";
                goto LABEL_78;
              }
              *(_DWORD *)(a1 + 2688) = v20;
            }
          }
          else if ( v12 == 5 )
          {
            v24 = *(_DWORD *)(v11 + v9 + 4);
            if ( (unsigned int)(v24 - 0x1000000) <= 0xFF003FFF )
            {
              v34 = "SETTINGS: invalid SETTINGS_MAX_FRAME_SIZE";
              goto LABEL_78;
            }
            *(_DWORD *)(a1 + 2676) = v24;
          }
          else if ( v12 == 6 )
          {
            *(_DWORD *)(a1 + 2680) = *(_DWORD *)(v11 + v9 + 4);
          }
        }
        else if ( v12 > 2 )
        {
          if ( v12 == 3 )
          {
            *(_DWORD *)(a1 + 2668) = *(_DWORD *)(v11 + v9 + 4);
          }
          else
          {
            v15 = v11 + v9;
            v16 = *(_DWORD *)(v11 + v9 + 4);
            if ( v16 < 0 )
            {
              v34 = "SETTINGS: too large SETTINGS_INITIAL_WINDOW_SIZE";
              v28 = a1;
              v29 = a2;
              v30 = 4294966772LL;
              return sub_10045B4C8(v28, v29, v30, v34);
            }
            v35 = a1;
            v17 = *(_DWORD *)(a1 + 2672);
            v36 = v16;
            v37 = v17;
            v18 = nghttp2_map_each(a1, sub_10045F740, &v35);
            updated = v18;
            if ( (int)v18 < -900 )
              return updated;
            if ( (_DWORD)v18 )
            {
              v28 = a1;
              v29 = a2;
              v30 = 4294966772LL;
              goto LABEL_77;
            }
            *(_DWORD *)(a1 + 2672) = *(_DWORD *)(v15 + 4);
          }
        }
        else if ( v12 == 1 )
        {
          v22 = v11 + v9;
          v23 = nghttp2_hd_deflate_change_table_size(a1 + 792, *(unsigned int *)(v11 + v9 + 4));
          if ( (_DWORD)v23 )
          {
            updated = v23;
            if ( (int)v23 < -900 )
              return updated;
            v28 = a1;
            v29 = a2;
            v30 = 4294966773LL;
            goto LABEL_77;
          }
          *(_DWORD *)(a1 + 2660) = *(_DWORD *)(v22 + 4);
        }
        else if ( v12 == 2 )
        {
          v13 = *(_DWORD *)(v11 + v9 + 4);
          if ( v13 >= 2 )
          {
            v34 = "SETTINGS: invalid SETTINGS_ENBLE_PUSH";
            goto LABEL_78;
          }
          if ( v13 )
            v14 = *(_BYTE *)(a1 + 2739) == 0;
          else
            v14 = 0;
          if ( v14 )
          {
            v34 = "SETTINGS: server attempted to enable push";
            goto LABEL_78;
          }
          *(_DWORD *)(a1 + 2664) = v13;
        }
        v9 += 8;
      }
    }
    if ( *(_DWORD *)(a1 + 2688) == -1 )
      *(_DWORD *)(a1 + 2688) = 0;
    if ( !a3 && !(unsigned int)sub_100459EB0(a1) )
    {
      v27 = nghttp2_session_add_settings(a1, 1, 0, 0);
      if ( (_DWORD)v27 )
      {
        updated = v27;
        if ( (int)v27 >= -900 )
        {
          v28 = a1;
          v29 = a2;
          v30 = 4294966762LL;
LABEL_77:
          v34 = 0;
          return sub_10045B4C8(v28, v29, v30, v34);
        }
        return updated;
      }
    }
    goto LABEL_62;
  }
  if ( *(_QWORD *)(a2 + 16) )
  {
    v5 = "SETTINGS: ACK and payload != 0";
    v6 = 4294966774LL;
    return sub_10045B4C8(a1, a2, v6, v5);
  }
  v31 = *(_QWORD **)(a1 + 2424);
  if ( !v31 )
  {
    v5 = "SETTINGS: unexpected ACK";
    goto LABEL_3;
  }
  updated = nghttp2_session_update_local_settings(a1, v31[1], v31[2]);
  v32 = v31[1];
  *(_QWORD *)(a1 + 2424) = *v31;
  nghttp2_mem_free(a1 + 2376, v32);
  nghttp2_mem_free(a1 + 2376, v31);
  if ( !(_DWORD)updated )
  {
LABEL_62:
    v33 = *(unsigned int (__fastcall **)(__int64, __int64, _QWORD))(a1 + 2176);
    if ( v33 && v33(a1, a2, *(_QWORD *)(a1 + 2416)) )
      return 4294966394LL;
    else
      return 0;
  }
  if ( (int)updated >= -900 )
    return sub_10045B4C8(a1, a2, updated, 0);
  return updated;
}