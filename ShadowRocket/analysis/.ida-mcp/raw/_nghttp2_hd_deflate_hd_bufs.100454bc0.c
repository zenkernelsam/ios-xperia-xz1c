// _nghttp2_hd_deflate_hd_bufs @ 0x100454bc0
__int64 __fastcall nghttp2_hd_deflate_hd_bufs(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v4; // x21
  __int64 v8; // x26
  unsigned __int64 v9; // x1
  __int64 v10; // x0
  __int64 v11; // x22
  unsigned __int8 **v12; // x24
  __int64 v13; // x20
  size_t v14; // x21
  unsigned int v15; // w0
  unsigned int v16; // w27
  unsigned __int64 v17; // x25
  __int64 v18; // x28
  unsigned __int8 *v19; // x8
  size_t v20; // x9
  int v21; // t1
  __int64 v22; // x20
  _QWORD *v23; // x19
  _QWORD *v24; // x26
  _QWORD *v25; // x23
  __int64 v26; // x8
  size_t v27; // x2
  const void **v28; // x23
  __int64 v29; // x19
  __int64 v30; // x23
  __int64 v31; // x0
  int v32; // w21
  __int64 v33; // x0
  __int64 v34; // x8
  unsigned __int64 v35; // x2
  unsigned __int64 v36; // x8
  unsigned __int64 v37; // x9
  unsigned __int64 v38; // x10
  _BYTE *v39; // x9
  unsigned __int64 v40; // x10
  __int64 v42; // [xsp+10h] [xbp-C0h]
  __int64 v43; // [xsp+18h] [xbp-B8h]
  __int64 v44; // [xsp+20h] [xbp-B0h]
  __int64 v45; // [xsp+28h] [xbp-A8h]
  __int64 v46; // [xsp+30h] [xbp-A0h]
  __int64 v47; // [xsp+38h] [xbp-98h]
  unsigned __int8 *__s2; // [xsp+40h] [xbp-90h]
  __int64 v49[3]; // [xsp+48h] [xbp-88h] BYREF
  __int64 v50; // [xsp+60h] [xbp-70h] BYREF
  __int64 v51; // [xsp+68h] [xbp-68h] BYREF
  unsigned int v52; // [xsp+70h] [xbp-60h]
  char v53; // [xsp+74h] [xbp-5Ch]

  if ( *(_BYTE *)(a1 + 60) )
    return 4294966773LL;
  v8 = a1;
  if ( *(_BYTE *)(a1 + 1104) )
  {
    if ( (v9 = *(_QWORD *)(a1 + 1096),
          *(_BYTE *)(a1 + 1104) = 0,
          *(_QWORD *)(a1 + 1096) = 0xFFFFFFFFLL,
          *(_QWORD *)(a1 + 48) > v9)
      && (v10 = sub_10045510C(a2), (_DWORD)v10)
      || (v10 = sub_10045510C(a2), (_DWORD)v10) )
    {
LABEL_7:
      v4 = v10;
      goto LABEL_8;
    }
  }
  if ( !a4 )
    return 0;
  v42 = v8;
  v43 = a4;
  v11 = 0;
  v47 = v8 + 64;
  v44 = a2;
  v45 = a3;
LABEL_11:
  v12 = (unsigned __int8 **)(a3 + 40 * v11);
  v13 = *(_QWORD *)(v8 + 32);
  v14 = (size_t)v12[2];
  __s2 = *v12;
  v15 = sub_100455D50();
  v16 = v15;
  v17 = v15;
  v46 = v13;
  if ( v15 == -1 )
  {
    v18 = 2166136261LL;
    if ( !v14 )
      goto LABEL_22;
    v19 = __s2;
    v20 = v14;
    do
    {
      v21 = *v19++;
      v18 = 16777619 * ((unsigned int)v18 ^ v21);
      --v20;
    }
    while ( v20 );
  }
  else if ( v15 > 0x3C )
  {
    v18 = 0;
  }
  else
  {
    v18 = *((unsigned int *)&unk_100732808 + 32 * (unsigned __int64)v15 + 31);
  }
  if ( v15 == 22 || v15 == 31 && (unsigned __int64)v12[3] < 0x14 )
    goto LABEL_26;
LABEL_22:
  if ( ((_BYTE)v12[4] & 1) != 0 )
  {
LABEL_26:
    v22 = 2;
    goto LABEL_27;
  }
  v22 = v15 <= 0x36 && ((1LL << v15) & 0x40218208100008LL) != 0
     || (unsigned __int64)&v12[3][v14 + 32] > (unsigned __int64)(3LL * *(_QWORD *)(v8 + 48)) >> 2;
LABEL_27:
  v23 = *(_QWORD **)(v47 + 8 * (v18 & 0x7F));
  if ( v23 )
  {
    v24 = 0;
    while ( 1 )
    {
      if ( *((_DWORD *)v23 + 4) == v16
        && (v16 != -1
         || *((_DWORD *)v23 + 19) == (_DWORD)v18
         && *(_QWORD *)(*v23 + 24LL) == v14
         && !memcmp(*(const void **)(*v23 + 16LL), __s2, v14)) )
      {
        if ( v24 )
          v25 = v24;
        else
          v25 = v23;
        if ( (_DWORD)v22 == 2 && !v24 )
        {
          v25 = v23;
LABEL_48:
          v8 = v42;
          if ( v16 < 0x3D )
            goto LABEL_49;
          if ( v25 )
          {
            v17 = (unsigned int)(*(_DWORD *)(v42 + 56) + ~*((_DWORD *)v25 + 18) + 61);
            if ( (_DWORD)v22 )
              goto LABEL_67;
          }
          else
          {
            v17 = -1;
            if ( (_DWORD)v22 )
              goto LABEL_67;
          }
          goto LABEL_62;
        }
        v26 = v23[1];
        v27 = *(_QWORD *)(v26 + 24);
        if ( (unsigned __int8 *)v27 == v12[3] && !memcmp(*(const void **)(v26 + 16), v12[1], v27) )
        {
          v8 = v42;
          v34 = (unsigned int)(*(_DWORD *)(v42 + 56) + ~*((_DWORD *)v23 + 18) + 61);
LABEL_75:
          a3 = v45;
          if ( (unsigned __int64)(v34 + 1) > 0x7E )
          {
            v36 = v34 - 126;
            if ( v36 < 0x80 )
            {
              LOBYTE(v50) = -1;
              v35 = 2;
              v39 = (char *)&v50 + 1;
            }
            else
            {
              v35 = 2;
              v37 = v36;
              do
              {
                v38 = v37 >> 14;
                v37 >>= 7;
                ++v35;
              }
              while ( v38 );
              if ( v35 - 2 > 0xE )
              {
                v4 = 4294966773LL;
                goto LABEL_71;
              }
              LOBYTE(v50) = -1;
              v39 = (char *)&v50 + 1;
              do
              {
                *v39++ = v36 | 0x80;
                v40 = v36 >> 14;
                v36 >>= 7;
              }
              while ( v40 );
            }
            *v39 = v36;
          }
          else
          {
            LOBYTE(v50) = (v34 + 1) | 0x80;
            v35 = 1;
          }
          v4 = nghttp2_bufs_add(v44, (__int64)&v50, v35);
LABEL_71:
          if ( (_DWORD)v4 )
            goto LABEL_8;
          if ( ++v11 == v43 )
            return 0;
          goto LABEL_11;
        }
      }
      else
      {
        v25 = v24;
      }
      v23 = (_QWORD *)v23[8];
      v24 = v25;
      if ( !v23 )
        goto LABEL_48;
    }
  }
  if ( v15 > 0x3C )
  {
    v17 = -1;
    goto LABEL_59;
  }
LABEL_49:
  if ( (_DWORD)v22 == 2 )
  {
LABEL_68:
    v33 = sub_100455A9C(v44, v17, v12, v22);
    goto LABEL_70;
  }
  v28 = (const void **)((char *)&unk_100732808 + 128 * v17 + 64);
  v29 = -1;
  while ( *((_DWORD *)v28 + 14) == (_DWORD)v17 )
  {
    if ( *v28 == v12[3] && !memcmp(*(v28 - 1), v12[1], (size_t)*v28) )
    {
      v34 = v17 + v29 + 1;
      goto LABEL_75;
    }
    ++v29;
    v28 += 16;
    if ( (int)v17 + (int)v29 >= 60 )
      break;
  }
LABEL_59:
  if ( (_DWORD)v22 )
  {
LABEL_67:
    if ( v17 != -1 )
      goto LABEL_68;
    v33 = sub_100455BF4(v44, v12, v22);
LABEL_70:
    v4 = v33;
    a3 = v45;
    goto LABEL_71;
  }
LABEL_62:
  if ( v17 != -1 )
  {
    nghttp2_hd_table_get(v8, v17, (__int64)v49);
    v50 = v49[0];
    nghttp2_rcbuf_incref(v49[0]);
    v30 = v46;
    goto LABEL_65;
  }
  v30 = v46;
  v10 = nghttp2_rcbuf_new2(&v50, __s2, v14, v46);
  if ( (_DWORD)v10 )
    goto LABEL_7;
LABEL_65:
  v31 = nghttp2_rcbuf_new2(&v51, v12[1], v12[3], v30);
  if ( (_DWORD)v31 )
  {
    v4 = v31;
    nghttp2_rcbuf_decref(v50);
  }
  else
  {
    v52 = v16;
    v53 = 0;
    v32 = sub_100456AA8(v8, &v50, v47, v18);
    nghttp2_rcbuf_decref(v51);
    nghttp2_rcbuf_decref(v50);
    if ( !v32 )
      goto LABEL_67;
    v4 = 4294966773LL;
  }
LABEL_8:
  *(_BYTE *)(v8 + 60) = 1;
  return v4;
}
