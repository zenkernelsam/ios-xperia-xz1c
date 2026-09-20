// _nghttp2_http_on_header @ 0x100457628
__int64 __fastcall nghttp2_http_on_header(__int64 a1, __int64 a2, __int64 a3, __int64 *a4, int a5)
{
  __int64 v6; // x8
  __int64 v7; // x1
  unsigned __int8 *v12; // x0
  __int64 result; // x0
  unsigned int v14; // w8
  int v15; // w0
  bool v16; // w10
  int v17; // w9
  __int64 v18; // x10
  __int64 v19; // x8
  unsigned __int64 v20; // x9
  unsigned __int8 *v21; // x10
  char v22; // w13
  int v23; // t1
  __int64 v24; // x13
  __int64 v25; // x9
  __int64 v26; // x8
  __int64 v27; // x9
  int v28; // w8
  __int64 v29; // x8
  int v30; // w8
  __int64 v31; // x10
  __int64 v32; // x9
  int v33; // w10
  int v34; // w9
  unsigned int v35; // w8
  __int64 v36; // x9
  __int64 v37; // x8
  __int64 v38; // x9
  __int64 v39; // x8
  __int64 v40; // x10
  _BYTE *v41; // x8
  int v42; // w8
  __int64 v43; // x9
  __int64 v44; // x8
  unsigned __int8 *v45; // x9
  int v46; // w8
  int v47; // w8
  __int64 v48; // x9
  __int64 v49; // x1
  unsigned __int8 *v50; // x8
  __int64 v51; // x9
  __int64 v52; // x8
  unsigned __int8 *v53; // x9
  int v54; // w8
  __int64 v55; // x9
  __int64 v56; // x10
  int v57; // w9
  __int64 v58; // x8
  __int64 v59; // x10
  unsigned __int8 *v60; // x9
  int v61; // w8
  int v62; // w10
  int v63; // w9
  int v64; // w8
  __int64 v66; // x10
  __int64 v67; // x8
  unsigned __int8 *v68; // x10
  char v69; // w13
  int v70; // t1
  __int64 v71; // x13
  __int64 v72; // x12
  unsigned int v73; // w13
  bool v75; // cc
  __int64 v76; // x13
  int v78; // w9
  __int64 v79; // x10
  __int64 v80; // x9
  int v81; // w10
  int *v83; // x9
  int v84; // w10
  int v85; // w10
  int v86; // w9
  __int64 v89; // x10
  int v90; // w10
  int v91; // w9
  int v93; // [xsp+8h] [xbp-38h] BYREF

  v6 = *a4;
  v7 = *(_QWORD *)(*a4 + 24);
  if ( !v7 )
  {
    v14 = *(_DWORD *)(a2 + 112) | 0x40;
    goto LABEL_8;
  }
  v12 = *(unsigned __int8 **)(v6 + 16);
  if ( *v12 == 58 )
  {
    result = 4294966765LL;
    if ( a5 || *((_DWORD *)a4 + 4) == -1 || (*(_BYTE *)(a2 + 112) & 0x40) != 0 )
      return result;
  }
  else
  {
    *(_DWORD *)(a2 + 112) |= 0x40u;
    v15 = nghttp2_check_nonempty_header_name(v12, v7);
    if ( !v15 )
      return 4294967191LL;
    if ( v15 == 2 )
      return 4294966765LL;
    v6 = *a4;
    if ( !*(_QWORD *)(*a4 + 24) )
      sub_100525148();
  }
  if ( *(_BYTE *)(a1 + 2739) )
  {
    v16 = *(_BYTE *)(a1 + 2737) == 0;
LABEL_17:
    v17 = *((_DWORD *)a4 + 4);
    result = 4294966765LL;
    if ( v17 <= 60 )
    {
      if ( v17 > 4 )
      {
        if ( v17 <= 36 )
        {
          if ( v17 != 5 )
          {
            if ( v17 == 27 )
            {
              if ( *(_QWORD *)(a2 + 16) != -1 )
                return result;
              v18 = a4[1];
              v19 = *(_QWORD *)(v18 + 24);
              if ( v19 )
              {
                v20 = 0;
                v21 = *(unsigned __int8 **)(v18 + 16);
                while ( 1 )
                {
                  v23 = *v21++;
                  v22 = v23;
                  if ( (unsigned int)(v23 - 58) < 0xFFFFFFF6 )
                    break;
                  v24 = v22 & 0xF;
                  if ( v20 > (unsigned __int64)(((v24 ^ 0x7FFFFFFFFFFFFFFEuLL) * (unsigned __int128)0x6666666666666667uLL) >> 64) >> 2 )
                    break;
                  v20 = v24 + 10 * v20;
                  if ( !--v19 )
                    goto LABEL_28;
                }
              }
LABEL_129:
              *(_QWORD *)(a2 + 16) = -1;
              return 4294966765LL;
            }
            goto LABEL_71;
          }
          v39 = a4[1];
          v40 = *(_QWORD *)(v39 + 24);
          if ( !v40 )
            return result;
          v41 = *(_BYTE **)(v39 + 16);
          if ( (*v41 & 0xDFu) - 65 > 0x19 )
            return result;
          if ( v40 != 1 )
          {
            v72 = 1;
            while ( 1 )
            {
              v73 = (unsigned __int8)v41[v72];
              if ( v73 - 48 >= 0xA && (v73 & 0xFFFFFFDF) - 65 >= 0x1A )
              {
                v75 = v73 > 0x2E;
                v76 = (1LL << v73) & 0x680000000000LL;
                if ( v75 || v76 == 0 )
                  return 4294966765LL;
              }
              if ( v40 == ++v72 )
              {
                v78 = *(_DWORD *)(a2 + 112);
                if ( (v78 & 8) != 0 )
                  return 4294966765LL;
                *(_DWORD *)(a2 + 112) = v78 | 8;
                if ( v40 == 4 )
                {
                  v89 = 0;
                  while ( aHttp_1[v89] == nghttp2_downcase_tbl[(unsigned __int8)v41[v89]] )
                  {
                    if ( ++v89 == 4 )
                    {
LABEL_177:
                      v35 = v78 | 0x2008;
                      goto LABEL_152;
                    }
                  }
                }
                else if ( v40 == 5 )
                {
                  v79 = 0;
                  while ( aHttps_1[v79] == nghttp2_downcase_tbl[(unsigned __int8)v41[v79]] )
                  {
                    if ( ++v79 == 5 )
                      goto LABEL_177;
                  }
                }
                return 0;
              }
            }
          }
          v42 = *(_DWORD *)(a2 + 112);
          if ( (v42 & 8) != 0 )
            return result;
          v35 = v42 | 8;
LABEL_152:
          *(_DWORD *)(a2 + 112) = v35;
          return 0;
        }
        if ( v17 != 37 )
        {
LABEL_62:
          if ( v17 == 56 )
            return result;
          goto LABEL_71;
        }
        v43 = a4[1];
        v44 = *(_QWORD *)(v43 + 24);
        if ( !v44 )
          return result;
        v45 = *(unsigned __int8 **)(v43 + 16);
        while ( byte_100669869[*v45] )
        {
          ++v45;
          if ( !--v44 )
          {
            v46 = *(_DWORD *)(a2 + 112);
            if ( (v46 & 0x10) != 0 )
              return 4294966765LL;
            v35 = v46 | 0x10;
            goto LABEL_152;
          }
        }
        return 4294967191LL;
      }
      if ( v17 )
      {
        if ( v17 == 1 )
        {
          if ( !(unsigned int)nghttp2_check_method(*(unsigned __int8 **)(a4[1] + 16), *(_QWORD *)(a4[1] + 24)) )
            return 4294966765LL;
          v30 = *(_DWORD *)(a2 + 112);
          if ( (v30 & 4) != 0 )
            return 4294966765LL;
          v55 = a4[1];
          v56 = *(_QWORD *)(v55 + 24);
          if ( !v56 )
            return 4294966765LL;
          *(_DWORD *)(a2 + 112) = v30 | 4;
          if ( v56 == 7 )
          {
            v83 = *(int **)(v55 + 16);
            v84 = *((unsigned __int8 *)v83 + 6);
            if ( v84 == 83 )
            {
              v90 = *v83;
              v91 = *(int *)((char *)v83 + 3);
              if ( v90 != 1230262351 || v91 != 1397641033 )
                return 0;
              v34 = 516;
            }
            else
            {
              if ( v84 != 84 )
                return 0;
              v85 = *v83;
              v86 = *(int *)((char *)v83 + 3);
              if ( v85 != 1313754947 || v86 != 1413694798 )
                return 0;
              if ( (*(_BYTE *)(a2 + 80) & 1) == 0 )
                return 4294966765LL;
              v34 = 132;
            }
          }
          else
          {
            if ( v56 != 4 || **(_DWORD **)(v55 + 16) != 1145128264 )
              return 0;
            v34 = 260;
          }
        }
        else
        {
          if ( v17 != 3 )
            goto LABEL_71;
          if ( !(unsigned int)nghttp2_check_path(*(unsigned __int8 **)(a4[1] + 16), *(_QWORD *)(a4[1] + 24)) )
            return 4294966765LL;
          v30 = *(_DWORD *)(a2 + 112);
          if ( (v30 & 2) != 0 )
            return 4294966765LL;
          v31 = a4[1];
          v32 = *(_QWORD *)(v31 + 24);
          if ( !v32 )
            return 4294966765LL;
          *(_DWORD *)(a2 + 112) = v30 | 2;
          v33 = **(unsigned __int8 **)(v31 + 16);
          if ( v33 == 47 )
          {
            v34 = 2050;
          }
          else
          {
            if ( v32 != 1 || v33 != 42 )
              return 0;
            v34 = 4098;
          }
        }
        v35 = v30 | v34;
        goto LABEL_152;
      }
      v51 = a4[1];
      v52 = *(_QWORD *)(v51 + 24);
      if ( !v52 )
        return result;
      v53 = *(unsigned __int8 **)(v51 + 16);
      while ( byte_100669869[*v53] )
      {
        ++v53;
        if ( !--v52 )
        {
          v54 = *(_DWORD *)(a2 + 112);
          if ( (v54 & 1) != 0 )
            return 4294966765LL;
          v35 = v54 | 1;
          goto LABEL_152;
        }
      }
      return 4294966765LL;
    }
    if ( v17 <= 65 )
    {
      if ( (unsigned int)(v17 - 62) < 4 )
        return result;
      if ( v17 != 61 )
        goto LABEL_71;
      v25 = a4[1];
      if ( *(_QWORD *)(v25 + 24) != 8 )
        return result;
      v26 = 0;
      v27 = *(_QWORD *)(v25 + 16);
      while ( aTrailers[v26] == nghttp2_downcase_tbl[*(unsigned __int8 *)(v27 + v26)] )
      {
        if ( ++v26 == 8 )
          return 0;
      }
      return 4294966765LL;
    }
    if ( v17 == 66 )
    {
      if ( v16 )
        return result;
      v47 = *(_DWORD *)(a2 + 112);
      if ( (v47 & 0x8000) != 0 )
        return result;
      v48 = a4[1];
      v49 = *(_QWORD *)(v48 + 24);
      if ( !v49 )
        return result;
      *(_DWORD *)(a2 + 112) = v47 | 0x8000;
      v50 = *(unsigned __int8 **)(v48 + 16);
      if ( (*(_BYTE *)(a2 + 116) & 0x40) != 0 )
      {
        v80 = 0;
        while ( 1 )
        {
          v81 = v50[v80];
          if ( v81 != 32 && v81 != 9 )
            break;
          if ( v49 == ++v80 )
            return result;
        }
        if ( !(unsigned int)nghttp2_check_header_value(v50, v49) )
          return 4294966765LL;
      }
      else if ( !(unsigned int)nghttp2_check_header_value_rfc9113(*(unsigned __int8 **)(v48 + 16), v49) )
      {
        return 4294966765LL;
      }
      return 0;
    }
    if ( v17 != 67 )
    {
LABEL_71:
      if ( **(_BYTE **)(v6 + 16) == 58 )
        return result;
      if ( !(unsigned int)sub_100458188(a2, a4[1]) )
        return 4294967191LL;
      return 0;
    }
    if ( (unsigned int)sub_100458188(a2, a4[1]) )
    {
      if ( a5 || (*(_BYTE *)(a2 + 80) & 1) == 0 || (*(_BYTE *)(a2 + 114) & 2) != 0 )
        return 0;
      nghttp2_extpri_from_uint8(&v93, *(unsigned __int8 *)(a2 + 121));
      if ( (unsigned int)nghttp2_http_parse_priority(&v93, *(_QWORD *)(a4[1] + 16), *(_QWORD *)(a4[1] + 24)) )
      {
        v35 = *(_DWORD *)(a2 + 112) & 0xFFFCFFFF | 0x20000;
      }
      else
      {
        *(_BYTE *)(a2 + 121) = nghttp2_extpri_to_uint8((unsigned __int8 *)&v93);
        v35 = *(_DWORD *)(a2 + 112) | 0x10000;
      }
      goto LABEL_152;
    }
    v14 = *(_DWORD *)(a2 + 112) & 0xFFFCFFFF | 0x20000;
LABEL_8:
    *(_DWORD *)(a2 + 112) = v14;
    return 4294967191LL;
  }
  if ( *(_BYTE *)(a3 + 12) == 5 )
  {
    v16 = 1;
    goto LABEL_17;
  }
  v17 = *((_DWORD *)a4 + 4);
  result = 4294966765LL;
  if ( v17 > 60 )
  {
    if ( (unsigned int)(v17 - 62) < 4 )
      return result;
    if ( v17 != 61 )
      goto LABEL_71;
    v36 = a4[1];
    if ( *(_QWORD *)(v36 + 24) != 8 )
      return result;
    v37 = 0;
    v38 = *(_QWORD *)(v36 + 16);
    while ( aTrailers[v37] == nghttp2_downcase_tbl[*(unsigned __int8 *)(v38 + v37)] )
    {
      if ( ++v37 == 8 )
        return 0;
    }
    return 4294966765LL;
  }
  if ( v17 != 7 )
  {
    if ( v17 == 27 )
    {
      v28 = *(_DWORD *)(a2 + 108);
      if ( v28 == 204 )
      {
        if ( *(_QWORD *)(a2 + 16) != -1 )
          return result;
        v29 = a4[1];
        if ( *(_QWORD *)(v29 + 24) != 1 || nghttp2_downcase_tbl[**(unsigned __int8 **)(v29 + 16)] != 48 )
          return result;
        *(_QWORD *)(a2 + 16) = 0;
      }
      else
      {
        if ( (unsigned int)(v28 - 100) < 0x64 )
          return result;
        if ( (unsigned int)(v28 - 200) > 0x63 || (*(_BYTE *)(a2 + 112) & 0x80) == 0 )
        {
          if ( *(_QWORD *)(a2 + 16) != -1 )
            return result;
          v66 = a4[1];
          v67 = *(_QWORD *)(v66 + 24);
          if ( v67 )
          {
            v20 = 0;
            v68 = *(unsigned __int8 **)(v66 + 16);
            while ( 1 )
            {
              v70 = *v68++;
              v69 = v70;
              if ( (unsigned int)(v70 - 58) < 0xFFFFFFF6 )
                break;
              v71 = v69 & 0xF;
              if ( v20 > (unsigned __int64)(((v71 ^ 0x7FFFFFFFFFFFFFFEuLL) * (unsigned __int128)0x6666666666666667uLL) >> 64) >> 2 )
                break;
              v20 = v71 + 10 * v20;
              if ( !--v67 )
              {
LABEL_28:
                *(_QWORD *)(a2 + 16) = v20;
                return 0;
              }
            }
          }
          goto LABEL_129;
        }
      }
      return 4294967190LL;
    }
    goto LABEL_62;
  }
  v57 = *(_DWORD *)(a2 + 112);
  if ( (v57 & 0x20) == 0 )
  {
    v58 = a4[1];
    v59 = *(_QWORD *)(v58 + 24);
    if ( v59 )
    {
      *(_DWORD *)(a2 + 112) = v57 | 0x20;
      if ( v59 == 3
        && (v60 = *(unsigned __int8 **)(v58 + 16), v61 = *v60, (unsigned int)(v61 - 58) >= 0xFFFFFFF7)
        && (v62 = v60[1], (unsigned int)(v62 - 58) >= 0xFFFFFFF6)
        && (v63 = v60[2], (unsigned int)(v63 - 58) >= 0xFFFFFFF6) )
      {
        v64 = 10 * v62 + 100 * v61 + v63 - 5328;
      }
      else
      {
        v64 = -1;
      }
      *(_DWORD *)(a2 + 108) = v64;
      if ( v64 == 101 || v64 == -1 )
        return 4294966765LL;
      else
        return 0;
    }
  }
  return result;
}
