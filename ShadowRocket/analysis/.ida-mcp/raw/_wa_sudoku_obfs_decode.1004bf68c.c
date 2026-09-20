// _wa_sudoku_obfs_decode @ 0x1004bf68c
__int64 __fastcall wa_sudoku_obfs_decode(
        __int64 result,
        __int64 a2,
        __int64 a3,
        __int64 *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        int a10,
        __int16 a11,
        char a12,
        char a13,
        void *a14,
        unsigned __int8 *a15)
{
  __int64 v15; // x20
  __int64 v16; // x21
  bool v17; // zf
  unsigned __int64 v19; // x25
  __int64 v20; // x24
  int v21; // w23
  __int64 v22; // x22
  __int64 v23; // x28
  unsigned __int8 *v24; // x8
  __int64 v25; // x10
  unsigned __int64 v26; // x9
  unsigned int v27; // t1
  rsize_t v28; // x23
  unsigned __int8 *v29; // x26
  char v30; // w8
  unsigned int v31; // t1
  __int64 v32; // x9
  unsigned int v33; // w8
  unsigned int v34; // w9
  unsigned int v35; // w10
  unsigned int v36; // w11
  unsigned int v37; // w12
  unsigned int v38; // w9
  unsigned int v39; // w11
  unsigned int v40; // w12
  unsigned int v41; // w10
  __int64 v42; // x8
  int v43; // [xsp+8h] [xbp-68h]
  char v44; // [xsp+Fh] [xbp-61h] BYREF
  void *v45; // [xsp+10h] [xbp-60h] BYREF
  unsigned __int8 *v46; // [xsp+18h] [xbp-58h] BYREF

  if ( result )
  {
    v15 = result;
    if ( !*(_QWORD *)result )
      return 0;
    v16 = a3;
    result = 0;
    if ( a3 )
      v17 = a2 == 0;
    else
      v17 = 0;
    if ( !v17 )
    {
      if ( a4 )
      {
        result = sub_1004BA52C(a2, a3, a4, &v46, &v45);
        if ( (_DWORD)result )
        {
          v19 = *(_QWORD *)(v15 + 16);
          if ( __CFADD__(v19, v16) )
            goto LABEL_49;
          v20 = *a4;
          if ( v16 )
          {
            v21 = *(_DWORD *)(v15 + 12);
            v22 = *(_QWORD *)v15;
            v23 = *(_QWORD *)v15 + 20873LL;
            v24 = v46;
            v25 = v16;
            v26 = *(_QWORD *)(v15 + 16);
            do
            {
              v27 = *v24++;
              if ( *(_BYTE *)(v23 + v27) )
                ++v26;
              --v25;
            }
            while ( v25 );
            if ( !(unsigned int)sudoku_buf_ensure(a4, v26 >> 2) )
            {
              v43 = v21;
              v28 = 0;
              v29 = v46;
              while ( 1 )
              {
                v31 = *v29++;
                v30 = v31;
                if ( *(_BYTE *)(v23 + v31) )
                {
                  v32 = *(_QWORD *)(v15 + 16);
                  *(_QWORD *)(v15 + 16) = v32 + 1;
                  *(_BYTE *)(v15 + 12 + v32) = v30;
                  if ( *(_QWORD *)(v15 + 16) == 4 )
                  {
                    v33 = *(unsigned __int8 *)(v15 + 12);
                    v34 = *(unsigned __int8 *)(v15 + 13);
                    v35 = *(unsigned __int8 *)(v15 + 14);
                    v36 = *(unsigned __int8 *)(v15 + 15);
                    if ( v33 >= v34 )
                      v37 = *(unsigned __int8 *)(v15 + 13);
                    else
                      v37 = *(unsigned __int8 *)(v15 + 12);
                    if ( v33 <= v34 )
                      v33 = *(unsigned __int8 *)(v15 + 13);
                    if ( v35 >= v36 )
                      v38 = *(unsigned __int8 *)(v15 + 15);
                    else
                      v38 = *(unsigned __int8 *)(v15 + 14);
                    if ( v35 <= v36 )
                      v35 = *(unsigned __int8 *)(v15 + 15);
                    if ( v37 >= v38 )
                      v39 = v38;
                    else
                      v39 = v37;
                    if ( v37 > v38 )
                      v38 = v37;
                    if ( v33 >= v35 )
                      v40 = v35;
                    else
                      v40 = v33;
                    if ( v33 <= v35 )
                      v33 = v35;
                    if ( v40 >= v38 )
                      v41 = v38;
                    else
                      v41 = v40;
                    if ( v40 > v38 )
                      v38 = v40;
                    *(_QWORD *)(v15 + 16) = 0;
                    if ( !(unsigned int)sub_1004BF898(v22, (v39 << 24) | (v41 << 16) | (v38 << 8) | v33, &v44) )
                    {
                      if ( v28 )
                      {
                        v42 = a4[2];
                        if ( v42 )
                          sodium_memzero(v42 + v20, v28);
                      }
                      *a4 = v20;
                      *(_DWORD *)(v15 + 12) = v43;
                      *(_QWORD *)(v15 + 16) = v19;
                      break;
                    }
                    *(_BYTE *)(a4[2] + v20 + v28++) = v44;
                  }
                }
                if ( !--v16 )
                  goto LABEL_53;
              }
            }
LABEL_49:
            free(v45);
            return 0;
          }
          if ( (unsigned int)sudoku_buf_ensure(a4, v19 >> 2) )
            goto LABEL_49;
          v28 = 0;
LABEL_53:
          *a4 = v28 + v20;
          free(v45);
          return 1;
        }
      }
    }
  }
  return result;
}
