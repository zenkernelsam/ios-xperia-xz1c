// _nghttp2_hd_inflate_hd_nv @ 0x100455220
__int64 __fastcall nghttp2_hd_inflate_hd_nv(__int64 a1, __int64 a2, _DWORD *a3, _BYTE *a4, __int64 a5, int a6)
{
  __int64 v6; // x27
  __int64 v13; // x26
  _BYTE *v14; // x25
  _BYTE *v15; // x22
  __int64 v16; // x8
  int v17; // w9
  int v18; // w10
  _BYTE *v19; // x0
  __int64 v20; // x8
  __int64 v21; // x0
  unsigned __int64 v22; // x8
  __int64 v23; // x0
  unsigned __int64 v24; // x8
  __int64 v25; // x8
  __int64 v26; // d0
  __int64 v27; // x5
  __int64 v28; // x0
  __int64 v29; // x4
  __int64 v30; // x0
  int v31; // w0
  __int64 v32; // x0
  __int64 v33; // x8
  int v34; // w9
  _BYTE *v35; // x0
  __int64 v36; // x8
  __int64 v37; // x0
  int v39; // [xsp+4h] [xbp-8Ch] BYREF
  __int128 v40; // [xsp+8h] [xbp-88h] BYREF
  __int64 v41; // [xsp+18h] [xbp-78h]

  v39 = 0;
  if ( *(_BYTE *)(a1 + 60) )
    return -523;
  v13 = *(_QWORD *)(a1 + 32);
  nghttp2_rcbuf_decref(*(_QWORD *)(a1 + 176));
  nghttp2_rcbuf_decref(*(_QWORD *)(a1 + 168));
  *(_QWORD *)(a1 + 168) = 0;
  *(_QWORD *)(a1 + 176) = 0;
  v14 = a4;
  *a3 = 0;
  if ( a5 )
  {
    v14 = &a4[a5];
    v15 = a4;
    do
    {
      LOBYTE(v16) = 0;
      v17 = *(_DWORD *)(a1 + 228);
      if ( v17 > 5 )
      {
        if ( v17 < 9 )
        {
          if ( v17 != 6 )
          {
            if ( v17 == 7 )
            {
              v30 = sub_1004558A8(a1, a1 + 72, v15, v14);
              v6 = v30;
              if ( v30 < 0 )
                goto LABEL_92;
              v15 += v30;
              v16 = *(_QWORD *)(a1 + 184);
              if ( v16 )
                goto LABEL_90;
              **(_BYTE **)(a1 + 96) = 0;
            }
            else
            {
              if ( (unsigned __int64)(v14 - v15) >= *(_QWORD *)(a1 + 184) )
                v6 = *(_QWORD *)(a1 + 184);
              else
                v6 = v14 - v15;
              v19 = (_BYTE *)nghttp2_cpymem(*(void **)(a1 + 96));
              *(_QWORD *)(a1 + 96) = v19;
              v20 = *(_QWORD *)(a1 + 184);
              *(_QWORD *)(a1 + 184) = v20 - v6;
              if ( v6 < 0 )
                goto LABEL_92;
              v15 += v6;
              if ( v20 != v6 )
                goto LABEL_90;
              LOBYTE(v16) = 0;
              *v19 = 0;
            }
            *(_QWORD *)(*(_QWORD *)(a1 + 152) + 24LL) = *(_QWORD *)(a1 + 96) - *(_QWORD *)(a1 + 88);
LABEL_71:
            *(_DWORD *)(a1 + 228) = 9;
            continue;
          }
          goto LABEL_23;
        }
        if ( v17 <= 9 )
        {
          *(_BYTE *)(a1 + 232) = *v15 >> 7;
          *(_DWORD *)(a1 + 228) = 10;
          *(_QWORD *)(a1 + 184) = 0;
          *(_QWORD *)(a1 + 216) = 0;
LABEL_36:
          v39 = 0;
          v23 = sub_100455838(a1, &v39, v15, v14, 7, 0x10000);
          v6 = v23;
          if ( v23 < 0 )
            goto LABEL_92;
          v15 += v23;
          if ( !v39 )
            goto LABEL_90;
          if ( *(_BYTE *)(a1 + 232) )
          {
            nghttp2_hd_huff_decode_context_init(a1 + 64);
            *(_DWORD *)(a1 + 228) = 11;
            v24 = 8LL * *(_QWORD *)(a1 + 184) / 5uLL;
          }
          else
          {
            *(_DWORD *)(a1 + 228) = 12;
            v24 = *(_QWORD *)(a1 + 184);
          }
          v31 = nghttp2_rcbuf_new(a1 + 160, v24 + 1, v13);
          if ( v31 )
            goto LABEL_102;
          nghttp2_buf_wrap_init(
            (_QWORD *)(a1 + 112),
            *(_QWORD *)(*(_QWORD *)(a1 + 160) + 16LL),
            *(_QWORD *)(*(_QWORD *)(a1 + 160) + 24LL));
          LOBYTE(v16) = 1;
          continue;
        }
        switch ( v17 )
        {
          case 10:
            goto LABEL_36;
          case 11:
            v37 = sub_1004558A8(a1, a1 + 112, v15, v14);
            v6 = v37;
            if ( v37 < 0 )
              goto LABEL_92;
            v15 += v37;
            if ( *(_QWORD *)(a1 + 184) )
              goto LABEL_90;
            **(_BYTE **)(a1 + 136) = 0;
LABEL_98:
            *(_QWORD *)(*(_QWORD *)(a1 + 160) + 24LL) = *(_QWORD *)(a1 + 136) - *(_QWORD *)(a1 + 128);
            if ( *(_DWORD *)(a1 + 224) == 2 )
              v31 = sub_100455914(a1, a2);
            else
              v31 = sub_1004559B4(a1, a2);
            if ( !v31 )
            {
LABEL_95:
              *(_DWORD *)(a1 + 228) = 2;
              *a3 |= 2u;
              return v15 - a4;
            }
LABEL_102:
            v6 = v31;
LABEL_92:
            *(_BYTE *)(a1 + 60) = 1;
            return v6;
          case 12:
            if ( (unsigned __int64)(v14 - v15) >= *(_QWORD *)(a1 + 184) )
              v6 = *(_QWORD *)(a1 + 184);
            else
              v6 = v14 - v15;
            v35 = (_BYTE *)nghttp2_cpymem(*(void **)(a1 + 136));
            *(_QWORD *)(a1 + 136) = v35;
            v36 = *(_QWORD *)(a1 + 184);
            *(_QWORD *)(a1 + 184) = v36 - v6;
            if ( (v6 & 0x8000000000000000LL) == 0 )
            {
              v15 += v6;
              if ( v36 == v6 )
              {
                *v35 = 0;
                goto LABEL_98;
              }
LABEL_90:
              if ( a6 )
                goto LABEL_91;
              return v15 - a4;
            }
            goto LABEL_92;
        }
      }
      else
      {
        if ( v17 <= 2 )
        {
          if ( (unsigned int)(v17 - 1) >= 2 )
          {
            if ( v17 )
              continue;
            if ( (*v15 & 0xE0) != 0x20 )
              goto LABEL_91;
LABEL_34:
            *(_QWORD *)(a1 + 224) = 0x300000001LL;
          }
          else
          {
            v18 = (unsigned __int8)*v15;
            if ( (v18 & 0xE0) == 0x20 )
            {
              if ( v17 == 2 )
                goto LABEL_91;
              goto LABEL_34;
            }
            if ( (v18 & 0x80) != 0 )
            {
              *(_QWORD *)(a1 + 224) = 0x400000001LL;
            }
            else
            {
              if ( !*v15 || v18 == 16 )
              {
                v25 = 1;
                v26 = 0x500000002LL;
              }
              else
              {
                v25 = 1;
                v26 = 0x500000002LL;
                if ( v18 != 64 )
                {
                  v25 = 0;
                  v26 = 0x400000003LL;
                }
              }
              *(_QWORD *)(a1 + 224) = v26;
              *(_BYTE *)(a1 + 233) = (*v15 & 0x40) != 0;
              *(_BYTE *)(a1 + 234) = (*v15 & 0xF0) == 16;
              v15 += v25;
            }
          }
          LOBYTE(v16) = 0;
          *(_QWORD *)(a1 + 184) = 0;
          *(_QWORD *)(a1 + 216) = 0;
          continue;
        }
        if ( v17 != 3 )
        {
          if ( v17 == 4 )
          {
            if ( *(_DWORD *)(a1 + 224) == 1 )
            {
              v29 = 7;
            }
            else if ( *(_BYTE *)(a1 + 233) )
            {
              v29 = 6;
            }
            else
            {
              v29 = 4;
            }
            v39 = 0;
            v32 = sub_100455838(a1, &v39, v15, v14, v29, *(_QWORD *)(a1 + 24) + 61LL);
            v6 = v32;
            if ( v32 < 0 )
              goto LABEL_92;
            v15 += v32;
            if ( !v39 )
              goto LABEL_90;
            v33 = *(_QWORD *)(a1 + 184);
            if ( !v33 )
              goto LABEL_91;
            v34 = *(_DWORD *)(a1 + 224);
            *(_QWORD *)(a1 + 192) = v33 - 1;
            if ( v34 == 1 )
            {
              nghttp2_hd_table_get(a1, v33 - 1, (__int64)&v40);
              *(_OWORD *)a2 = v40;
              *(_QWORD *)(a2 + 16) = v41;
              goto LABEL_95;
            }
            LOBYTE(v16) = 0;
            goto LABEL_71;
          }
          *(_BYTE *)(a1 + 232) = *v15 >> 7;
          *(_DWORD *)(a1 + 228) = 6;
          *(_QWORD *)(a1 + 184) = 0;
          *(_QWORD *)(a1 + 216) = 0;
LABEL_23:
          v39 = 0;
          v21 = sub_100455838(a1, &v39, v15, v14, 7, 0x10000);
          v6 = v21;
          if ( v21 < 0 )
            goto LABEL_92;
          v15 += v21;
          if ( !v39 )
            goto LABEL_90;
          if ( *(_BYTE *)(a1 + 232) )
          {
            nghttp2_hd_huff_decode_context_init(a1 + 64);
            *(_DWORD *)(a1 + 228) = 7;
            v22 = 8LL * *(_QWORD *)(a1 + 184) / 5uLL;
          }
          else
          {
            *(_DWORD *)(a1 + 228) = 8;
            v22 = *(_QWORD *)(a1 + 184);
          }
          v31 = nghttp2_rcbuf_new(a1 + 152, v22 + 1, v13);
          if ( v31 )
            goto LABEL_102;
          nghttp2_buf_wrap_init(
            (_QWORD *)(a1 + 72),
            *(_QWORD *)(*(_QWORD *)(a1 + 152) + 16LL),
            *(_QWORD *)(*(_QWORD *)(a1 + 152) + 24LL));
          LOBYTE(v16) = 0;
          continue;
        }
        v39 = 0;
        if ( *(_QWORD *)(a1 + 208) >= *(_QWORD *)(a1 + 200) )
          v27 = *(_QWORD *)(a1 + 200);
        else
          v27 = *(_QWORD *)(a1 + 208);
        v28 = sub_100455838(a1, &v39, v15, v14, 5, v27);
        v6 = v28;
        if ( v28 < 0 )
          goto LABEL_92;
        v15 += v28;
        if ( !v39 )
          goto LABEL_90;
        *(_QWORD *)(a1 + 208) = 0xFFFFFFFFLL;
        *(_QWORD *)(a1 + 48) = *(_QWORD *)(a1 + 184);
        sub_1004549D8(a1, 0);
        LOBYTE(v16) = 0;
        *(_DWORD *)(a1 + 228) = 1;
      }
    }
    while ( v15 != v14 || (v16 & 1) != 0 );
  }
  if ( a6 )
  {
    if ( (unsigned int)(*(_DWORD *)(a1 + 228) - 1) > 1 )
    {
LABEL_91:
      v6 = -523;
      goto LABEL_92;
    }
    *a3 |= 1u;
  }
  return v14 - a4;
}
