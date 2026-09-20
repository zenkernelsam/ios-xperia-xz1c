// _HUF_readDTableX2_wksp @ 0x1004d45f0
unsigned __int64 __fastcall HUF_readDTableX2_wksp(
        _DWORD *a1,
        char *a2,
        unsigned __int64 a3,
        _OWORD *a4,
        unsigned __int64 a5)
{
  __int64 v5; // x29
  __int64 v6; // x30
  unsigned __int64 result; // x0
  int v10; // w24
  unsigned int v11; // w17
  _DWORD *v12; // x10
  _BOOL4 v14; // w11
  int v15; // w8
  unsigned int v16; // w9
  int v17; // w12
  __int64 v18; // x22
  __int64 v19; // x0
  int v20; // w13
  _DWORD *v21; // x11
  __int64 v22; // x12
  int v23; // w14
  __int64 v24; // x11
  __int64 v25; // x12
  __int64 v26; // x14
  __int64 v27; // x15
  int v28; // w10
  int v29; // w11
  __int64 v30; // x12
  _OWORD *v31; // x13
  int v32; // w9
  unsigned int v33; // w8
  __int64 v34; // x11
  __int64 v35; // x13
  _DWORD *v36; // x14
  _OWORD *v37; // x21
  __int64 v38; // x9
  __int64 v39; // x8
  __int64 v40; // x20
  __int64 v41; // x14
  __int64 v42; // x3
  char v43; // w10
  __int64 v44; // x25
  int v45; // w12
  int v46; // w27
  __int64 v47; // x23
  unsigned __int64 *v48; // x28
  unsigned __int64 v49; // x8
  unsigned __int64 *v50; // x9
  unsigned __int64 v51; // x9
  unsigned __int64 v52; // x10
  unsigned __int64 *v53; // x11
  __int64 v54; // x26
  __int64 v55; // x24
  char *v56; // x19
  unsigned __int64 v57; // [xsp+10h] [xbp-120h]
  int v58; // [xsp+1Ch] [xbp-114h]
  _BYTE *v59; // [xsp+20h] [xbp-110h]
  int v60; // [xsp+2Ch] [xbp-104h]
  _OWORD *v61; // [xsp+30h] [xbp-100h]
  _DWORD *v62; // [xsp+38h] [xbp-F8h]
  unsigned int v63; // [xsp+44h] [xbp-ECh]
  char *v64; // [xsp+48h] [xbp-E8h]
  unsigned int v65; // [xsp+54h] [xbp-DCh]
  __int64 v66; // [xsp+58h] [xbp-D8h]
  char *v67; // [xsp+60h] [xbp-D0h]
  __int64 v68; // [xsp+68h] [xbp-C8h]
  int v69; // [xsp+70h] [xbp-C0h]
  unsigned int v70; // [xsp+74h] [xbp-BCh]
  int v71; // [xsp+78h] [xbp-B8h]
  int v72; // [xsp+7Ch] [xbp-B4h]
  __int64 v73; // [xsp+80h] [xbp-B0h]
  unsigned int v74; // [xsp+8Ch] [xbp-A4h]
  char *v75; // [xsp+90h] [xbp-A0h]
  int v76; // [xsp+9Ch] [xbp-94h]
  int v77; // [xsp+A0h] [xbp-90h]
  int v78; // [xsp+A4h] [xbp-8Ch]
  int v79; // [xsp+A8h] [xbp-88h]
  _DWORD *v80; // [xsp+B0h] [xbp-80h]
  __int64 v81; // [xsp+B8h] [xbp-78h]
  unsigned int v82; // [xsp+C0h] [xbp-70h] BYREF
  unsigned int v83[3]; // [xsp+C4h] [xbp-6Ch] BYREF
  __int64 v84; // [xsp+120h] [xbp-10h]
  __int64 v85; // [xsp+128h] [xbp-8h]

  if ( a5 < 0x84C )
    return -1;
  v84 = v5;
  v85 = v6;
  v10 = *a1;
  v80 = a1 + 1;
  a4[44] = 0u;
  a4[45] = 0u;
  a4[42] = 0u;
  a4[43] = 0u;
  a4[40] = 0u;
  a4[41] = 0u;
  a4[39] = 0u;
  if ( (unsigned __int8)v10 > 0xCu )
    return -44;
  result = HUF_readStats_wksp(
             (__int64)(a4 + 62),
             0x100u,
             (__int64)(a4 + 39),
             &v82,
             v83,
             a2,
             a3,
             (__int64)(a4 + 78),
             876);
  if ( result <= 0xFFFFFFFFFFFFFF88LL )
  {
    v11 = v83[0];
    if ( v83[0] > (unsigned __int8)v10 )
      return -44;
    v57 = result;
    v64 = (char *)a4 + 676;
    v12 = (_DWORD *)a4 + 170;
    v14 = v83[0] < 0xC && (unsigned __int8)v10 == 12;
    v65 = v83[0] + 1;
    v15 = -1;
    v16 = v83[0];
    do
    {
      v17 = *((_DWORD *)a4 + v16-- + 156);
      ++v15;
    }
    while ( !v17 );
    if ( v14 )
      v18 = 11;
    else
      v18 = (unsigned __int8)v10;
    v19 = v16 + 2;
    if ( v16 >= 0xFFFFFFFE )
    {
      v23 = 0;
    }
    else
    {
      v20 = 0;
      v21 = (_DWORD *)a4 + 157;
      v22 = v19 - 1;
      do
      {
        v23 = *v21 + v20;
        v21[14] = v20;
        ++v21;
        v20 = v23;
        --v22;
      }
      while ( v22 );
    }
    *v12 = v23;
    v12[(unsigned int)v19] = v23;
    v24 = v82;
    if ( v82 )
    {
      v25 = 0;
      do
      {
        v26 = *((unsigned __int8 *)a4 + v25 + 992);
        v27 = (unsigned int)v12[v26];
        v12[v26] = v27 + 1;
        *((_BYTE *)a4 + v27 + 736) = v25++;
      }
      while ( v24 != v25 );
    }
    *v12 = 0;
    if ( (unsigned int)v19 >= 2 )
    {
      v28 = 0;
      v29 = v18 - v11;
      v30 = v19 - 1;
      v31 = a4;
      do
      {
        *((_DWORD *)v31 + 1) = v28;
        v31 = (_OWORD *)((char *)v31 + 4);
        v28 += *((_DWORD *)v31 + 156) << v29++;
        --v30;
      }
      while ( v30 );
    }
    v76 = v16 + 1;
    v32 = v18 - v15;
    v63 = v15 + 1;
    if ( v15 + 1 < (unsigned int)(v18 - v15) )
    {
      v33 = v15 + 1;
      v34 = 13LL * v33;
      do
      {
        if ( (unsigned int)v19 >= 2 )
        {
          v35 = v19 - 1;
          v36 = (_DWORD *)a4 + 1;
          do
          {
            v36[v34] = *v36 >> v33;
            ++v36;
            --v35;
          }
          while ( v35 );
        }
        ++v33;
        v34 += 13;
      }
      while ( v32 != v33 );
    }
    v58 = v10;
    v61 = a4;
    v59 = a1;
    if ( v76 >= 1 )
    {
      v37 = a4 + 46;
      v60 = v65 - v18;
      v62 = a1 + 5;
      v71 = (2 * v11) | 1;
      LODWORD(v38) = v71 - v18;
      v39 = 1;
      v66 = v19;
      while ( 1 )
      {
        v69 = v38 - 1;
        v70 = v11;
        v38 = (int)v38 <= 1 ? 1LL : (unsigned int)v38;
        v40 = *(int *)&v64[4 * v39];
        v68 = v39 + 1;
        v41 = *(int *)&v64[4 * v39 + 4];
        v42 = v65 - (unsigned int)v39;
        if ( (int)v18 - (int)v42 >= v63 )
          break;
        sub_1004D88D0(&v80[*((unsigned int *)v61 + v39)], (char *)v37 + v40, (char *)v37 + v41, v42, v18, 0, 1);
LABEL_60:
        v11 = v70 - 1;
        --v71;
        v39 = v68;
        LODWORD(v38) = v69;
        if ( v68 == v66 )
          goto LABEL_61;
      }
      if ( (_DWORD)v40 == (_DWORD)v41 )
        goto LABEL_60;
      v44 = 52LL * v11;
      v75 = (char *)v61 + 4 * (unsigned int)v38;
      v74 = v71 - v38;
      v73 = v66 - v38;
      v43 = v18 - (v65 - v39);
      v45 = 1 << v43;
      LODWORD(v38) = v42 + v60;
      v77 = v42 + v60;
      if ( (int)v42 + v60 <= 1 )
        v38 = 1;
      else
        v38 = (unsigned int)v38;
      v81 = v38;
      v46 = *((_DWORD *)v61 + v39);
      v67 = (char *)v61 + 52 * (unsigned int)v42;
      v72 = ((_DWORD)v42 << 16) + 0x1000000;
      v79 = *(_DWORD *)&v64[4 * v39 + 4];
      v78 = 1 << v43;
      while ( 1 )
      {
        v47 = *((unsigned __int8 *)v37 + v40);
        v48 = (unsigned __int64 *)&v80[v46];
        if ( v77 >= 2 )
        {
          v49 = v72 | (unsigned int)v47 | ((unsigned __int64)(v72 | (unsigned int)v47) << 32);
          if ( v45 == 2 )
          {
            v50 = (unsigned __int64 *)&v80[v46];
          }
          else
          {
            if ( v45 != 4 )
            {
              v51 = *(unsigned int *)&v67[4 * v81];
              if ( (int)v51 >= 1 )
              {
                v52 = 0;
                v53 = (unsigned __int64 *)&v62[v46];
                do
                {
                  *(v53 - 2) = v49;
                  *(v53 - 1) = v49;
                  *v53 = v49;
                  v53[1] = v49;
                  v53 += 4;
                  v52 += 8LL;
                }
                while ( v52 < v51 );
              }
              goto LABEL_56;
            }
            *v48 = v49;
            v50 = v48 + 1;
          }
          *v50 = v49;
        }
LABEL_56:
        if ( (int)v81 <= v76 )
        {
          v54 = v73;
          v55 = v74;
          v56 = v75;
          do
          {
            sub_1004D88D0(
              (char *)v48 + 4 * *(unsigned int *)&v56[v44],
              (char *)v37 + *((int *)v56 + 169),
              (char *)v37 + *((int *)v56 + 170),
              v55,
              v18,
              v47,
              2);
            v56 += 4;
            v55 = (unsigned int)(v55 - 1);
            --v54;
          }
          while ( v54 );
        }
        v45 = v78;
        v46 += v78;
        if ( v79 == (_DWORD)++v40 )
          goto LABEL_60;
      }
    }
LABEL_61:
    *v59 = v58;
    v59[1] = 1;
    v59[2] = v18;
    v59[3] = HIBYTE(v58);
    return v57;
  }
  return result;
}
