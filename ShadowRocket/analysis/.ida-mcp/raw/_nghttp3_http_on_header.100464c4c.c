// _nghttp3_http_on_header @ 0x100464c4c
__int64 __fastcall nghttp3_http_on_header(__int64 a1, __int64 a2, int a3, int a4, int a5)
{
  __int64 v6; // x9
  unsigned __int8 *v8; // x8
  __int64 result; // x0
  int v10; // w23
  unsigned int v11; // w8
  unsigned __int8 *v12; // x11
  int v13; // w12
  int v14; // w9
  __int64 v15; // x8
  __int64 v16; // x21
  __int64 v17; // x22
  unsigned int v18; // w8
  int v19; // w9
  __int64 v20; // x9
  __int64 v21; // x8
  __int64 v22; // x10
  unsigned __int8 *v23; // x9
  int v24; // w9
  int v25; // w8
  __int64 v26; // x9
  __int64 v27; // x8
  unsigned __int8 *v28; // x9
  int v29; // w8
  __int64 v30; // x8
  __int64 v31; // x9
  __int64 v32; // x8
  __int64 v33; // x9
  __int64 v34; // x9
  __int64 v35; // x8
  __int64 v36; // x9
  __int64 v37; // x8
  __int64 v38; // x20
  __int64 v39; // x8
  __int64 v40; // x9
  unsigned __int8 *v41; // x9
  int v42; // w8
  int v43; // w10
  int v44; // w9
  int v45; // w8
  __int64 v47; // x9
  __int64 v48; // x8
  unsigned __int8 *v49; // x9
  __int64 v50; // x8
  __int64 v51; // x9
  _BYTE *v52; // x8
  __int64 v53; // x8
  __int64 v54; // x9
  __int64 v55; // x10
  int *v56; // x8
  __int64 v57; // x10
  __int64 v58; // x8
  __int64 v59; // x9
  unsigned __int8 *v60; // x10
  int v61; // t1
  __int64 v62; // x13
  bool v63; // cc
  __int64 v64; // x10
  __int64 v65; // x8
  unsigned __int8 *v66; // x10
  int v67; // t1
  __int64 v68; // x13
  __int64 v70; // x12
  unsigned int v71; // w13
  __int64 v73; // x13
  __int64 v75; // x9
  int v76; // w9
  int v77; // w9
  int v78; // w8
  __int64 v80; // x9
  int v81; // w9
  int v82; // w8
  __int64 v84; // [xsp+8h] [xbp-38h] BYREF

  v6 = *(_QWORD *)(*(_QWORD *)a2 + 16LL);
  if ( !v6 )
  {
    v11 = *(_DWORD *)(a1 + 28) | 0x40;
LABEL_8:
    *(_DWORD *)(a1 + 28) = v11;
    return 4294967190LL;
  }
  v8 = *(unsigned __int8 **)(*(_QWORD *)a2 + 8LL);
  if ( *v8 == 58 )
  {
    result = 4294967191LL;
    if ( a4 )
      return result;
    if ( *(_DWORD *)(a2 + 16) == -1 )
      return result;
    v10 = *(_DWORD *)(a1 + 28);
    if ( (v10 & 0x40) != 0 )
      return result;
  }
  else
  {
    v10 = *(_DWORD *)(a1 + 28) | 0x40;
    *(_DWORD *)(a1 + 28) = v10;
    v12 = v8;
    while ( 1 )
    {
      v13 = byte_10066A7B0[*v12];
      if ( v13 != 1 )
        break;
      ++v12;
      if ( !--v6 )
        goto LABEL_16;
    }
    if ( !byte_10066A7B0[*v12] )
      return 4294967190LL;
    if ( v13 == 255 )
      return 4294967191LL;
  }
LABEL_16:
  if ( a3 )
  {
    v14 = *(_DWORD *)(a2 + 16);
    if ( v14 > 1000 )
    {
      if ( v14 < 1006 )
        return 4294967191LL;
      if ( v14 == 1006 )
      {
        v34 = *(_QWORD *)(a2 + 8);
        if ( *(_QWORD *)(v34 + 16) == 8 )
        {
          v35 = 0;
          v36 = *(_QWORD *)(v34 + 8);
          while ( aTrailers[v35] == nghttp3_downcase_tbl[*(unsigned __int8 *)(v36 + v35)] )
          {
            if ( ++v35 == 8 )
              return 0;
          }
        }
        return 4294967191LL;
      }
      if ( v14 != 1007 )
      {
        if ( v14 == 1008 )
        {
          v15 = *(_QWORD *)(a2 + 8);
          v16 = *(_QWORD *)(v15 + 8);
          v17 = *(_QWORD *)(v15 + 16);
          if ( (unsigned int)nghttp3_check_header_value(v16, v17) )
          {
            if ( a4 || (v10 & 0x10000) != 0 )
              return 0;
            v84 = *(_QWORD *)(a1 + 16);
            if ( (unsigned int)nghttp3_http_parse_priority((int *)&v84, v16, v17) )
            {
              v18 = *(_DWORD *)(a1 + 28) & 0xFFFE7FFF | 0x10000;
            }
            else
            {
              *(_QWORD *)(a1 + 16) = v84;
              v18 = *(_DWORD *)(a1 + 28) | 0x8000;
            }
            goto LABEL_177;
          }
          v11 = v10 & 0xFFFE7FFF | 0x10000;
          goto LABEL_8;
        }
        goto LABEL_65;
      }
      if ( !a5 )
        return 4294967191LL;
      v37 = *(_QWORD *)(a2 + 8);
      v38 = *(_QWORD *)(v37 + 16);
      if ( !(unsigned int)nghttp3_check_header_value(*(_QWORD *)(v37 + 8), v38) )
        return 4294967191LL;
      result = 4294967191LL;
      if ( !v38 || (v10 & 0x4000) != 0 )
        return result;
      v18 = v10 | 0x4000;
LABEL_177:
      *(_DWORD *)(a1 + 28) = v18;
      return 0;
    }
    if ( v14 <= 8 )
    {
      switch ( v14 )
      {
        case 0:
          v47 = *(_QWORD *)(a2 + 8);
          v48 = *(_QWORD *)(v47 + 16);
          if ( v48 )
          {
            v49 = *(unsigned __int8 **)(v47 + 8);
            while ( byte_10066A4B0[*v49] )
            {
              ++v49;
              if ( !--v48 )
              {
                if ( (v10 & 1) != 0 )
                  return 4294967191LL;
                v18 = v10 | 1;
                goto LABEL_177;
              }
            }
          }
          return 4294967191LL;
        case 1:
          v53 = *(_QWORD *)(a2 + 8);
          v54 = *(_QWORD *)(v53 + 16);
          if ( v54 )
          {
            v55 = 0;
            v56 = *(int **)(v53 + 8);
            while ( byte_10066A5B0[*((unsigned __int8 *)v56 + v55)] )
            {
              if ( v54 == ++v55 )
              {
                if ( (v10 & 4) != 0 )
                  return 4294967191LL;
                *(_DWORD *)(a1 + 28) = v10 | 4;
                if ( v54 == 7 )
                {
                  v76 = *((unsigned __int8 *)v56 + 6);
                  if ( v76 == 83 )
                  {
                    v81 = *v56;
                    v82 = *(int *)((char *)v56 + 3);
                    if ( v81 == 1230262351 && v82 == 1397641033 )
                    {
                      v25 = 516;
                      goto LABEL_176;
                    }
                  }
                  else if ( v76 == 84 )
                  {
                    v77 = *v56;
                    v78 = *(int *)((char *)v56 + 3);
                    if ( v77 == 1313754947 && v78 == 1413694798 )
                    {
                      v25 = 132;
                      goto LABEL_176;
                    }
                  }
                }
                else if ( v54 == 4 && *v56 == 1145128264 )
                {
                  v25 = 260;
                  goto LABEL_176;
                }
                return 0;
              }
            }
          }
          return 4294967191LL;
        case 8:
          v20 = *(_QWORD *)(a2 + 8);
          v21 = *(_QWORD *)(v20 + 16);
          if ( v21 )
          {
            v22 = 0;
            v23 = *(unsigned __int8 **)(v20 + 8);
            while ( byte_10066A6B0[v23[v22]] )
            {
              if ( v21 == ++v22 )
              {
                if ( (v10 & 2) != 0 )
                  return 4294967191LL;
                *(_DWORD *)(a1 + 28) = v10 | 2;
                v24 = *v23;
                if ( v24 == 47 )
                {
                  v25 = 1026;
                  goto LABEL_176;
                }
                if ( v21 == 1 && v24 == 42 )
                {
                  v25 = 2050;
                  goto LABEL_176;
                }
                return 0;
              }
            }
          }
          return 4294967191LL;
      }
      goto LABEL_65;
    }
    if ( v14 == 9 )
    {
      v50 = *(_QWORD *)(a2 + 8);
      v51 = *(_QWORD *)(v50 + 16);
      if ( !v51 )
        return 4294967191LL;
      v52 = *(_BYTE **)(v50 + 8);
      if ( (*v52 & 0xDFu) - 65 > 0x19 )
        return 4294967191LL;
      if ( v51 != 1 )
      {
        v70 = 1;
        while ( 1 )
        {
          v71 = (unsigned __int8)v52[v70];
          if ( v71 - 48 >= 0xA && (v71 & 0xFFFFFFDF) - 65 >= 0x1A )
          {
            v63 = v71 > 0x2E;
            v73 = (1LL << v71) & 0x680000000000LL;
            if ( v63 || v73 == 0 )
              return 4294967191LL;
          }
          if ( v51 == ++v70 )
          {
            if ( (v10 & 8) != 0 )
              return 4294967191LL;
            *(_DWORD *)(a1 + 28) = v10 | 8;
            if ( v51 == 4 )
            {
              v80 = 0;
              while ( aHttp_1[v80] == nghttp3_downcase_tbl[(unsigned __int8)v52[v80]] )
              {
                if ( ++v80 == 4 )
                {
LABEL_168:
                  v25 = 4104;
LABEL_176:
                  v18 = v10 | v25;
                  goto LABEL_177;
                }
              }
            }
            else if ( v51 == 5 )
            {
              v75 = 0;
              while ( aHttps_1[v75] == nghttp3_downcase_tbl[(unsigned __int8)v52[v75]] )
              {
                if ( ++v75 == 5 )
                  goto LABEL_168;
              }
            }
            return 0;
          }
        }
      }
      if ( (v10 & 8) != 0 )
        return 4294967191LL;
      v18 = v10 | 8;
      goto LABEL_177;
    }
    if ( v14 != 55 )
    {
      if ( v14 == 1000 )
      {
        v26 = *(_QWORD *)(a2 + 8);
        v27 = *(_QWORD *)(v26 + 16);
        if ( v27 )
        {
          v28 = *(unsigned __int8 **)(v26 + 8);
          while ( byte_10066A4B0[*v28] )
          {
            ++v28;
            if ( !--v27 )
            {
              if ( (v10 & 0x10) != 0 )
                return 4294967191LL;
              v18 = v10 | 0x10;
              goto LABEL_177;
            }
          }
          return 4294967190LL;
        }
        return 4294967191LL;
      }
      goto LABEL_65;
    }
    if ( a4 )
      return 4294967190LL;
    if ( *(_QWORD *)a1 != -1 )
      return 4294967191LL;
    v57 = *(_QWORD *)(a2 + 8);
    v58 = *(_QWORD *)(v57 + 16);
    if ( v58 )
    {
      v59 = 0;
      v60 = *(unsigned __int8 **)(v57 + 8);
      while ( 1 )
      {
        v61 = *v60++;
        v62 = v61 & 0xF;
        v63 = (unsigned int)(v61 - 58) < 0xFFFFFFF6
           || v59 > ((v62 ^ 0x3FFFFFFFFFFFFFFEuLL) * (unsigned __int128)0x199999999999999AuLL) >> 64;
        if ( v63 )
          break;
        v59 = v62 + 10 * v59;
        if ( !--v58 )
          goto LABEL_120;
      }
    }
LABEL_152:
    *(_QWORD *)a1 = -1;
    return 4294967191LL;
  }
  v19 = *(_DWORD *)(a2 + 16);
  if ( v19 > 1000 )
  {
    if ( (unsigned int)(v19 - 1001) < 5 )
      return 4294967191LL;
    if ( v19 == 1006 )
    {
      v31 = *(_QWORD *)(a2 + 8);
      if ( *(_QWORD *)(v31 + 16) == 8 )
      {
        v32 = 0;
        v33 = *(_QWORD *)(v31 + 8);
        while ( aTrailers[v32] == nghttp3_downcase_tbl[*(unsigned __int8 *)(v33 + v32)] )
        {
          if ( ++v32 == 8 )
            return 0;
        }
      }
      return 4294967191LL;
    }
    goto LABEL_65;
  }
  if ( v19 != 11 )
  {
    if ( v19 != 55 )
    {
LABEL_65:
      if ( *v8 != 58 )
      {
        if ( (unsigned int)nghttp3_check_header_value(
                             *(_QWORD *)(*(_QWORD *)(a2 + 8) + 8LL),
                             *(_QWORD *)(*(_QWORD *)(a2 + 8) + 16LL)) )
          return 0;
        return 4294967190LL;
      }
      return 4294967191LL;
    }
    if ( a4 )
      return 4294967190LL;
    v29 = *(_DWORD *)(a1 + 24);
    if ( v29 == 204 )
    {
      if ( *(_QWORD *)a1 == -1 )
      {
        v30 = *(_QWORD *)(a2 + 8);
        if ( *(_QWORD *)(v30 + 16) == 1 && nghttp3_downcase_tbl[**(unsigned __int8 **)(v30 + 8)] == 48 )
        {
          *(_QWORD *)a1 = 0;
          return 4294967190LL;
        }
      }
      return 4294967191LL;
    }
    if ( (unsigned int)(v29 - 100) < 0x64 || (unsigned int)(v29 - 300) >= 0xFFFFFF9C && (v10 & 0x80) != 0 )
      return 4294967190LL;
    if ( *(_QWORD *)a1 != -1 )
      return 4294967191LL;
    v64 = *(_QWORD *)(a2 + 8);
    v65 = *(_QWORD *)(v64 + 16);
    if ( v65 )
    {
      v59 = 0;
      v66 = *(unsigned __int8 **)(v64 + 8);
      while ( 1 )
      {
        v67 = *v66++;
        v68 = v67 & 0xF;
        if ( (unsigned int)(v67 - 58) < 0xFFFFFFF6
          || v59 > ((v68 ^ 0x3FFFFFFFFFFFFFFEuLL) * (unsigned __int128)0x199999999999999AuLL) >> 64 )
        {
          break;
        }
        v59 = v68 + 10 * v59;
        if ( !--v65 )
        {
LABEL_120:
          *(_QWORD *)a1 = v59;
          return 0;
        }
      }
    }
    goto LABEL_152;
  }
  if ( (v10 & 0x20) != 0 )
    return 4294967191LL;
  v39 = *(_QWORD *)(a2 + 8);
  v40 = *(_QWORD *)(v39 + 16);
  if ( !v40 )
    return 4294967191LL;
  *(_DWORD *)(a1 + 28) = v10 | 0x20;
  if ( v40 == 3
    && (v41 = *(unsigned __int8 **)(v39 + 8), v42 = *v41, (unsigned int)(v42 - 58) >= 0xFFFFFFF7)
    && (v43 = v41[1], (unsigned int)(v43 - 58) >= 0xFFFFFFF6)
    && (v44 = v41[2], (unsigned int)(v44 - 58) >= 0xFFFFFFF6) )
  {
    v45 = 10 * v43 + 100 * v42 + v44 - 5328;
  }
  else
  {
    v45 = -1;
  }
  *(_DWORD *)(a1 + 24) = v45;
  if ( v45 == 101 || v45 == -1 )
    return 4294967191LL;
  else
    return 0;
}
