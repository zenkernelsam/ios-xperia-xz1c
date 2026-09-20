// _ZSTD_compressBlock_greedy @ 0x1004f4868
unsigned __int64 __fastcall ZSTD_compressBlock_greedy(__int64 a1, __int64 a2, unsigned int *a3, _OWORD *a4, __int64 a5)
{
  _OWORD *v5; // x24
  unsigned __int64 v6; // x15
  unsigned __int64 v7; // x19
  __int64 v8; // x8
  __int64 v9; // x9
  unsigned int v10; // w10
  unsigned int v11; // w13
  unsigned int v12; // w14
  _OWORD *v13; // x25
  int v14; // w8
  unsigned int v15; // w10
  unsigned int v17; // w10
  __int64 v18; // x27
  __int64 v19; // x28
  unsigned __int64 v21; // x22
  unsigned __int64 v22; // x23
  char *v23; // x9
  __int64 *v24; // x11
  __int64 v25; // x12
  unsigned __int16 *v26; // x10
  __int64 v27; // x13
  __int64 v28; // t1
  __int64 v29; // x14
  __int64 v30; // t1
  unsigned __int64 v31; // x9
  unsigned __int64 v32; // x0
  unsigned __int64 v33; // x26
  int v34; // w13
  unsigned __int64 v35; // x8
  unsigned __int64 v36; // x9
  unsigned __int64 v37; // x8
  int v38; // t1
  unsigned __int64 v39; // x10
  __int64 v40; // x20
  _OWORD *v41; // x0
  _OWORD *v42; // x1
  int v43; // w24
  __int64 v44; // x8
  __int64 v45; // x11
  __int64 v46; // x9
  unsigned __int64 v47; // x8
  _OWORD *v48; // x9
  __int128 *v49; // x10
  __int128 v50; // t1
  __int64 v51; // x8
  __int64 v52; // x26
  char *v53; // x8
  __int64 *v54; // x10
  __int64 v55; // x11
  unsigned __int16 *v56; // x9
  __int64 v57; // x12
  __int64 v58; // t1
  __int64 v59; // x13
  __int64 v60; // t1
  unsigned __int64 v61; // x20
  _OWORD *v62; // x0
  __int64 v63; // x8
  unsigned __int64 v64; // x10
  unsigned __int64 v65; // x9
  unsigned __int64 v66; // x10
  unsigned int v67; // w8
  unsigned int v68; // w9
  bool v69; // cc
  unsigned int v71; // [xsp+4h] [xbp-9Ch]
  unsigned int v72; // [xsp+8h] [xbp-98h]
  unsigned int v73; // [xsp+Ch] [xbp-94h]
  unsigned int *v74; // [xsp+10h] [xbp-90h]
  unsigned __int64 v75; // [xsp+18h] [xbp-88h]
  unsigned int v76; // [xsp+24h] [xbp-7Ch]
  char *v78; // [xsp+30h] [xbp-70h]
  unsigned __int64 v79; // [xsp+38h] [xbp-68h]
  unsigned __int64 v80; // [xsp+40h] [xbp-60h]
  unsigned __int64 v81; // [xsp+48h] [xbp-58h] BYREF

  v5 = a4;
  v6 = (unsigned __int64)a4 + a5;
  v7 = (unsigned __int64)a4 + a5 - 8;
  v8 = *(_QWORD *)(a1 + 8);
  v9 = *(unsigned int *)(a1 + 24);
  v10 = *(_DWORD *)(a1 + 272);
  if ( v10 >= 6 )
    v10 = 6;
  if ( v10 <= 4 )
    v10 = 4;
  v76 = v10;
  v11 = *a3;
  v12 = a3[1];
  v75 = v8 + v9;
  if ( (_DWORD)a4 == (_DWORD)v8 + (_DWORD)v9 )
    v13 = (_OWORD *)((char *)a4 + 1);
  else
    v13 = a4;
  v14 = (_DWORD)v13 - v8;
  v15 = 1 << *(_DWORD *)(a1 + 256);
  if ( v14 - (int)v9 > v15 && *(_DWORD *)(a1 + 40) == 0 )
    LODWORD(v9) = v14 - v15;
  v17 = v14 - v9;
  if ( v12 <= v14 - (int)v9 )
    v18 = v12;
  else
    v18 = 0;
  if ( v11 <= v17 )
    v19 = v11;
  else
    v19 = 0;
  *(_DWORD *)(a1 + 300) = 0;
  if ( (unsigned __int64)v13 < v7 )
  {
    v71 = v14 - v9;
    v72 = v12;
    v73 = v11;
    v74 = a3;
    v21 = v6 - 7;
    v79 = v6 - 1;
    v80 = v6 - 3;
    v22 = v6 - 32;
    v78 = (char *)a4 + a5;
    while ( !(_DWORD)v19 || *(_DWORD *)((char *)v13 - (unsigned int)v19 + 1) != *(_DWORD *)((char *)v13 + 1) )
    {
      v81 = 999999999;
      if ( v76 == 6 )
      {
        v32 = sub_1005034E8(a1, v13, v6, &v81);
      }
      else if ( v76 == 5 )
      {
        v32 = sub_10050329C(a1, v13, v6, &v81);
      }
      else
      {
        v32 = sub_100503054(a1, v13, v6, &v81);
      }
      v33 = v32;
      if ( v32 )
        v34 = v81;
      else
        v34 = 1;
      if ( v32 > 3 )
      {
        v6 = (unsigned __int64)v78;
        if ( v81 >= 4 )
        {
          if ( v13 > v5 && (unsigned __int64)v13 - v81 + 3 > v75 )
          {
            v36 = 2 - v81;
            v37 = (unsigned __int64)v13;
            while ( 1 )
            {
              v38 = *(unsigned __int8 *)--v37;
              if ( v38 != *((unsigned __int8 *)v13 + v36) )
                break;
              ++v33;
              if ( v37 > (unsigned __int64)v5 )
              {
                v39 = (unsigned __int64)v13 + v36;
                v13 = (_OWORD *)v37;
                if ( v39 > v75 )
                  continue;
              }
              goto LABEL_107;
            }
          }
          v37 = (unsigned __int64)v13;
LABEL_107:
          v18 = v19;
          v19 = (unsigned int)(v34 - 3);
          v13 = (_OWORD *)v37;
        }
LABEL_60:
        v40 = (char *)v13 - (char *)v5;
        v41 = *(_OWORD **)(a2 + 24);
        if ( (unsigned __int64)v13 > v22 )
        {
          v42 = v5;
          v43 = v34;
          sub_1004DD840(v41, v42, v13);
          v34 = v43;
          goto LABEL_62;
        }
        *v41 = *v5;
        v46 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v40 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v46 + v40;
          v44 = *(_QWORD *)(a2 + 8);
          v45 = a1;
        }
        else
        {
          *(_OWORD *)(v46 + 16) = v5[1];
          if ( v40 >= 33 )
          {
            v47 = v46 + v40;
            v48 = (_OWORD *)(v46 + 32);
            v49 = v5 + 3;
            do
            {
              *v48 = *(v49 - 1);
              v50 = *v49;
              v49 += 2;
              v48[1] = v50;
              v48 += 2;
            }
            while ( (unsigned __int64)v48 < v47 );
          }
LABEL_62:
          *(_QWORD *)(a2 + 24) += v40;
          v44 = *(_QWORD *)(a2 + 8);
          v45 = a1;
          if ( (unsigned __int64)v40 >= 0x10000 )
          {
            v65 = (unsigned __int64)(v44 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 1;
            *(_DWORD *)(a2 + 76) = v65;
          }
          v6 = (unsigned __int64)v78;
        }
        *(_WORD *)(v44 + 4) = v40;
        *(_DWORD *)v44 = v34;
        if ( v33 - 3 >= 0x10000 )
        {
          v66 = (unsigned __int64)(v44 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v66;
        }
        *(_WORD *)(v44 + 6) = v33 - 3;
        *(_QWORD *)(a2 + 8) = v44 + 8;
        if ( *(_DWORD *)(v45 + 300) )
          *(_DWORD *)(v45 + 300) = 0;
        v5 = (_OWORD *)((char *)v13 + v33);
        if ( (_DWORD)v18 && (unsigned __int64)v5 <= v7 )
        {
          v51 = v19;
          v52 = v18;
          while ( 1 )
          {
            v19 = v52;
            v52 = v51;
            if ( *(_DWORD *)v5 != *(_DWORD *)((char *)v5 - (unsigned int)v19) )
            {
              v18 = v19;
              v19 = v51;
              break;
            }
            v53 = (char *)v5 + 4;
            v54 = (__int64 *)((char *)v5 - (unsigned int)v19 + 4);
            if ( v21 <= (unsigned __int64)v5 + 4 )
            {
              v56 = (unsigned __int16 *)v5 + 2;
            }
            else
            {
              if ( *v54 != *(_QWORD *)v53 )
              {
                v61 = __clz(__rbit64(*(_QWORD *)v53 ^ *v54)) >> 3;
                goto LABEL_97;
              }
              v55 = 0;
              v56 = (unsigned __int16 *)v5 + 6;
              v54 = (__int64 *)((char *)v5 - (unsigned int)v19 + 12);
              while ( (unsigned __int64)v56 < v21 )
              {
                v58 = *v54++;
                v57 = v58;
                v60 = *(_QWORD *)v56;
                v56 += 4;
                v59 = v60;
                v55 += 8;
                if ( v57 != v60 )
                {
                  v61 = v55 + (__clz(__rbit64(v59 ^ v57)) >> 3);
                  goto LABEL_97;
                }
              }
            }
            if ( (unsigned __int64)v56 < v80 && *(_DWORD *)v54 == *(_DWORD *)v56 )
            {
              v54 = (__int64 *)((char *)v54 + 4);
              v56 += 2;
            }
            if ( (unsigned __int64)v56 < v79 && *(unsigned __int16 *)v54 == *v56 )
            {
              v54 = (__int64 *)((char *)v54 + 2);
              ++v56;
            }
            if ( (unsigned __int64)v56 < v6 && *(unsigned __int8 *)v54 == *(unsigned __int8 *)v56 )
              v56 = (unsigned __int16 *)((char *)v56 + 1);
            v61 = (char *)v56 - v53;
LABEL_97:
            v62 = *(_OWORD **)(a2 + 24);
            if ( (unsigned __int64)v5 <= v22 )
            {
              *v62 = *v5;
            }
            else
            {
              sub_1004DD840(v62, v5, v5);
              v6 = (unsigned __int64)v78;
            }
            v63 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v63 + 4) = 0;
            *(_DWORD *)v63 = 1;
            if ( v61 + 1 >= 0x10000 )
            {
              v64 = (unsigned __int64)(v63 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v64;
            }
            *(_WORD *)(v63 + 6) = v61 + 1;
            *(_QWORD *)(a2 + 8) = v63 + 8;
            v5 = (_OWORD *)((char *)v5 + v61 + 4);
            if ( !(_DWORD)v52 )
            {
              v18 = v52;
              break;
            }
            v51 = v19;
            v18 = v52;
            v13 = v5;
            if ( (unsigned __int64)v5 > v7 )
              goto LABEL_110;
          }
        }
        v13 = v5;
        goto LABEL_110;
      }
      v35 = (char *)v13 - (char *)v5;
      v13 = (_OWORD *)((char *)v13 + ((unsigned __int64)((char *)v13 - (char *)v5) >> 8) + 1);
      v6 = (unsigned __int64)v78;
      *(_DWORD *)(a1 + 300) = v35 > 0x7FF;
LABEL_110:
      if ( (unsigned __int64)v13 >= v7 )
      {
        a3 = v74;
        v12 = v72;
        v11 = v73;
        v17 = v71;
        goto LABEL_112;
      }
    }
    v23 = (char *)v13 + 5;
    v24 = (__int64 *)((char *)v13 - (unsigned int)v19 + 5);
    if ( v21 <= (unsigned __int64)v13 + 5 )
    {
      v26 = (unsigned __int16 *)((char *)v13 + 5);
    }
    else
    {
      if ( *v24 != *(_QWORD *)v23 )
      {
        v31 = __clz(__rbit64(*(_QWORD *)v23 ^ *v24)) >> 3;
LABEL_59:
        v33 = v31 + 4;
        v13 = (_OWORD *)((char *)v13 + 1);
        v34 = 1;
        goto LABEL_60;
      }
      v25 = 0;
      v26 = (unsigned __int16 *)((char *)v13 + 13);
      v24 = (__int64 *)((char *)v13 - (unsigned int)v19 + 13);
      while ( (unsigned __int64)v26 < v21 )
      {
        v28 = *v24++;
        v27 = v28;
        v30 = *(_QWORD *)v26;
        v26 += 4;
        v29 = v30;
        v25 += 8;
        if ( v27 != v30 )
        {
          v31 = v25 + (__clz(__rbit64(v29 ^ v27)) >> 3);
          goto LABEL_59;
        }
      }
    }
    if ( (unsigned __int64)v26 < v80 && *(_DWORD *)v24 == *(_DWORD *)v26 )
    {
      v24 = (__int64 *)((char *)v24 + 4);
      v26 += 2;
    }
    if ( (unsigned __int64)v26 < v79 && *(unsigned __int16 *)v24 == *v26 )
    {
      v24 = (__int64 *)((char *)v24 + 2);
      ++v26;
    }
    if ( (unsigned __int64)v26 < v6 && *(unsigned __int8 *)v24 == *(unsigned __int8 *)v26 )
      v26 = (unsigned __int16 *)((char *)v26 + 1);
    v31 = (char *)v26 - v23;
    goto LABEL_59;
  }
LABEL_112:
  if ( v11 <= v17 )
    v67 = 0;
  else
    v67 = v11;
  if ( v12 <= v17 )
    v68 = 0;
  else
    v68 = v12;
  if ( (_DWORD)v19 )
  {
    v67 = v19;
    v69 = v11 > v17;
  }
  else
  {
    v69 = 0;
  }
  if ( v69 )
    v68 = v11;
  if ( (_DWORD)v18 )
    v68 = v18;
  *a3 = v67;
  a3[1] = v68;
  return v6 - (_QWORD)v5;
}
