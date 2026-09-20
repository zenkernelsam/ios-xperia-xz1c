// _ikcp_input @ 0x1003f7094
__int64 __fastcall ikcp_input(__int64 a1, char *a2, __int64 a3, int a4, int a5, int a6, int a7, int a8)
{
  __int64 v8; // x20
  int v11; // w21
  __int64 v12; // x8
  int v13; // w8
  int v14; // w11
  unsigned int v15; // w8
  unsigned int v16; // w9
  unsigned int v17; // w10
  void **v18; // x21
  int v19; // w24
  int v20; // w9
  size_t v21; // x25
  bool v22; // cf
  int v23; // w27
  int v24; // w23
  void **v25; // x0
  void ***v26; // x8
  void **v27; // x22
  char *v28; // x26
  int *v29; // x8
  int v30; // w9
  int v31; // w8
  int v32; // w11
  int v33; // w8
  __int64 v34; // x10
  __int64 v35; // x12
  bool v36; // vf
  __int64 v37; // x10
  unsigned __int64 v38; // x10
  int v39; // w8
  int v40; // w8
  unsigned int v41; // w9
  char *v42; // x22
  int v43; // w8
  unsigned int v44; // w26
  size_t v45; // x0
  _DWORD *v46; // x0
  int v47; // w10
  unsigned int v48; // w8
  _DWORD *v49; // x8
  _BOOL4 v50; // w8
  _BOOL4 v51; // w9
  bool v52; // zf
  unsigned int v53; // w8
  unsigned int v54; // w9
  unsigned int v55; // w10
  void **v56; // x8
  _QWORD *v57; // x9
  int v58; // w10
  _DWORD *v59; // x27
  _QWORD *v60; // x10
  _DWORD *v61; // x0
  unsigned __int64 v62; // x8
  unsigned int v63; // w9
  unsigned int *v64; // x8
  size_t v65; // x0
  _DWORD *v66; // x0
  _DWORD *v67; // x27
  void **v68; // x9
  int v69; // w10
  unsigned int v70; // w11
  unsigned int v71; // w11
  unsigned int v72; // w8
  unsigned int v73; // w11
  char v75; // [xsp+0h] [xbp-A0h]
  int v76; // [xsp+1Ch] [xbp-84h]
  unsigned __int64 v77; // [xsp+20h] [xbp-80h]
  int v78; // [xsp+28h] [xbp-78h]
  int v79; // [xsp+2Ch] [xbp-74h]
  int v80; // [xsp+30h] [xbp-70h]
  _DWORD *v81; // [xsp+38h] [xbp-68h]
  unsigned int v82; // [xsp+40h] [xbp-60h]
  unsigned int v83; // [xsp+48h] [xbp-58h]

  v8 = a3;
  v11 = *(_DWORD *)(a1 + 16);
  if ( (*(_BYTE *)(a1 + 248) & 2) != 0 && *(_QWORD *)(a1 + 264) )
    ikcp_log(a1, 2, "[RI] %d bytes", a4, a5, a6, a7, a8, a3);
  v12 = 0xFFFFFFFFLL;
  if ( a2 )
  {
    v76 = v11;
    if ( (int)v8 >= 24 )
    {
      if ( v8 > 23 )
      {
        v78 = 0;
        v77 = 0;
        v18 = (void **)(a1 + 168);
        v81 = (_DWORD *)(a1 + 20);
        do
        {
          v19 = *(_DWORD *)a2;
          if ( *(_DWORD *)a2 != *(_DWORD *)a1 )
            return 0xFFFFFFFFLL;
          v20 = ((unsigned __int8)a2[23] << 16) | ((unsigned __int8)a2[22] << 8) | (unsigned __int8)a2[21];
          v12 = 4294967294LL;
          if ( v20 << 8 < 0 )
            return v12;
          v21 = (unsigned __int8)a2[20] | (unsigned int)(v20 << 8);
          v22 = v8 - 24 >= v21;
          v8 = v8 - 24 - v21;
          if ( !v22 )
            return v12;
          v23 = (unsigned __int8)a2[4];
          if ( (unsigned int)(v23 - 85) < 0xFFFFFFFC )
            return 4294967293LL;
          v79 = (unsigned __int8)a2[5];
          v82 = *((_DWORD *)a2 + 2);
          v24 = *((_DWORD *)a2 + 4);
          v83 = *((_DWORD *)a2 + 3);
          v80 = *((unsigned __int16 *)a2 + 3);
          *(_DWORD *)(a1 + 64) = v80;
          v25 = *(void ***)(a1 + 168);
          if ( v25 != v18 )
          {
            do
            {
              if ( v24 - *((_DWORD *)v25 + 9) < 1 )
                break;
              v27 = (void **)*v25;
              v26 = (void ***)v25[1];
              v27[1] = v26;
              *v26 = v27;
              *v25 = 0;
              v25[1] = 0;
              if ( off_1008032B0 )
                ((void (*)(void))off_1008032B0)();
              else
                free(v25);
              --*(_DWORD *)(a1 + 96);
              v25 = v27;
            }
            while ( v27 != v18 );
            v25 = (void **)*v18;
          }
          v28 = a2 + 24;
          v29 = (int *)v25 + 9;
          if ( v25 == v18 )
            v29 = (int *)(a1 + 20);
          v30 = *v29;
          *(_DWORD *)(a1 + 16) = *v29;
          v12 = 4294967293LL;
          if ( v23 > 82 )
          {
            if ( v23 == 83 )
            {
              *(_DWORD *)(a1 + 72) |= 2u;
              if ( (*(_BYTE *)(a1 + 248) & 0x40) != 0 && *(_QWORD *)(a1 + 264) )
                ikcp_log(a1, 64, "input probe", a4, a5, a6, a7, a8, v75);
            }
            else
            {
              if ( v23 != 84 )
                return v12;
              if ( (*(_BYTE *)(a1 + 248) & 0x80) != 0 && *(_QWORD *)(a1 + 264) )
                ikcp_log(a1, 128, "input wins: %lu", a4, a5, a6, a7, a8, v80);
            }
          }
          else if ( v23 == 81 )
          {
            if ( (*(_BYTE *)(a1 + 248) & 0x10) != 0 && *(_QWORD *)(a1 + 264) )
              ikcp_log(a1, 16, "input psh: sn=%lu ts=%lu", a4, a5, a6, a7, a8, v83);
            if ( (int)(v83 - (*(_DWORD *)(a1 + 24) + *(_DWORD *)(a1 + 60))) < 0 )
            {
              v40 = *(_DWORD *)(a1 + 208);
              v41 = v40 + 1;
              if ( (unsigned int)(v40 + 1) <= *(_DWORD *)(a1 + 212) )
              {
                v59 = *(_DWORD **)(a1 + 200);
              }
              else
              {
                v42 = v28;
                v43 = 8;
                do
                {
                  v44 = v43;
                  v43 *= 2;
                }
                while ( v44 < v41 );
                v45 = 8LL * v44;
                if ( off_1008032A8 )
                  v46 = (_DWORD *)off_1008032A8(v45);
                else
                  v46 = malloc(v45);
                v59 = v46;
                if ( !v46 )
                  sub_100524D10();
                v61 = *(_DWORD **)(a1 + 200);
                if ( v61 )
                {
                  if ( *(_DWORD *)(a1 + 208) )
                  {
                    v62 = 0;
                    v63 = 1;
                    do
                    {
                      v59[v63 - 1] = v61[v63 - 1];
                      v59[v63] = v61[v63];
                      ++v62;
                      v63 += 2;
                    }
                    while ( v62 < *(unsigned int *)(a1 + 208) );
                  }
                  if ( off_1008032B0 )
                    ((void (*)(void))off_1008032B0)();
                  else
                    free(v61);
                }
                *(_QWORD *)(a1 + 200) = v59;
                *(_DWORD *)(a1 + 212) = v44;
                v40 = *(_DWORD *)(a1 + 208);
                v28 = v42;
              }
              v64 = &v59[2 * v40];
              *v64 = v83;
              v64[1] = v82;
              ++*(_DWORD *)(a1 + 208);
              if ( (int)(v83 - *(_DWORD *)(a1 + 24)) >= 0 )
              {
                v65 = (unsigned int)(v21 + 72);
                if ( off_1008032A8 )
                  v66 = (_DWORD *)off_1008032A8(v65);
                else
                  v66 = malloc(v65);
                v67 = v66;
                v66[4] = v19;
                v66[5] = 81;
                v66[6] = v79;
                v66[7] = v80;
                v66[8] = v82;
                v66[9] = v83;
                v66[10] = v24;
                v66[11] = v21;
                if ( (_DWORD)v21 )
                  memcpy(v66 + 16, v28, v21);
                ikcp_parse_data(a1, v67);
              }
            }
          }
          else
          {
            if ( v23 != 82 )
              return v12;
            v31 = *(_DWORD *)(a1 + 76) - v82;
            if ( v31 >= 0 )
            {
              v32 = *(_DWORD *)(a1 + 44);
              if ( v32 )
              {
                v33 = v31 - v32;
                if ( v33 >= 0 )
                  v34 = (unsigned int)v33;
                else
                  v34 = (unsigned int)-v33;
                v35 = 3LL * *(int *)(a1 + 40);
                v36 = __OFADD__(v35, v34);
                v37 = v35 + v34;
                if ( v37 < 0 != v36 )
                  v37 += 3;
                v38 = (unsigned __int64)v37 >> 2;
                v39 = v33 + 8 * v32;
                if ( v39 < 8 )
                  v31 = 1;
                else
                  v31 = v39 / 8;
              }
              else
              {
                LODWORD(v38) = (unsigned int)v31 >> 1;
              }
              *(_DWORD *)(a1 + 40) = v38;
              *(_DWORD *)(a1 + 44) = v31;
              if ( *(_DWORD *)(a1 + 80) <= (unsigned int)(4 * v38) )
                v47 = 4 * v38;
              else
                v47 = *(_DWORD *)(a1 + 80);
              v48 = v47 + v31;
              if ( *(_DWORD *)(a1 + 52) > v48 )
                v48 = *(_DWORD *)(a1 + 52);
              if ( v48 >= 0xEA60 )
                v48 = 60000;
              *(_DWORD *)(a1 + 48) = v48;
            }
            if ( (int)(v83 - v30) >= 0 && (int)(v83 - *v81) < 0 )
            {
              v56 = v25;
              while ( v56 != v18 )
              {
                v57 = *v56;
                v58 = *((_DWORD *)v56 + 9);
                if ( v83 == v58 )
                {
                  v60 = v56[1];
                  v57[1] = v60;
                  *v60 = v57;
                  *v56 = 0;
                  v56[1] = 0;
                  if ( off_1008032B0 )
                    off_1008032B0(v56);
                  else
                    free(v56);
                  --*(_DWORD *)(a1 + 96);
                  v25 = *(void ***)(a1 + 168);
                  break;
                }
                v56 = (void **)*v56;
                if ( (int)(v83 - v58) < 0 )
                  break;
              }
            }
            v49 = (_DWORD *)v25 + 9;
            if ( v25 == v18 )
              v49 = (_DWORD *)(a1 + 20);
            *(_DWORD *)(a1 + 16) = *v49;
            v50 = (int)(v83 - HIDWORD(v77)) > 0;
            v51 = (int)(v82 - v77) > 0;
            v52 = !v50 || !v51;
            if ( v50 && v51 )
              v53 = v83;
            else
              v53 = HIDWORD(v77);
            if ( v52 )
              v54 = v77;
            else
              v54 = v82;
            if ( v78 )
              v55 = v53;
            else
              v55 = v83;
            if ( !v78 )
              v54 = v82;
            v77 = __PAIR64__(v55, v54);
            if ( (*(_BYTE *)(a1 + 248) & 0x20) != 0 && *(_QWORD *)(a1 + 264) )
              ikcp_log(a1, 32, "input ack: sn=%lu rtt=%ld rto=%ld", a4, a5, a6, a7, a8, v83);
            v78 = 1;
          }
          a2 = &v28[v21];
        }
        while ( v8 > 23 );
        v13 = *(_DWORD *)(a1 + 16);
        if ( v78 )
        {
          v14 = v76;
          if ( ((HIDWORD(v77) - v13) & 0x80000000) == 0 && HIDWORD(v77) - *v81 < 0 )
          {
            v68 = (void **)*v18;
            if ( *v18 != v18 )
            {
              do
              {
                v69 = *((_DWORD *)v68 + 9);
                if ( HIDWORD(v77) - v69 < 0 )
                  break;
                if ( HIDWORD(v77) != v69 && (int)v77 - *((_DWORD *)v68 + 8) >= 0 )
                  ++*((_DWORD *)v68 + 14);
                v68 = (void **)*v68;
              }
              while ( v68 != v18 );
            }
          }
          goto LABEL_9;
        }
      }
      else
      {
        v13 = *(_DWORD *)(a1 + 16);
      }
      v14 = v76;
LABEL_9:
      if ( v13 - v14 < 1 )
        return 0;
      v16 = *(_DWORD *)(a1 + 64);
      v15 = *(_DWORD *)(a1 + 68);
      if ( v15 >= v16 )
        return 0;
      v17 = *(_DWORD *)(a1 + 8);
      if ( v15 >= *(_DWORD *)(a1 + 36) )
      {
        v70 = *(_DWORD *)(a1 + 128);
        if ( v70 <= v17 )
          v70 = *(_DWORD *)(a1 + 8);
        v71 = v70 + (v17 >> 4) + v17 * v17 / v70;
        *(_DWORD *)(a1 + 128) = v71;
        if ( v17 + v17 * v15 <= v71 )
        {
          v72 = v17 + v71 - 1;
          if ( v17 <= 1 )
            v73 = 1;
          else
            v73 = v17;
          v15 = v72 / v73;
          *(_DWORD *)(a1 + 68) = v15;
        }
      }
      else
      {
        *(_DWORD *)(a1 + 68) = ++v15;
        *(_DWORD *)(a1 + 128) += v17;
      }
      if ( v15 <= v16 )
      {
        return 0;
      }
      else
      {
        v12 = 0;
        *(_DWORD *)(a1 + 68) = v16;
        *(_DWORD *)(a1 + 128) = v17 * v16;
      }
    }
  }
  return v12;
}
