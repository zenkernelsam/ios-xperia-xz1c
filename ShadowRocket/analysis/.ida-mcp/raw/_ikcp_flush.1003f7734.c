// _ikcp_flush @ 0x1003f7734
_DWORD *__fastcall ikcp_flush(_DWORD *result)
{
  _DWORD *v1; // x19
  int v2; // w23
  _DWORD *v3; // x20
  unsigned int v4; // w8
  unsigned int v5; // w9
  bool v6; // cf
  unsigned int v7; // w8
  _DWORD *v8; // x21
  __int64 v9; // x8
  __int64 v10; // x22
  __int64 v11; // x24
  int v12; // w8
  unsigned int v13; // w24
  int v14; // w12
  int v15; // w8
  _QWORD *v16; // x9
  unsigned int v17; // w11
  _QWORD *v18; // x14
  _QWORD *v19; // x15
  __int64 v20; // x16
  _QWORD *v21; // x15
  int v22; // w12
  int v23; // w8
  int v24; // w8
  unsigned int v25; // w9
  int v26; // w8
  unsigned int v27; // w9
  _DWORD *v28; // x22
  int v29; // w25
  unsigned int *v30; // x28
  int v31; // w24
  unsigned int v32; // w27
  int v33; // w8
  int v34; // w9
  _DWORD *v35; // x8
  unsigned int v36; // w8
  unsigned int v37; // w9
  int v38; // w8
  unsigned int v39; // w8
  int v40; // w9
  size_t v42; // x2
  bool v43; // w23
  bool v44; // w22
  unsigned int v45; // w8
  int v46; // w8
  unsigned int v47; // w8
  int v48; // w8
  unsigned int v49; // [xsp+Ch] [xbp-A4h]
  int v50; // [xsp+10h] [xbp-A0h]
  unsigned int v51; // [xsp+14h] [xbp-9Ch]
  _BYTE v52[16]; // [xsp+18h] [xbp-98h] BYREF
  int v53; // [xsp+28h] [xbp-88h]
  __int64 v54; // [xsp+2Ch] [xbp-84h]
  unsigned int v55; // [xsp+34h] [xbp-7Ch]
  int32x2_t v56; // [xsp+38h] [xbp-78h]
  int v57; // [xsp+40h] [xbp-70h]
  int v58; // [xsp+44h] [xbp-6Ch]

  if ( result[28] )
  {
    v1 = result;
    v2 = result[19];
    v3 = (_DWORD *)*((_QWORD *)result + 28);
    v53 = *result;
    v54 = 82;
    v4 = result[25];
    v5 = result[15];
    v6 = v5 >= v4;
    v7 = v5 - v4;
    if ( !v6 )
      v7 = 0;
    v57 = result[6];
    v58 = 0;
    v56 = 0;
    v55 = v7;
    v8 = v3;
    v9 = (unsigned int)result[52];
    if ( (int)v9 >= 1 )
    {
      v10 = 0;
      v11 = 8 * v9;
      v8 = v3;
      do
      {
        if ( (int)v8 - (int)v3 + 24 > v1[1] )
        {
          sub_1003F7C30((int)v1);
          v8 = v3;
        }
        v56 = vrev64_s32(*(int32x2_t *)(*((_QWORD *)v1 + 25) + v10));
        result = (_DWORD *)sub_1003F7CD0(v8, v52);
        v8 = result;
        v10 += 8;
      }
      while ( v11 != v10 );
    }
    v1[52] = 0;
    if ( v1[16] )
    {
      v1[29] = 0;
      v1[30] = 0;
    }
    else
    {
      v25 = v1[30];
      if ( v25 )
      {
        v26 = v1[19];
        if ( v26 - v1[29] >= 0 )
        {
          if ( v25 <= 0x1B58 )
            v25 = 7000;
          v27 = v25 + (v25 >> 1);
          if ( v27 >= 0x1D4C0 )
            v27 = 120000;
          v1[29] = v27 + v26;
          v1[30] = v27;
          v1[18] |= 1u;
        }
      }
      else
      {
        v1[29] = v1[19] + 7000;
        v1[30] = 7000;
      }
    }
    v12 = v1[18];
    if ( (v12 & 1) != 0 )
    {
      LODWORD(v54) = 83;
      if ( (int)v8 - (int)v3 + 24 > v1[1] )
      {
        sub_1003F7C30((int)v1);
        v8 = v3;
      }
      result = (_DWORD *)sub_1003F7CD0(v8, v52);
      v8 = result;
      v12 = v1[18];
    }
    if ( (v12 & 2) != 0 )
    {
      LODWORD(v54) = 84;
      if ( (int)v8 - (int)v3 + 24 > v1[1] )
      {
        sub_1003F7C30((int)v1);
        v8 = v3;
      }
      result = (_DWORD *)sub_1003F7CD0(v8, v52);
      v8 = result;
    }
    v1[18] = 0;
    if ( v1[14] >= v1[16] )
      v13 = v1[16];
    else
      v13 = v1[14];
    if ( !v1[60] && v1[17] < v13 )
      v13 = v1[17];
    v14 = v1[5];
    v15 = v14 - v1[4] - v13;
    if ( v15 < 0 )
    {
      v16 = v1 + 34;
      v17 = v55;
      do
      {
        v18 = (_QWORD *)*v16;
        if ( v16 == (_QWORD *)*v16 )
          break;
        v20 = *v18;
        v19 = (_QWORD *)v18[1];
        *(_QWORD *)(v20 + 8) = v19;
        *v19 = v20;
        *v18 = 0;
        v18[1] = 0;
        v21 = (_QWORD *)*((_QWORD *)v1 + 22);
        *v18 = v1 + 42;
        v18[1] = v21;
        *v21 = v18;
        *((_QWORD *)v1 + 22) = v18;
        --v1[26];
        ++v1[24];
        *((_DWORD *)v18 + 4) = *v1;
        *((_DWORD *)v18 + 5) = 81;
        *((_DWORD *)v18 + 7) = v17;
        *((_DWORD *)v18 + 8) = v2;
        LODWORD(v21) = v14 + 1;
        v1[5] = v14 + 1;
        LODWORD(v20) = v1[6];
        *((_DWORD *)v18 + 9) = v14;
        *((_DWORD *)v18 + 10) = v20;
        v22 = v1[12];
        *((_DWORD *)v18 + 12) = v2;
        *((_DWORD *)v18 + 13) = v22;
        v14 = (int)v21;
        v18[7] = 0;
        ++v15;
      }
      while ( v15 < 0 );
    }
    v23 = v1[58];
    if ( v23 <= 0 )
      v23 = -1;
    v51 = v23;
    if ( v1[27] )
      v24 = 0;
    else
      v24 = (int)v1[12] >> 3;
    v28 = (_DWORD *)*((_QWORD *)v1 + 21);
    if ( v28 != v1 + 42 )
    {
      v49 = v13;
      v50 = 0;
      v29 = 0;
      v30 = v1 + 12;
      v31 = v24 + v2;
      v32 = v55;
      while ( 1 )
      {
        v33 = v28[15];
        if ( !v33 )
        {
          v28[15] = 1;
          v39 = *v30;
          v28[12] = v31 + *v30;
          v28[13] = v39;
LABEL_61:
          v28[7] = v32;
          v28[8] = v2;
          v28[10] = v1[6];
          if ( (int)v8 - (int)v3 + v28[11] + 24 > v1[1] )
          {
            sub_1003F7C30((int)v1);
            v8 = v3;
          }
          result = (_DWORD *)sub_1003F7CD0(v8, v28);
          v8 = result;
          v42 = (unsigned int)v28[11];
          if ( (_DWORD)v42 )
          {
            result = memcpy(result, v28 + 16, v42);
            v8 = (_DWORD *)((char *)v8 + (unsigned int)v28[11]);
          }
          if ( v28[15] >= v1[31] )
            v1[3] = -1;
          goto LABEL_67;
        }
        if ( v2 - v28[12] >= 0 )
          break;
        if ( v28[14] >= v51 )
        {
          v40 = v1[59];
          if ( v33 <= v40 || v40 <= 0 )
          {
            v28[14] = 0;
            v28[15] = v33 + 1;
            v28[12] = v28[13] + v2;
            ++v50;
            goto LABEL_61;
          }
        }
LABEL_67:
        v28 = *(_DWORD **)v28;
        if ( v28 == v1 + 42 )
        {
          v13 = v49;
          v43 = v50 == 0;
          v44 = v29 == 0;
          goto LABEL_70;
        }
      }
      v28[15] = v33 + 1;
      ++v1[22];
      v34 = v1[27];
      if ( v34 == 1 )
      {
        v35 = v28 + 13;
      }
      else
      {
        v35 = v1 + 12;
        if ( !v34 )
        {
          v36 = v28[13];
          v37 = *v30;
          if ( v36 > *v30 )
            v37 = v28[13];
          v38 = v37 + v36;
          goto LABEL_60;
        }
      }
      v38 = v28[13] + *v35 / 2;
LABEL_60:
      v28[13] = v38;
      v28[12] = v38 + v2;
      v29 = 1;
      goto LABEL_61;
    }
    v43 = 1;
    v44 = 1;
LABEL_70:
    if ( (int)v8 - (int)v3 >= 1 )
      result = (_DWORD *)sub_1003F7C30((int)v1);
    if ( !v43 )
    {
      v45 = v1[5] - v1[4];
      if ( v45 >= 4 )
        v46 = v45 >> 1;
      else
        v46 = 2;
      v1[9] = v46;
      v47 = v46 + v51;
      v1[17] = v47;
      v1[32] = v47 * v1[2];
    }
    if ( v44 )
    {
      if ( v1[17] )
        return result;
    }
    else
    {
      v48 = v13 >> 1;
      if ( v13 < 4 )
        v48 = 2;
      v1[9] = v48;
    }
    v1[17] = 1;
    v1[32] = v1[2];
  }
  return result;
}
