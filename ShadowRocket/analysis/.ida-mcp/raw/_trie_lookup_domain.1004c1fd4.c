// _trie_lookup_domain @ 0x1004c1fd4
unsigned __int64 __fastcall trie_lookup_domain(_QWORD *a1, char *__s, __int64 a3)
{
  char *v4; // x20
  _QWORD *v6; // x22
  size_t v7; // x21
  unsigned __int64 result; // x0
  unsigned __int64 v9; // x8
  int v10; // w9
  __int64 v11; // x8
  __int64 v12; // x26
  unsigned __int64 *v13; // x25
  _QWORD *v14; // x28
  unsigned __int64 v15; // x22
  int v16; // w9
  size_t v17; // x9
  unsigned __int64 v18; // x27
  unsigned __int64 v19; // x23
  size_t v20; // x24
  int v21; // w0
  unsigned __int64 v22; // x8
  int v23; // w9
  bool v24; // cc
  unsigned __int64 v26; // x10
  int v27; // w0
  unsigned __int64 v28; // x8
  int v29; // w9
  unsigned __int64 v32; // x10
  int v33; // w0
  unsigned __int64 v34; // x8
  int v35; // w9
  bool v36; // cc
  unsigned __int64 v38; // x10
  unsigned __int64 v39; // x27
  __int64 v40; // x8
  __int64 v41; // x26
  _QWORD *v42; // x28
  unsigned __int64 v43; // x22
  int v44; // w9
  size_t v45; // x8
  size_t v46; // x9
  unsigned __int64 v47; // x27
  unsigned __int64 v48; // x23
  size_t v49; // x24
  int v50; // w0
  unsigned __int64 v51; // x8
  int v52; // w9
  bool v53; // cc
  unsigned __int64 v55; // x10
  int v56; // w0
  unsigned __int64 v57; // x8
  int v58; // w9
  unsigned __int64 v61; // x10
  int v62; // w0
  unsigned __int64 v63; // x8
  int v64; // w9
  unsigned __int64 v67; // x10
  unsigned __int64 v68; // x27
  size_t v69; // x8
  char *v70; // [xsp+8h] [xbp-A8h]
  char *v71; // [xsp+8h] [xbp-A8h]
  __int64 v72; // [xsp+10h] [xbp-A0h]
  __int64 v73; // [xsp+10h] [xbp-A0h]
  __int64 v74; // [xsp+18h] [xbp-98h]
  __int64 v75; // [xsp+18h] [xbp-98h]
  __int64 v76; // [xsp+20h] [xbp-90h] BYREF
  void *__p; // [xsp+28h] [xbp-88h]
  char v78; // [xsp+3Fh] [xbp-71h]
  size_t __n; // [xsp+40h] [xbp-70h]
  unsigned __int64 v80; // [xsp+48h] [xbp-68h]
  unsigned __int64 v81; // [xsp+58h] [xbp-58h] BYREF

  v4 = __s;
  v6 = (_QWORD *)*a1;
  *(_OWORD *)a3 = 0u;
  *(_OWORD *)(a3 + 16) = 0u;
  v7 = strlen(__s);
  result = 0;
  if ( v7 )
  {
    v9 = a1[3];
    if ( v7 >= v9 )
    {
      v10 = *((_DWORD *)v6 + 8);
      if ( v10 != 1 )
      {
        if ( v10 == 2 )
        {
          v11 = v7 - v9;
          if ( v11 >= 0 )
          {
            v12 = 0;
            v70 = &v4[v11];
            v72 = *v6;
            v13 = (unsigned __int64 *)(a3 + 24);
            v14 = (_QWORD *)*a1;
            v74 = *a1 + 56LL;
            while ( 1 )
            {
              sub_1004C7FBC(&v76, v72, v4);
              while ( v76 && (unsigned int)sub_1004C805C(v76, &v76) )
              {
                v15 = v80;
                v16 = v80 & 0xF;
                switch ( v16 )
                {
                  case 1:
                    if ( !v12 && __n == v7 )
                    {
                      *(_QWORD *)(a3 + 8) = 0;
                      v17 = v7;
                      goto LABEL_77;
                    }
                    break;
                  case 2:
                    if ( !v12 || *(v4 - 1) == 46 )
                    {
                      v17 = __n;
                      if ( __n + v12 == v7 && (!*v13 || WORD1(v80) < WORD1(*v13)) )
                      {
                        *(_QWORD *)(a3 + 8) = v12;
                        goto LABEL_77;
                      }
                    }
                    break;
                  case 3:
                    if ( !*v13 || WORD1(v80) < WORD1(*v13) )
                    {
                      *(_QWORD *)(a3 + 8) = v12;
                      v17 = __n;
                      goto LABEL_77;
                    }
                    break;
                  default:
                    v18 = *v13;
                    v19 = *v13 >> 16;
                    v20 = __n;
                    memcpy((char *)v14 + 57, v4, __n);
                    *(_BYTE *)(v20 + v74 + 1) = 0;
                    if ( (v15 & 4) == 0 || v20 + v12 != v7 )
                      goto LABEL_43;
                    if ( !v12 || *(v4 - 1) == 46 )
                    {
                      *((_BYTE *)v14 + 56) = 36;
                      v21 = sub_1004C3AD0(*v14, v74, &v81);
                      v22 = v81;
                      if ( v81 )
                        v23 = v21;
                      else
                        v23 = 0;
                      if ( v18 )
                        v24 = WORD1(v18) > (unsigned int)WORD1(v81);
                      else
                        v24 = 1;
                      if ( v24 )
                      {
                        v26 = v81 >> 16;
                      }
                      else
                      {
                        v22 = v18;
                        LOWORD(v26) = v19;
                      }
                      if ( v23 == 1 )
                      {
                        v18 = v22;
                        LOWORD(v19) = v26;
                      }
LABEL_43:
                      if ( (v15 & 2) != 0 && __n == v7 && !v12 )
                      {
                        *((_BYTE *)v14 + 56) = 64;
                        v27 = sub_1004C3AD0(*v14, v74, &v81);
                        v28 = v81;
                        v29 = v81 ? v27 : 0;
                        if ( !(v18 & 0xFFFFFFFF0000FFFFLL | ((unsigned __int64)(unsigned __int16)v19 << 16))
                          || (unsigned __int16)v19 > (unsigned int)WORD1(v81) )
                        {
                          v32 = v81 >> 16;
                        }
                        else
                        {
                          v28 = v18;
                          LOWORD(v32) = v19;
                        }
                        if ( v29 == 1 )
                        {
                          v18 = v28;
                          LOWORD(v19) = v32;
                        }
                      }
                    }
                    if ( (v15 & 8) != 0 )
                    {
                      *((_BYTE *)v14 + 56) = 37;
                      v33 = sub_1004C3AD0(*v14, v74, &v81);
                      v34 = v81;
                      if ( v81 )
                        v35 = v33;
                      else
                        v35 = 0;
                      if ( v18 & 0xFFFFFFFF0000FFFFLL | ((unsigned __int64)(unsigned __int16)v19 << 16) )
                        v36 = (unsigned __int16)v19 > (unsigned int)WORD1(v81);
                      else
                        v36 = 1;
                      if ( v36 )
                      {
                        v38 = v81 >> 16;
                      }
                      else
                      {
                        v34 = v18;
                        LOWORD(v38) = v19;
                      }
                      if ( v35 == 1 )
                      {
                        v18 = v34;
                        LOWORD(v19) = v38;
                      }
                    }
                    v39 = v18 & 0xFFFFFFFF0000FFFFLL | ((unsigned __int64)(unsigned __int16)v19 << 16);
                    if ( v39 != *v13 )
                    {
                      *(_QWORD *)(a3 + 8) = v12;
                      v17 = __n;
                      v15 = v39;
LABEL_77:
                      *(_QWORD *)(a3 + 16) = v17;
                      *(_QWORD *)(a3 + 24) = v15;
                    }
                    break;
                }
              }
              if ( v78 < 0 )
                operator delete(__p);
              ++v12;
              if ( ++v4 > v70 )
                return *v13;
            }
          }
        }
        return 0;
      }
      v40 = v7 - v9;
      if ( v40 < 0 )
        return 0;
      v41 = 0;
      v71 = &v4[v40];
      v73 = *v6;
      v13 = (unsigned __int64 *)(a3 + 24);
      v42 = (_QWORD *)*a1;
      v75 = *a1 + 56LL;
LABEL_84:
      sub_1004C7FBC(&v76, v73, v4);
      while ( 1 )
      {
        while ( 1 )
        {
          while ( 1 )
          {
            while ( 1 )
            {
              if ( !v76 || !(unsigned int)sub_1004C83AC(v76, &v76) )
              {
                if ( v78 < 0 )
                  operator delete(__p);
                ++v41;
                if ( ++v4 > v71 )
                  return *v13;
                goto LABEL_84;
              }
              v43 = (int)v80;
              v44 = v80 & 0xF;
              if ( v44 != 1 )
                break;
              if ( !v41 && __n == v7 )
              {
                *(_QWORD *)(a3 + 8) = 0;
                *(_QWORD *)(a3 + 16) = v7;
                goto LABEL_154;
              }
            }
            if ( v44 != 2 )
              break;
            if ( !v41 || *(v4 - 1) == 46 )
            {
              v46 = __n;
              if ( __n + v41 == v7 && (!*v13 || WORD1(v80) < WORD1(*v13)) )
              {
                *(_QWORD *)(a3 + 8) = v41;
                *(_QWORD *)(a3 + 16) = v46;
                goto LABEL_154;
              }
            }
          }
          if ( v44 != 3 )
            break;
          if ( !*v13 || WORD1(v80) < WORD1(*v13) )
          {
            v45 = __n;
            *(_QWORD *)(a3 + 8) = v41;
            *(_QWORD *)(a3 + 16) = v45;
            goto LABEL_154;
          }
        }
        v47 = *v13;
        v48 = *v13 >> 16;
        v49 = __n;
        memcpy((char *)v42 + 57, v4, __n);
        *(_BYTE *)(v49 + v75 + 1) = 0;
        if ( (v43 & 4) == 0 || v49 + v41 != v7 )
          goto LABEL_120;
        if ( !v41 || *(v4 - 1) == 46 )
          break;
LABEL_137:
        if ( (v43 & 8) != 0 )
        {
          *((_BYTE *)v42 + 56) = 37;
          v62 = sub_1004C3AD0(*v42, v75, &v81);
          v63 = v81;
          v64 = v81 ? v62 : 0;
          if ( !(v47 & 0xFFFFFFFF0000FFFFLL | ((unsigned __int64)(unsigned __int16)v48 << 16))
            || (unsigned __int16)v48 > (unsigned int)WORD1(v81) )
          {
            v67 = v81 >> 16;
          }
          else
          {
            v63 = v47;
            LOWORD(v67) = v48;
          }
          if ( v64 == 1 )
          {
            v47 = v63;
            LOWORD(v48) = v67;
          }
        }
        v68 = v47 & 0xFFFFFFFF0000FFFFLL | ((unsigned __int64)(unsigned __int16)v48 << 16);
        if ( v68 != *v13 )
        {
          v69 = __n;
          *(_QWORD *)(a3 + 8) = v41;
          *(_QWORD *)(a3 + 16) = v69;
          v43 = v68;
LABEL_154:
          *v13 = v43;
        }
      }
      *((_BYTE *)v42 + 56) = 36;
      v50 = sub_1004C3AD0(*v42, v75, &v81);
      v51 = v81;
      if ( v81 )
        v52 = v50;
      else
        v52 = 0;
      if ( v47 )
        v53 = WORD1(v47) > (unsigned int)WORD1(v81);
      else
        v53 = 1;
      if ( v53 )
      {
        v55 = v81 >> 16;
      }
      else
      {
        v51 = v47;
        LOWORD(v55) = v48;
      }
      if ( v52 == 1 )
      {
        v47 = v51;
        LOWORD(v48) = v55;
      }
LABEL_120:
      if ( (v43 & 2) != 0 && __n == v7 && !v41 )
      {
        *((_BYTE *)v42 + 56) = 64;
        v56 = sub_1004C3AD0(*v42, v75, &v81);
        v57 = v81;
        v58 = v81 ? v56 : 0;
        if ( !(v47 & 0xFFFFFFFF0000FFFFLL | ((unsigned __int64)(unsigned __int16)v48 << 16))
          || (unsigned __int16)v48 > (unsigned int)WORD1(v81) )
        {
          v61 = v81 >> 16;
        }
        else
        {
          v57 = v47;
          LOWORD(v61) = v48;
        }
        if ( v58 == 1 )
        {
          v47 = v57;
          LOWORD(v48) = v61;
        }
      }
      goto LABEL_137;
    }
  }
  return result;
}
