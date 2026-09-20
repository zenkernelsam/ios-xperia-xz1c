// _VLESS_STREAM_get_plaintext @ 0x1004cd150
__int64 __fastcall VLESS_STREAM_get_plaintext(__int64 a1, _QWORD *a2, _QWORD *a3)
{
  __int64 *v6; // x25
  unsigned __int64 *v7; // x26
  bool v8; // w20
  __int64 v9; // x0
  __int64 rbio; // x0
  __int64 v11; // x0
  __int64 v12; // x23
  __int64 v13; // x0
  __int64 v14; // x0
  void *v15; // x2
  __int64 v16; // x22
  _BYTE *v17; // x10
  bool v18; // zf
  signed __int64 v19; // x8
  int v20; // w28
  __int64 v21; // x0
  void *v22; // x22
  unsigned __int64 v23; // x8
  int v24; // w20
  __int64 v25; // x0
  __int64 read_contents; // x0
  size_t v27; // x8
  size_t v28; // x9
  size_t v29; // x24
  size_t v30; // x22
  size_t v31; // x2
  __int64 v32; // x8
  __int64 v33; // x23
  int error; // w0
  __int64 v35; // x0
  __int64 v36; // x24
  char v37; // w20
  __int64 v38; // x23
  __int64 v39; // x1
  int v40; // w0
  size_t v41; // x8
  unsigned __int64 v42; // x8
  size_t v43; // x23
  size_t v44; // x9
  int v45; // w0
  size_t v46; // x2
  __int64 v47; // x8
  unsigned __int64 v48; // x10
  unsigned __int64 v49; // x9
  size_t v50; // x8
  unsigned __int64 v51; // x20
  unsigned __int64 v52; // x8
  __int64 v53; // x11
  __int64 v54; // x9
  __int64 v55; // x0
  unsigned __int64 v56; // x8
  void *v57; // x0
  size_t v58; // x8
  __int64 v59; // x11
  __int64 v60; // x9
  __int64 v61; // x0
  __int64 v62; // x1
  unsigned __int64 v63; // x24
  __int64 v64; // x0
  int v65; // w0
  unsigned int v66; // w20
  size_t v67; // x2
  __int64 v68; // x8
  __int64 v69; // x22
  int v70; // w8
  signed int v71; // w9
  _QWORD *v72; // x8
  size_t v73; // x8
  __int64 v74; // x0
  unsigned __int64 v75; // x9
  __int64 v76; // x8
  __int64 v77; // d0
  _QWORD *v79; // [xsp+8h] [xbp-78h]
  int v80; // [xsp+14h] [xbp-6Ch] BYREF
  __int64 v81; // [xsp+18h] [xbp-68h] BYREF
  size_t v82; // [xsp+20h] [xbp-60h] BYREF
  void *__src; // [xsp+28h] [xbp-58h] BYREF

  if ( !a1 || !a2 || !a3 )
  {
    if ( a1 )
    {
      v77 = 0xFFFFFFFFLL;
LABEL_194:
      *(_QWORD *)(a1 + 48) = v77;
    }
    return 0xFFFFFFFFLL;
  }
  *(_QWORD *)(a1 + 48) = 0;
  if ( (*(_BYTE *)(a1 + 40) & 0x28) == 0 && *(_QWORD *)a1 )
    VLESS_VISION_is_direct_read();
  v6 = (__int64 *)(a1 + 120);
  if ( !*(_QWORD *)(a1 + 120) )
    *(_QWORD *)(a1 + 112) = 0;
  if ( !(unsigned int)sub_1004CD0DC(a1) || *(_QWORD *)(a1 + 16) || *(_QWORD *)(a1 + 32) || !*(_QWORD *)(a1 + 168) )
    goto LABEL_12;
  if ( !(unsigned int)sub_1004CDB64(a1, *(_QWORD *)(a1 + 152) + *(_QWORD *)(a1 + 160)) )
    return 0xFFFFFFFFLL;
  *(_QWORD *)(a1 + 160) = 0;
  *(_QWORD *)(a1 + 168) = 0;
LABEL_12:
  v79 = a3;
  v7 = (unsigned __int64 *)(a1 + 88);
  do
  {
    if ( (*(_BYTE *)(a1 + 40) & 0x28) != 0 )
    {
      v8 = 0;
    }
    else if ( *(_QWORD *)a1 )
    {
      v8 = (unsigned int)VLESS_VISION_is_direct_read() == 0;
    }
    else
    {
      v8 = 1;
    }
    v9 = *(_QWORD *)(a1 + 16);
    if ( v9 )
    {
      rbio = VLESS_ENC_get_rbio(v9);
    }
    else
    {
      v11 = *(_QWORD *)(a1 + 32);
      if ( !v11 )
        goto LABEL_99;
      rbio = sub_10035BAC0(v11);
    }
    v12 = rbio;
    if ( !rbio )
    {
LABEL_99:
      v20 = 0;
      goto LABEL_100;
    }
    v13 = *(_QWORD *)(a1 + 16);
    if ( !v13 || !*(_QWORD *)a1 && (*(_BYTE *)(a1 + 40) & 0x18) == 0 )
    {
      v21 = sub_1004CDC48(a1);
      if ( !v21 )
        goto LABEL_190;
      v22 = (void *)v21;
      if ( !v8 )
      {
LABEL_70:
        if ( *(_QWORD *)(a1 + 32) && (*(_BYTE *)(a1 + 41) & 0x80) == 0 )
        {
          v35 = sub_1004CDC48(a1);
          if ( !v35 )
            goto LABEL_190;
          v36 = v35;
          v20 = 0;
          v37 = 1;
LABEL_74:
          v38 = -1;
          while ( (unsigned int)sub_10035D190(*(_QWORD *)(a1 + 32)) || sub_1004CED1C(a1) )
          {
            v39 = sub_10035C250(*(_QWORD *)(a1 + 32));
            if ( (int)v39 >= 1 )
            {
              v37 = 0;
              v20 = 1;
              v33 = 0xFFFFFFFFLL;
              if ( (unsigned int)sub_1004CDB64(a1, v36) )
                goto LABEL_74;
              return v33;
            }
            v40 = sub_10035CD3C(*(_QWORD *)(a1 + 32), v39);
            if ( v40 != 2 )
            {
              if ( v40 != 6 )
              {
                *(_DWORD *)(a1 + 48) = -7;
                *(_DWORD *)(a1 + 52) = v40;
                return 0xFFFFFFFFLL;
              }
              break;
            }
            if ( !(unsigned int)sub_10035D190(*(_QWORD *)(a1 + 32)) && !sub_1004CED1C(a1) )
              break;
            if ( (unsigned __int64)++v38 >= 0x20 )
            {
              v77 = 0x2FFFFFFF9LL;
              goto LABEL_194;
            }
          }
          *(_DWORD *)(a1 + 40) |= 0x8000u;
          if ( (v37 & 1) == 0 )
            continue;
        }
        if ( !(unsigned int)sub_1004CD0DC(a1) )
          goto LABEL_99;
        goto LABEL_92;
      }
      if ( (unsigned int)sub_1004CD0DC(a1) )
      {
LABEL_92:
        v42 = *(_QWORD *)(a1 + 168);
        if ( !v42 )
          goto LABEL_99;
        if ( v42 >= *(_QWORD *)(a1 + 224) )
          v43 = *(_QWORD *)(a1 + 224);
        else
          v43 = *(_QWORD *)(a1 + 168);
        memcpy(v22, (const void *)(*(_QWORD *)(a1 + 152) + *(_QWORD *)(a1 + 160)), v43);
        v44 = *(_QWORD *)(a1 + 168) - v43;
        *(_QWORD *)(a1 + 160) += v43;
        *(_QWORD *)(a1 + 168) = v44;
        if ( !v44 )
          *(_QWORD *)(a1 + 160) = 0;
        v20 = 1;
        goto LABEL_156;
      }
      v23 = *(_QWORD *)(a1 + 168);
      if ( v23 )
      {
        if ( v23 < 5 || !*(_QWORD *)(a1 + 32) || (unsigned int)sub_1004CCDB0(a1) )
        {
          if ( !*(_QWORD *)(a1 + 16) )
          {
            v24 = 0;
            goto LABEL_150;
          }
          sub_1002A323C(v12, *(_QWORD *)(a1 + 152) + *(_QWORD *)(a1 + 160), *(unsigned int *)(a1 + 168));
          *(_QWORD *)(a1 + 168) = 0;
LABEL_46:
          *(_QWORD *)(a1 + 160) = 0;
LABEL_47:
          v24 = 1;
          goto LABEL_148;
        }
        v62 = *(_QWORD *)(a1 + 152) + *(_QWORD *)(a1 + 160);
        v63 = __rev16(*(unsigned __int16 *)(v62 + 3)) + 5;
        if ( *(_QWORD *)(a1 + 168) >= v63 )
        {
          sub_1002A323C(v12, v62, v63);
          v75 = *(_QWORD *)(a1 + 168) - v63;
          *(_QWORD *)(a1 + 160) += v63;
          *(_QWORD *)(a1 + 168) = v75;
          if ( v75 )
            goto LABEL_47;
          goto LABEL_46;
        }
      }
      v24 = 0;
LABEL_148:
      v64 = *(_QWORD *)(a1 + 16);
      if ( v64 )
      {
        v65 = VLESS_ENC_read(v64, v22, *(_DWORD *)(a1 + 224));
        goto LABEL_151;
      }
LABEL_150:
      v65 = sub_10035C250(*(_QWORD *)(a1 + 32));
LABEL_151:
      LODWORD(v43) = v65;
      if ( v65 >= 1 )
        v20 = 1;
      else
        v20 = v24;
      if ( *(_QWORD *)(a1 + 32) && (sub_1004CC9F8(a1) & 0x80000000) != 0 )
        return 0xFFFFFFFFLL;
LABEL_156:
      if ( (int)v43 >= 1 )
      {
        v82 = (unsigned int)v43;
        __src = v22;
        if ( (sub_1004CDC8C(a1, &__src, &v82, 0) & 0x80000000) != 0 )
          return 0xFFFFFFFFLL;
        v66 = v82;
        if ( (*(_BYTE *)(a1 + 40) & 0x28) == 0 && (!*(_QWORD *)a1 || !(unsigned int)VLESS_VISION_is_direct_read()) )
        {
          v70 = *(_DWORD *)(a1 + 56);
          if ( v70 >= 1 )
          {
            if ( v70 >= (int)v66 )
              v71 = v66;
            else
              v71 = *(_DWORD *)(a1 + 56);
            __src = (char *)__src + v71;
            v66 -= v71;
            *(_DWORD *)(a1 + 56) = v70 - v71;
          }
        }
        if ( (int)v66 >= 1 )
        {
          if ( !(unsigned int)sub_1004CD0DC(a1) && (*(_QWORD *)a1 || (*(_BYTE *)(a1 + 40) & 8) != 0) )
          {
            if ( __CFADD__(*v7, v66) )
              goto LABEL_190;
            v69 = v66;
            if ( !(unsigned int)sub_1004CCE10(a1 + 80, a1 + 96, *v7 + v66, 1024) )
              goto LABEL_190;
            memcpy((void *)(*(_QWORD *)(a1 + 80) + *v7), __src, v66);
            v72 = (_QWORD *)(a1 + 88);
          }
          else
          {
            v68 = *(_QWORD *)(a1 + 112);
            v67 = *(_QWORD *)(a1 + 120);
            v69 = v66;
            if ( v68 && v67 && *(_QWORD *)(a1 + 128) - (v68 + v67) < v66 )
            {
              memmove(*(void **)(a1 + 104), (const void *)(*(_QWORD *)(a1 + 104) + v68), v67);
              v68 = 0;
              *(_QWORD *)(a1 + 112) = 0;
              v67 = *(_QWORD *)(a1 + 120);
            }
            else if ( __CFADD__(v67, v68) )
            {
              goto LABEL_190;
            }
            v73 = v67 + v68;
            if ( __CFADD__(v66, v73) || !(unsigned int)sub_1004CCE10(a1 + 104, a1 + 128, v73 + v66, 4096) )
            {
LABEL_190:
              v77 = 4294967294LL;
              goto LABEL_194;
            }
            memcpy((void *)(*(_QWORD *)(a1 + 104) + *(_QWORD *)(a1 + 112) + *(_QWORD *)(a1 + 120)), __src, v66);
            v72 = (_QWORD *)(a1 + 120);
          }
          *v72 += v69;
          v20 = 1;
        }
        if ( !(unsigned int)sub_1004CD0DC(a1) )
        {
          v74 = *(_QWORD *)(a1 + 32);
          if ( v74 )
          {
            if ( (int)sub_10035D164(v74) >= 1 )
              v20 = 1;
          }
        }
      }
      goto LABEL_100;
    }
    if ( !v8 )
    {
      if ( VLESS_ENC_has_pending(v13) )
      {
        v25 = *(_QWORD *)(a1 + 16);
        if ( !v25 )
          return 0xFFFFFFFFLL;
        VLESS_ENC_get_rbio(v25);
        goto LABEL_51;
      }
      v22 = (void *)sub_1004CDC48(a1);
      if ( !v22 )
        goto LABEL_190;
      goto LABEL_70;
    }
    v14 = VLESS_ENC_get_rbio(v13);
    if ( v14 )
    {
      v15 = *(void **)(a1 + 168);
      if ( v15 )
      {
        v16 = v14;
        __src = *(void **)(a1 + 168);
        if ( !*(_QWORD *)a1 && (*(_BYTE *)(a1 + 40) & 0x18) == 0 )
          goto LABEL_33;
        if ( (VLESS_ENC_next_read_feed_len(
                *(_QWORD *)(a1 + 16),
                (void *)(*(_QWORD *)(a1 + 152) + *(_QWORD *)(a1 + 160)),
                (unsigned __int64)v15,
                (unsigned __int64 *)&__src)
            & 0x80000000) != 0 )
          return 0xFFFFFFFFLL;
        v15 = __src;
        if ( __src )
        {
LABEL_33:
          sub_1002A323C(v16, *(_QWORD *)(a1 + 152) + *(_QWORD *)(a1 + 160), v15);
          v17 = *(_BYTE **)(a1 + 168);
          v19 = v17 - (_BYTE *)__src;
          v18 = v17 == __src;
          *(_QWORD *)(a1 + 160) += __src;
          *(_QWORD *)(a1 + 168) = v19;
          if ( v18 )
            *(_QWORD *)(a1 + 160) = 0;
          v20 = 1;
          goto LABEL_52;
        }
      }
    }
LABEL_51:
    v20 = 0;
LABEL_52:
    v82 = 0;
    __src = 0;
    read_contents = VLESS_ENC_get_read_contents(*(_QWORD *)(a1 + 16), &__src, &v82);
    if ( (int)read_contents > 0 )
    {
      v81 = 0;
      if ( v82 && (sub_1004CDC8C(a1, &__src, &v82, &v81) & 0x80000000) != 0 )
        return 0xFFFFFFFFLL;
      v27 = *(unsigned int *)(a1 + 56);
      if ( (int)v27 < 1 )
      {
        v29 = 0;
        v30 = v82;
        if ( v82 )
          goto LABEL_60;
      }
      else
      {
        v28 = v82;
        if ( v82 >= v27 )
          v29 = *(unsigned int *)(a1 + 56);
        else
          v29 = v82;
        v30 = v82 - v29;
        v82 -= v29;
        __src = (char *)__src + v29;
        *(_DWORD *)(a1 + 56) = v27 - v29;
        if ( v28 != v29 )
        {
LABEL_60:
          if ( *(_QWORD *)a1 )
          {
            v32 = *(_QWORD *)(a1 + 112);
            v31 = *(_QWORD *)(a1 + 120);
            if ( v32 && v31 && *(_QWORD *)(a1 + 128) - (v32 + v31) < v30 )
            {
              memmove(*(void **)(a1 + 104), (const void *)(*(_QWORD *)(a1 + 104) + v32), v31);
              v32 = 0;
              *(_QWORD *)(a1 + 112) = 0;
              v31 = *(_QWORD *)(a1 + 120);
            }
            else if ( __CFADD__(v31, v32) )
            {
              goto LABEL_190;
            }
            v58 = v31 + v32;
            if ( __CFADD__(v30, v58) || !(unsigned int)sub_1004CCE10(a1 + 104, a1 + 128, v58 + v30, 4096) )
              goto LABEL_190;
            v59 = *(_QWORD *)(a1 + 104);
            v60 = *(_QWORD *)(a1 + 112) + *(_QWORD *)(a1 + 120);
            v80 = *(_DWORD *)(a1 + 128) - v60;
            v61 = VLESS_VISION_unpadding(*(_QWORD *)a1, (void *)(v60 + v59), (int)&v80, __src);
            v33 = v61;
            if ( (v61 & 0x80000000) != 0 )
            {
LABEL_201:
              *(_DWORD *)(a1 + 48) = -5;
              *(_DWORD *)(a1 + 52) = v33;
              return v33;
            }
            if ( v80 >= 1 )
            {
              *v6 += (unsigned int)v80;
              v20 = 1;
            }
            v41 = (unsigned int)v61;
          }
          else
          {
            if ( !(unsigned int)sub_1004CDB64(a1, __src) )
              return 0xFFFFFFFFLL;
            v20 = 1;
            v41 = v82;
          }
          goto LABEL_139;
        }
      }
      v41 = 0;
LABEL_139:
      if ( v81 | v29 | v41 )
      {
        VLESS_ENC_consume_read_contents(*(_QWORD *)(a1 + 16), v41 + v29 + v81);
        v20 = 1;
      }
      goto LABEL_100;
    }
    v33 = read_contents;
    if ( (read_contents & 0x80000000) != 0 )
    {
      error = VLESS_ENC_get_error(*(_QWORD *)(a1 + 16));
      if ( (unsigned int)(error + 12) <= 0xA && ((1 << (error + 12)) & 0x601) != 0 )
      {
        v33 = 0xFFFFFFFFLL;
      }
      else
      {
        *(_DWORD *)(a1 + 48) = -6;
        *(_DWORD *)(a1 + 52) = error;
      }
      if ( (unsigned int)(error + 12) > 0xA || ((1 << (error + 12)) & 0x601) == 0 )
        return v33;
    }
LABEL_100:
    if ( *v7 && *(_QWORD *)a1 )
    {
      v45 = sub_1004CD0DC(a1);
      v46 = *(_QWORD *)(a1 + 120);
      v47 = *(_QWORD *)(a1 + 112);
      v48 = *(_QWORD *)(a1 + 128) - (v47 + v46);
      if ( v45 )
      {
        v49 = *v7;
        if ( v47 && v46 && v48 < v49 )
        {
          memmove(*(void **)(a1 + 104), (const void *)(*(_QWORD *)(a1 + 104) + v47), v46);
          v47 = 0;
          *(_QWORD *)(a1 + 112) = 0;
          v46 = *(_QWORD *)(a1 + 120);
          v49 = *(_QWORD *)(a1 + 88);
        }
        else if ( __CFADD__(v46, v47) )
        {
          goto LABEL_190;
        }
        v50 = v46 + v47;
        if ( __CFADD__(v49, v50) || !(unsigned int)sub_1004CCE10(a1 + 104, a1 + 128, v50 + v49, 4096) )
          goto LABEL_190;
        memcpy(
          (void *)(*(_QWORD *)(a1 + 104) + *(_QWORD *)(a1 + 112) + *(_QWORD *)(a1 + 120)),
          *(const void **)(a1 + 80),
          *(_QWORD *)(a1 + 88));
        v51 = *(_QWORD *)(a1 + 88);
        *(_QWORD *)(a1 + 120) += v51;
        goto LABEL_120;
      }
      if ( v47 && v46 && v48 <= 0xFFF )
      {
        memmove(*(void **)(a1 + 104), (const void *)(*(_QWORD *)(a1 + 104) + v47), v46);
        v47 = 0;
        *(_QWORD *)(a1 + 112) = 0;
        v46 = *(_QWORD *)(a1 + 120);
      }
      else if ( __CFADD__(v46, v47) )
      {
        goto LABEL_190;
      }
      v52 = v46 + v47;
      if ( v52 > 0xFFFFFFFFFFFFEFFFLL || !(unsigned int)sub_1004CCE10(a1 + 104, a1 + 128, v52 + 4096, 4096) )
        goto LABEL_190;
      v53 = *(_QWORD *)(a1 + 104);
      v54 = *(_QWORD *)(a1 + 112) + *(_QWORD *)(a1 + 120);
      LODWORD(__src) = *(_DWORD *)(a1 + 128) - v54;
      v55 = VLESS_VISION_unpadding(*(_QWORD *)a1, (void *)(v54 + v53), (int)&__src, *(void **)(a1 + 80));
      v33 = v55;
      if ( (int)v55 >= 1 )
      {
        v51 = (unsigned int)v55;
        *v6 += (int)__src;
LABEL_120:
        v20 = 1;
        if ( v51 )
        {
          v56 = *v7;
          if ( *v7 > v51 )
          {
            memmove(*(void **)(a1 + 80), (const void *)(*(_QWORD *)(a1 + 80) + v51), *v7 - v51);
            v56 = *v7;
          }
          *v7 = v56 - v51;
        }
        goto LABEL_124;
      }
      if ( (v55 & 0x80000000) != 0 )
        goto LABEL_201;
    }
LABEL_124:
    if ( (unsigned int)sub_1004CD0DC(a1) )
    {
      if ( !*v7 )
      {
        v57 = *(void **)(a1 + 80);
        if ( v57 )
        {
          free(v57);
          *(_QWORD *)(a1 + 80) = 0;
          *(_QWORD *)(a1 + 96) = 0;
        }
      }
    }
  }
  while ( v20 );
  v76 = *v6;
  if ( *v6 )
  {
    *a2 = *(_QWORD *)(a1 + 104) + *(_QWORD *)(a1 + 112);
    *v79 = v76;
    return 1;
  }
  else
  {
    v33 = 0;
    *a2 = 0;
    *v79 = 0;
  }
  return v33;
}
