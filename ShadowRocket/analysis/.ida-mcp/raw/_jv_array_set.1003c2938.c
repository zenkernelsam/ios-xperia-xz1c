// _jv_array_set @ 0x1003c2938
__int64 __fastcall jv_array_set(__int64 a1, __int64 a2, unsigned int a3, __int64 a4, _QWORD *a5)
{
  unsigned int v7; // w21
  const char *v10; // x0
  __int64 v11; // x1
  signed int v12; // w9
  signed int v13; // w12
  int v14; // w10
  __int64 v15; // x25
  __int64 v16; // x0
  __int64 v17; // x24
  __int64 v18; // x8
  _OWORD *v19; // x9
  __int128 *v20; // x10
  __int64 v21; // x11
  __int128 v22; // q0
  __int64 v23; // x19
  __int64 v24; // x1
  __int64 v25; // x20
  __int64 v26; // x24
  __int64 v28; // x9
  _OWORD *v29; // x8
  __int64 v30; // x26
  __int64 v31; // x27
  __int64 v32; // x23
  int v33; // w11
  _OWORD *v34; // x12
  __int64 v35; // x21

  if ( (a1 & 0xF) != 6 )
    sub_10052386C();
  v7 = a3;
  if ( (a3 & 0x80000000) != 0 )
  {
    v7 = HIDWORD(a1) + a3;
    if ( (int)(HIDWORD(a1) + a3) < 0 )
    {
      jv_free(a1, (_QWORD *)a2);
      jv_free(a4, a5);
      v10 = "Out of bounds negative array index";
      v11 = 34;
      goto LABEL_21;
    }
  }
  if ( v7 > (WORD1(a1) ^ 0x1FFFFFFFu) )
  {
    jv_free(a1, (_QWORD *)a2);
    jv_free(a4, a5);
    v10 = "Array index too large";
    v11 = 21;
LABEL_21:
    v23 = jv_string_sized(v10, v11);
    v25 = v24;
    v26 = jv_mem_alloc(24);
    *(_DWORD *)v26 = 1;
    *(_QWORD *)(v26 + 8) = v23;
    *(_QWORD *)(v26 + 16) = v25;
    return 128;
  }
  v12 = v7 + WORD1(a1);
  if ( v12 >= *(_DWORD *)(a2 + 8) )
    goto LABEL_11;
  if ( *(int *)a2 <= 0 )
    sub_100523894();
  if ( *(_DWORD *)a2 == 1 )
  {
    v13 = *(_DWORD *)(a2 + 4);
    if ( v13 <= v12 )
    {
      v14 = v12 + 1;
      v33 = v7 + WORD1(a1) - v13 + 1;
      v34 = (_OWORD *)(a2 + 16LL * v13 + 16);
      do
      {
        *v34++ = JV_NULL;
        --v33;
      }
      while ( v33 );
      v13 = *(_DWORD *)(a2 + 4);
    }
    else
    {
      v14 = v12 + 1;
    }
    if ( v14 <= v13 )
      v14 = v13;
    *(_DWORD *)(a2 + 4) = v14;
    if ( (int)(v7 + 1) > SHIDWORD(a1) )
      v15 = v7 + 1;
    else
      v15 = HIDWORD(a1);
    v30 = (unsigned int)a1 & 0xFFFF0000;
    v31 = (unsigned __int16)a1 & 0xFF00;
    v32 = (unsigned __int8)a1 & 0xF6;
    v17 = a2;
    v7 += WORD1(a1);
  }
  else
  {
LABEL_11:
    if ( (int)(v7 + 1) > SHIDWORD(a1) )
      v15 = v7 + 1;
    else
      v15 = HIDWORD(a1);
    v16 = jv_mem_alloc(16LL * ((unsigned int)v15 + ((unsigned int)v15 >> 1)) + 16);
    v17 = v16;
    *(_QWORD *)v16 = 1;
    *(_DWORD *)(v16 + 8) = v15 + ((unsigned int)v15 >> 1);
    v18 = a1 >> 32;
    if ( a1 >> 32 < 1 )
    {
      v18 = 0;
    }
    else
    {
      v19 = (_OWORD *)(v16 + 16);
      v20 = (__int128 *)(a2 + 16LL * WORD1(a1) + 16);
      v21 = a1 >> 32;
      do
      {
        v22 = *v20;
        if ( (*(_QWORD *)v20 & 0x80) != 0 )
          ++**((_DWORD **)&v22 + 1);
        *v19++ = v22;
        ++v20;
        --v21;
      }
      while ( v21 );
    }
    if ( (unsigned int)v15 > (unsigned int)v18 )
    {
      v28 = v15 - v18;
      v29 = (_OWORD *)(v16 + 16 * v18 + 16);
      do
      {
        *v29++ = JV_NULL;
        --v28;
      }
      while ( v28 );
    }
    *(_DWORD *)(v16 + 4) = v15;
    sub_1003C4DAC(a1, (void *)a2);
    v30 = 0;
    v31 = 0;
    v32 = 134;
  }
  v35 = v17 + 16LL * v7;
  jv_free(*(_QWORD *)(v35 + 16), *(_QWORD **)(v35 + 24));
  *(_QWORD *)(v35 + 16) = a4;
  *(_QWORD *)(v35 + 24) = a5;
  return v30 | (v15 << 32) | v31 | v32;
}
