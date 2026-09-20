// _wa_sudoku_obfs_encode @ 0x1004bf138
__int64 __fastcall wa_sudoku_obfs_encode(
        _QWORD *a1,
        __int64 a2,
        unsigned __int64 a3,
        __int64 *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        void *a11,
        __int64 a12)
{
  bool v15; // zf
  __int64 v17; // x22
  __int64 v18; // x24
  unsigned __int64 v19; // x9
  unsigned __int64 v20; // x10
  const mach_header_64 *v21; // x11
  unsigned __int64 v22; // x12
  unsigned __int64 v23; // x11
  unsigned __int64 v24; // x8
  unsigned __int64 v25; // x10
  unsigned __int64 v26; // x9
  __int64 v28; // x27
  __int64 v29; // x9
  __int64 *v30; // x22
  __int64 v31; // x8
  __int64 v32; // x9
  unsigned __int64 v33; // x9
  unsigned __int64 v34; // x10
  unsigned __int64 v35; // x10
  char v36; // w25
  __int64 v37; // x8
  __int64 v38; // x9
  __int64 v39; // x8
  unsigned __int64 v40; // x9
  unsigned __int64 v41; // x10
  unsigned __int64 v42; // x11
  __int64 v43; // x22
  __int64 v44; // x25
  unsigned __int64 v45; // x8
  char *v46; // x26
  __int64 v47; // x8
  __int64 v48; // x9
  unsigned __int64 v49; // x9
  unsigned __int64 v50; // x10
  unsigned __int64 v51; // x10
  char v52; // w23
  __int64 v53; // x8
  __int64 v54; // x9
  char v55; // w23
  __int64 v56; // x8
  __int64 v57; // x9
  __int64 v58; // x8
  __int64 v59; // x9
  unsigned __int64 v60; // x9
  unsigned __int64 v61; // x10
  unsigned __int64 v62; // x10
  __int64 v63; // [xsp+0h] [xbp-70h]
  __int64 v64; // [xsp+8h] [xbp-68h]
  void *v65; // [xsp+10h] [xbp-60h] BYREF
  __int64 v66; // [xsp+18h] [xbp-58h] BYREF

  if ( !a1 || !*a1 )
    return 0;
  if ( a2 )
    v15 = 1;
  else
    v15 = a3 == 0;
  v17 = v15 && a4 != 0;
  if ( !a3 || !(_DWORD)v17 )
    return v17;
  if ( !(unsigned int)sub_1004BA52C(a2, a3, a4, &v66, &v65) )
    return 0;
  v64 = *a4;
  v18 = a1[5];
  if ( a3 <= 0x1C71C71C71C71C71LL )
  {
    v19 = 5 * a3 + 1;
    v20 = a1[6];
    v21 = &_mh_execute_header;
    if ( v20 < (unsigned __int64)&_mh_execute_header )
      v21 = (const mach_header_64 *)a1[6];
    v22 = (_QWORD)v21 * (unsigned int)v19;
    v23 = (_QWORD)v21 * HIDWORD(v19) + HIDWORD(v22);
    if ( (_DWORD)v22 )
      ++v23;
    if ( v23 >= v19 )
      v24 = 5 * a3 + 1;
    else
      v24 = v23;
    v25 = v20 - 1;
    v26 = v19 - v24;
    if ( v26 >= 0x1000 )
      v26 = 4096;
    if ( v25 >= 0xFFFFFFFF )
      v26 = 0;
    if ( !(unsigned int)sudoku_buf_ensure(a4, v24 + 4 * a3 + v26) )
    {
      v28 = 0;
      v29 = v66;
      v63 = v66;
      while ( 1 )
      {
        v30 = (__int64 *)(*a1 + 16LL * *(unsigned __int8 *)(v29 + v28));
        if ( !v30[1] )
          break;
        if ( (unsigned int)sub_1004BF5C0(a1) )
        {
          v31 = *a1;
          v32 = *(_QWORD *)(*a1 + 20800LL);
          if ( (int)v32 >= 2 )
          {
            v34 = a1[5] - 0x61C8864680B583EBLL;
            a1[5] = v34;
            v35 = 0x94D049BB133111EBLL
                * ((0xBF58476D1CE4E5B9LL * (v34 ^ (v34 >> 30))) ^ ((0xBF58476D1CE4E5B9LL * (v34 ^ (v34 >> 30))) >> 27));
            v33 = (((unsigned int)(v35 >> 63) ^ HIDWORD(v35)) * (unsigned __int64)(v32 & 0x7FFFFFFF)) >> 32;
          }
          else
          {
            v33 = 0;
          }
          v36 = *(_BYTE *)(v31 + 20539 + v33);
          v37 = *a4;
          if ( *a4 == a4[1] )
          {
            if ( (unsigned int)sudoku_buf_ensure(a4, 1) )
              break;
            v37 = *a4;
          }
          v38 = a4[2];
          *a4 = v37 + 1;
          *(_BYTE *)(v38 + v37) = v36;
        }
        v39 = *v30;
        v40 = a1[5];
        if ( (int)v30[1] >= 2 )
        {
          v40 -= 0x61C8864680B583EBLL;
          v42 = 0x94D049BB133111EBLL
              * ((0xBF58476D1CE4E5B9LL * (v40 ^ (v40 >> 30))) ^ ((0xBF58476D1CE4E5B9LL * (v40 ^ (v40 >> 30))) >> 27));
          v41 = (((unsigned int)(v42 >> 63) ^ HIDWORD(v42)) * (v30[1] & 0x7FFFFFFFuLL)) >> 32;
        }
        else
        {
          v41 = 0;
        }
        v43 = 0;
        v44 = v39 + 4 * v41;
        a1[5] = v40 - 0x61C8864680B583EBLL;
        v45 = 0xBF58476D1CE4E5B9LL * ((v40 - 0x61C8864680B583EBLL) ^ ((v40 - 0x61C8864680B583EBLL) >> 30));
        v46 = (char *)&unk_1006723B4
            + (((3
               * (((0x94D049BB133111EBLL * (v45 ^ (v45 >> 27))) >> 63)
                ^ ((0x94D049BB133111EBLL * (v45 ^ (v45 >> 27))) >> 32))) >> 27)
             & 0x7C);
        do
        {
          if ( (unsigned int)sub_1004BF5C0(a1) )
          {
            v47 = *a1;
            v48 = *(_QWORD *)(*a1 + 20800LL);
            if ( (int)v48 >= 2 )
            {
              v50 = a1[5] - 0x61C8864680B583EBLL;
              a1[5] = v50;
              v51 = 0x94D049BB133111EBLL
                  * ((0xBF58476D1CE4E5B9LL * (v50 ^ (v50 >> 30))) ^ ((0xBF58476D1CE4E5B9LL * (v50 ^ (v50 >> 30))) >> 27));
              v49 = (((unsigned int)(v51 >> 63) ^ HIDWORD(v51)) * (unsigned __int64)(v48 & 0x7FFFFFFF)) >> 32;
            }
            else
            {
              v49 = 0;
            }
            v52 = *(_BYTE *)(v47 + 20539 + v49);
            v53 = *a4;
            if ( *a4 == a4[1] )
            {
              if ( (unsigned int)sudoku_buf_ensure(a4, 1) )
                goto LABEL_28;
              v53 = *a4;
            }
            v54 = a4[2];
            *a4 = v53 + 1;
            *(_BYTE *)(v54 + v53) = v52;
          }
          v55 = *(_BYTE *)(v44 + (unsigned __int8)v46[v43]);
          v56 = *a4;
          if ( *a4 == a4[1] )
          {
            if ( (unsigned int)sudoku_buf_ensure(a4, 1) )
              goto LABEL_28;
            v56 = *a4;
          }
          v57 = a4[2];
          *a4 = v56 + 1;
          *(_BYTE *)(v57 + v56) = v55;
          ++v43;
        }
        while ( v43 != 4 );
        ++v28;
        v29 = v63;
        if ( v28 == a3 )
        {
          if ( !(unsigned int)sub_1004BF5C0(a1)
            || ((v58 = *a1 + 20539LL, v59 = *(_QWORD *)(*a1 + 20800LL), (int)v59 >= 2)
              ? (v61 = a1[5] - 0x61C8864680B583EBLL,
                 a1[5] = v61,
                 v62 = 0x94D049BB133111EBLL
                     * ((0xBF58476D1CE4E5B9LL * (v61 ^ (v61 >> 30)))
                      ^ ((0xBF58476D1CE4E5B9LL * (v61 ^ (v61 >> 30))) >> 27)),
                 v60 = (((unsigned int)(v62 >> 63) ^ HIDWORD(v62)) * (unsigned __int64)(v59 & 0x7FFFFFFF)) >> 32)
              : (v60 = 0),
                (unsigned int)sub_1004BF630(a4, *(unsigned __int8 *)(v58 + v60))) )
          {
            v17 = 1;
            goto LABEL_29;
          }
          break;
        }
      }
    }
  }
LABEL_28:
  v17 = 0;
  *a4 = v64;
  a1[5] = v18;
LABEL_29:
  free(v65);
  return v17;
}
