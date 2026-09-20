// _ZSTD_decompressStream @ 0x1004e1f6c
__int64 __fastcall ZSTD_decompressStream(__int64 a1, __int64 *a2, __int64 *a3)
{
  unsigned __int64 v3; // x10
  unsigned __int64 v4; // x11
  __int64 v5; // x8
  unsigned __int64 v6; // x12
  unsigned __int64 v7; // x13
  __int64 v8; // x9
  void *v9; // x14
  unsigned __int64 FrameHeader_advanced; // x27
  unsigned int *v14; // x24
  __int64 v15; // x26
  _QWORD *v16; // x25
  char *v17; // x27
  int v18; // w8
  __int64 v19; // x9
  __int64 v20; // x8
  unsigned __int64 v21; // x22
  unsigned __int64 v22; // x23
  size_t v23; // x28
  size_t v24; // x8
  size_t v25; // x9
  size_t v26; // x2
  unsigned __int64 v27; // x27
  unsigned int v28; // w8
  __int128 v29; // q0
  size_t v30; // x2
  unsigned __int64 v31; // x22
  unsigned __int64 v32; // x8
  char *v33; // x23
  __int64 v34; // x27
  size_t v35; // x28
  unsigned __int64 v36; // x8
  __int64 v37; // x0
  __int64 v38; // x9
  int v39; // w8
  unsigned __int64 v40; // x0
  unsigned __int64 v41; // x8
  unsigned int v42; // w10
  unsigned __int64 v43; // x9
  unsigned __int64 v44; // x22
  unsigned __int64 v45; // x28
  unsigned __int64 v46; // x8
  unsigned __int64 v47; // x9
  unsigned __int64 v48; // x8
  unsigned __int64 v49; // x10
  _DWORD *v50; // x11
  __int64 v51; // x8
  char *v52; // x0
  void (__fastcall *v53)(_QWORD); // x8
  __int64 (__fastcall *v54)(_QWORD, unsigned __int64); // x8
  unsigned __int64 v55; // x9
  unsigned __int64 v56; // x10
  unsigned __int64 v57; // x28
  __int64 v58; // x9
  size_t v59; // x22
  size_t v60; // x28
  char *v61; // x23
  unsigned __int64 v62; // x0
  char *v63; // x22
  char *v64; // x11
  void *v65; // x8
  char *v66; // x9
  int v67; // w8
  __int64 v68; // x21
  int InputType; // w0
  __int64 v70; // x8
  unsigned int v72; // w8
  unsigned __int64 v73; // x8
  unsigned __int64 v74; // x8
  __int64 v75; // x0
  unsigned __int64 v76; // x0
  char *v77; // x8
  size_t v78; // [xsp+8h] [xbp-C8h]
  char *v79; // [xsp+10h] [xbp-C0h]
  void *v80; // [xsp+18h] [xbp-B8h]
  unsigned __int64 v81; // [xsp+20h] [xbp-B0h]
  __int64 v82; // [xsp+28h] [xbp-A8h]
  unsigned __int64 v83; // [xsp+30h] [xbp-A0h]
  unsigned __int64 v84; // [xsp+38h] [xbp-98h]
  unsigned __int64 v85; // [xsp+40h] [xbp-90h]
  _DWORD *__src; // [xsp+48h] [xbp-88h]
  char *v87; // [xsp+50h] [xbp-80h]
  char *v88; // [xsp+58h] [xbp-78h]
  void *__dst; // [xsp+60h] [xbp-70h] BYREF
  __int64 v90; // [xsp+68h] [xbp-68h] BYREF
  size_t v91; // [xsp+70h] [xbp-60h]

  v4 = a3[1];
  v3 = a3[2];
  v5 = *a3;
  v7 = a2[1];
  v6 = a2[2];
  v8 = *a2;
  v9 = (void *)(*a2 + v6);
  __dst = v9;
  if ( v4 < v3 )
    return -72;
  if ( v6 > v7 )
    return -70;
  v78 = v4 - v3;
  v80 = v9;
  v81 = v6;
  v84 = v3;
  v85 = v7;
  v83 = v4;
  v14 = (unsigned int *)(a1 + 29944);
  if ( *(_DWORD *)(a1 + 30320) == 1 )
  {
    if ( *(_DWORD *)(a1 + 30236) )
    {
      FrameHeader_advanced = -104;
      if ( *(_QWORD *)(a1 + 30328) != v8 || *(_QWORD *)(a1 + 30344) != v6 || *(_QWORD *)(a1 + 30336) != v7 )
        return FrameHeader_advanced;
    }
  }
  __src = (_DWORD *)(a1 + 95940);
  v87 = (char *)(v5 + v4);
  v88 = (char *)(v5 + v3);
  v15 = v8 + v7;
  v82 = a1 + 30328;
  v16 = (_QWORD *)(a1 + 30288);
  v79 = (char *)(v5 + v3);
LABEL_11:
  v17 = (char *)__dst;
  while ( 1 )
  {
    v18 = v14[73];
    if ( v18 != 4 )
    {
      if ( v18 > 1 )
      {
        if ( v18 == 2 )
        {
          __dst = v17;
LABEL_94:
          v55 = v87 - v88;
          v28 = v14[13];
          if ( v28 - 3 >= 2 )
          {
            v27 = *(_QWORD *)(a1 + 29920);
          }
          else
          {
            v27 = *(_QWORD *)(a1 + 29920);
            if ( !v14[12] )
            {
              if ( v27 >= v55 )
                v56 = v87 - v88;
              else
                v56 = *(_QWORD *)(a1 + 29920);
              if ( v56 <= 1 )
                v57 = 1;
              else
                v57 = v56;
              goto LABEL_104;
            }
          }
          v57 = v27;
          if ( v27 )
          {
LABEL_104:
            if ( v55 >= v57 )
            {
              v62 = sub_1004E28A0(a1, &__dst, v15, v88, v57);
              FrameHeader_advanced = v62;
              v88 += v57;
LABEL_123:
              if ( v62 < 0xFFFFFFFFFFFFFF89LL )
                goto LABEL_11;
              return FrameHeader_advanced;
            }
            if ( v88 == v87 )
            {
              v64 = v87;
              v63 = v79;
              goto LABEL_128;
            }
            v14[73] = 3;
LABEL_107:
            v58 = *(_QWORD *)(a1 + 30256);
            v59 = v27 - v58;
            if ( v28 == 7 )
            {
              if ( v59 >= v87 - v88 )
                v60 = v87 - v88;
              else
                v60 = v27 - v58;
              if ( !v60 )
                goto LABEL_120;
              v61 = v88;
            }
            else
            {
              if ( v59 > *(_QWORD *)(a1 + 30248) - v58 )
                return -20;
              v61 = v88;
              if ( v59 >= v87 - v88 )
                v60 = v87 - v88;
              else
                v60 = v27 - v58;
              if ( !v60 )
                goto LABEL_120;
              memcpy((void *)(*(_QWORD *)(a1 + 30240) + v58), v88, v60);
              v58 = *(_QWORD *)(a1 + 30256);
            }
            v88 = &v61[v60];
            *(_QWORD *)(a1 + 30256) = v58 + v60;
LABEL_120:
            if ( v60 < v59 )
              goto LABEL_127;
            *(_QWORD *)(a1 + 30256) = 0;
            v62 = sub_1004E28A0(a1, &__dst, v15, *(_QWORD *)(a1 + 30240), v27);
            FrameHeader_advanced = v62;
            goto LABEL_123;
          }
          v63 = v79;
          v64 = v88;
LABEL_150:
          v14[73] = 0;
          goto LABEL_128;
        }
        if ( v18 == 3 )
        {
          __dst = v17;
          v27 = *(_QWORD *)(a1 + 29920);
          v28 = v14[13];
          goto LABEL_107;
        }
      }
      else
      {
        if ( !v18 )
        {
          v26 = 0;
          __dst = v17;
          v14[73] = 1;
          *(_QWORD *)(a1 + 30256) = 0;
          *(_QWORD *)(a1 + 30296) = 0;
          *(_QWORD *)(a1 + 30304) = 0;
          *v16 = 0;
          *(_DWORD *)(a1 + 30312) = 0;
          v29 = *(_OWORD *)a2;
          *(_QWORD *)(v82 + 16) = a2[2];
          *(_OWORD *)v82 = v29;
          goto LABEL_33;
        }
        if ( v18 == 1 )
        {
          __dst = v17;
          v26 = *(_QWORD *)(a1 + 30304);
LABEL_33:
          FrameHeader_advanced = ZSTD_getFrameHeader_advanced((int)a1 + 29928, __src, v26);
          if ( v14[70] && *(_QWORD *)(a1 + 30216) )
            sub_1004E27E8(a1);
          if ( FrameHeader_advanced > 0xFFFFFFFFFFFFFF88LL )
            return FrameHeader_advanced;
          if ( FrameHeader_advanced )
          {
            v30 = *(_QWORD *)(a1 + 30304);
            v31 = FrameHeader_advanced - v30;
            if ( FrameHeader_advanced - v30 <= v87 - v88 )
            {
              memcpy((char *)__src + v30, v88, FrameHeader_advanced - v30);
              *(_QWORD *)(a1 + 30304) = FrameHeader_advanced;
              v88 += v31;
              goto LABEL_11;
            }
            if ( v87 != v88 )
            {
              memcpy((char *)__src + v30, v88, v87 - v88);
              v30 = *(_QWORD *)(a1 + 30304) + v87 - v88;
              *(_QWORD *)(a1 + 30304) = v30;
            }
            a3[2] = a3[1];
            v40 = ZSTD_getFrameHeader_advanced((int)a1 + 29928, __src, v30);
            if ( v40 <= 0xFFFFFFFFFFFFFF88LL )
            {
              v74 = 2;
              if ( !v14[40] )
                v74 = 6;
              if ( v74 <= FrameHeader_advanced )
                v74 = FrameHeader_advanced;
              return v74 - *(_QWORD *)(a1 + 30304) + 3;
            }
            return v40;
          }
          v32 = *(_QWORD *)(a1 + 29928);
          if ( v32 != -1 && v14[1] != 1 )
          {
            v33 = (char *)__dst;
            v34 = v15 - (_QWORD)__dst;
            if ( v15 - (__int64)__dst >= v32 )
            {
              sub_1004E0E0C(&v90, v79, v78);
              v35 = v91;
              if ( v91 <= v78 )
              {
                v75 = sub_1004E13DC(a1);
                v63 = v79;
                v76 = sub_1004E0F68(a1, v33, v34, v79, v35, 0, 0, v75);
                FrameHeader_advanced = v76;
                if ( v76 > 0xFFFFFFFFFFFFFF88LL )
                  return FrameHeader_advanced;
                v64 = &v79[v35];
                v77 = &v33[v76];
                if ( !v33 )
                  v77 = 0;
                __dst = v77;
                *(_QWORD *)(a1 + 29920) = 0;
                goto LABEL_150;
              }
            }
          }
          if ( v14[94] == 1 && v14[1] != 1 )
          {
            v36 = *(_QWORD *)(a1 + 29928);
            if ( v36 != -1 && v15 - (__int64)__dst < v36 )
              return -70;
          }
          v37 = sub_1004E13DC(a1);
          ZSTD_decompressBegin_usingDDict(a1, v37);
          if ( v14[40] || *__src >> 4 != 25481893 )
          {
            v40 = sub_1004E195C(a1, __src, *(_QWORD *)(a1 + 30304));
            if ( v40 > 0xFFFFFFFFFFFFFF88LL )
              return v40;
            v39 = 2;
            v38 = 3;
          }
          else
          {
            v38 = (unsigned int)__src[1];
            v39 = 7;
          }
          *(_QWORD *)(a1 + 29920) = v38;
          v14[13] = v39;
          v41 = *(_QWORD *)(a1 + 29936);
          if ( v41 <= 0x400 )
            v41 = 1024;
          *(_QWORD *)(a1 + 29936) = v41;
          if ( v41 > *(_QWORD *)(a1 + 30264) )
            return -16;
          v42 = v14[72];
          LODWORD(v43) = *v14;
          if ( v42 )
          {
            if ( (unsigned int)v43 >= v42 )
              LODWORD(v43) = v14[72];
            *v14 = v43;
          }
          if ( (unsigned int)v43 <= 4 )
            v44 = 4;
          else
            v44 = (unsigned int)v43;
          if ( v14[94] )
          {
            v45 = 0;
          }
          else
          {
            if ( v41 >= (unsigned int)v43 )
              v43 = (unsigned int)v43;
            else
              v43 = v41;
            if ( v43 >= 0x20000 )
              v43 = 0x20000;
            v46 = v41 + 2 * v43 + 64;
            if ( v46 >= *(_QWORD *)(a1 + 29928) )
              v45 = *(_QWORD *)(a1 + 29928);
            else
              v45 = v46;
          }
          v47 = *(_QWORD *)(a1 + 30248);
          v48 = *(_QWORD *)(a1 + 30280);
          if ( v48 + v47 >= 3 * (v45 + v44) )
          {
            v50 = __src;
            v49 = *(_QWORD *)(__src + 5) + 1LL;
          }
          else
          {
            v49 = 0;
            v50 = __src;
          }
          *(_QWORD *)(v50 + 5) = v49;
          if ( v47 >= v44 && v48 >= v45 && v49 < 0x80 )
            goto LABEL_93;
          v51 = *(_QWORD *)(a1 + 30168);
          if ( v51 )
          {
            if ( v45 + v44 <= v51 - 95968 )
            {
              v52 = *(char **)(a1 + 30240);
LABEL_92:
              *(_QWORD *)(a1 + 30248) = v44;
              *(_QWORD *)(a1 + 30272) = &v52[v44];
              *(_QWORD *)(a1 + 30280) = v45;
LABEL_93:
              v14[73] = 2;
              goto LABEL_94;
            }
          }
          else
          {
            if ( *(_QWORD *)(a1 + 30240) )
            {
              v53 = *(void (__fastcall **)(_QWORD))(a1 + 30136);
              if ( v53 )
                v53(*(_QWORD *)(a1 + 30144));
              else
                free(*(void **)(a1 + 30240));
            }
            *(_QWORD *)(a1 + 30248) = 0;
            *(_QWORD *)(a1 + 30280) = 0;
            v54 = *(__int64 (__fastcall **)(_QWORD, unsigned __int64))(a1 + 30128);
            if ( v54 )
              v52 = (char *)v54(*(_QWORD *)(a1 + 30144), v45 + v44);
            else
              v52 = (char *)malloc(v45 + v44);
            *(_QWORD *)(a1 + 30240) = v52;
            if ( v52 )
              goto LABEL_92;
          }
          return -64;
        }
      }
      __dst = v17;
      return -1;
    }
    v19 = *(_QWORD *)(a1 + 30296);
    v20 = *(_QWORD *)(a1 + 30288);
    v21 = v19 - v20;
    v22 = v15 - (_QWORD)v17;
    if ( v15 - (__int64)v17 >= (unsigned __int64)(v19 - v20) )
      v23 = v19 - v20;
    else
      v23 = v15 - (_QWORD)v17;
    if ( v23 )
    {
      memcpy(v17, (const void *)(*(_QWORD *)(a1 + 30272) + v20), v23);
      v20 = *(_QWORD *)(a1 + 30288);
    }
    if ( v17 )
      v17 += v23;
    else
      v17 = 0;
    v24 = v20 + v23;
    *v16 = v24;
    if ( v21 > v22 )
      break;
    v14[73] = 2;
    v25 = *(_QWORD *)(a1 + 30280);
    if ( v25 < *(_QWORD *)(a1 + 29928) && v24 + *v14 > v25 )
    {
      *v16 = 0;
      *(_QWORD *)(a1 + 30296) = 0;
    }
  }
  __dst = v17;
LABEL_127:
  v63 = v79;
  v64 = v88;
LABEL_128:
  a3[2] = (__int64)&v64[-*a3];
  v65 = __dst;
  v66 = (char *)__dst - *a2;
  a2[2] = (__int64)v66;
  *(_OWORD *)v82 = *(_OWORD *)a2;
  *(_QWORD *)(v82 + 16) = v66;
  if ( v64 == v63 && v65 == v80 )
  {
    v67 = v14[93];
    v14[93] = v67 + 1;
    if ( v67 >= 15 )
    {
      if ( v81 == v85 )
        return -80;
      if ( v83 == v84 )
        return -82;
    }
  }
  else
  {
    v14[93] = 0;
  }
  v68 = *(_QWORD *)(a1 + 29920);
  if ( v68 )
  {
    InputType = ZSTD_nextInputType(a1);
    v70 = 3;
    if ( InputType != 2 )
      v70 = 0;
    return v68 - *(_QWORD *)(a1 + 30256) + v70;
  }
  else
  {
    v72 = v14[92];
    if ( *(_QWORD *)(a1 + 30296) == *(_QWORD *)(a1 + 30288) )
    {
      if ( v72 )
      {
        v73 = a3[2];
        if ( v73 >= a3[1] )
        {
          v14[73] = 2;
          return 1;
        }
        else
        {
          FrameHeader_advanced = 0;
          a3[2] = v73 + 1;
        }
      }
      else
      {
        return 0;
      }
    }
    else
    {
      FrameHeader_advanced = 1;
      if ( !v72 )
      {
        --a3[2];
        v14[92] = 1;
      }
    }
  }
  return FrameHeader_advanced;
}
