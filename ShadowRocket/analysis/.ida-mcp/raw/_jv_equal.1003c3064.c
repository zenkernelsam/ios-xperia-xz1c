// _jv_equal @ 0x1003c3064
__int64 __fastcall jv_equal(__int64 a1, _QWORD *a2, unsigned __int64 a3, _QWORD *a4)
{
  int v8; // w8
  __int64 v9; // x23
  __int64 v10; // x0
  int v11; // w23
  __int64 v12; // x24
  int v13; // w27
  __int64 v14; // x0
  __int64 v15; // x25
  __int64 v16; // x0
  __int64 v17; // x8
  __int64 v18; // x0
  bool v19; // zf
  unsigned __int64 v20; // x26
  bool v21; // zf
  bool v22; // w27
  __int64 v23; // x23
  __int64 v24; // x0
  __int64 v25; // x25
  __int64 v26; // x0

  v8 = a1 & 0xF;
  if ( v8 != (a3 & 0xF) )
    goto LABEL_43;
  if ( ((unsigned int)a1 & (unsigned int)a3 & 0x80) != 0
    && !((a3 ^ a1) >> 32)
    && (((unsigned __int8)a3 ^ (unsigned __int8)a1) & 0x7F) == 0
    && a2 == a4 )
  {
    v9 = 1;
    goto LABEL_51;
  }
  v9 = 1;
  if ( ((unsigned __int8)a1 & 0xFu) <= 5 )
  {
    if ( v8 != 4 )
    {
      if ( v8 == 5 )
        v9 = sub_1003C4F20(a1, a2, a3, a4);
      goto LABEL_51;
    }
    v19 = (unsigned int)jvp_number_cmp(a1, (__int64)a2, a3, (__int64)a4) == 0;
LABEL_48:
    v9 = v19;
    goto LABEL_51;
  }
  if ( v8 != 6 )
  {
    if ( v8 != 7 )
      goto LABEL_51;
    v10 = sub_1003C4908(a3, a4);
    if ( (a1 & 0xF) != 7 )
      sub_100523958(v10);
    v11 = v10;
    if ( SHIDWORD(a1) >= 1 )
    {
      v12 = 0;
      v13 = 0;
      while ( 1 )
      {
        v14 = sub_1003C4D5C(a1, a2, v12);
        if ( (*(_QWORD *)(v14 + 8) & 0xFLL) != 1 )
        {
          v15 = v14;
          v16 = sub_1003C4418(a3, a4);
          if ( !v16 )
            goto LABEL_45;
          v17 = v16;
          v18 = *(_QWORD *)(v15 + 24);
          if ( (v18 & 0x80) != 0 )
            ++**(_DWORD **)(v15 + 32);
          if ( (*(_QWORD *)v17 & 0x80) != 0 )
            ++**(_DWORD **)(v17 + 8);
          if ( !(unsigned int)jv_equal(v18) )
            goto LABEL_45;
          ++v13;
        }
        v12 = (unsigned int)(v12 + 1);
        if ( (HIDWORD(a1) & ~(unsigned int)(a1 >> 63)) == (_DWORD)v12 )
          goto LABEL_45;
      }
    }
    v13 = 0;
    LODWORD(v12) = 0;
LABEL_45:
    v19 = (int)v12 >= SHIDWORD(a1) && v13 == v11;
    goto LABEL_48;
  }
  if ( (a1 & 0xF) != 6 )
    sub_10052397C();
  if ( (a3 & 0xF) != 6 )
    sub_10052397C();
  v20 = HIDWORD(a1);
  if ( HIDWORD(a1) != HIDWORD(a3) )
  {
LABEL_43:
    v9 = 0;
    goto LABEL_51;
  }
  v21 = ((unsigned int)a3 ^ (unsigned int)a1) < 0x10000 && a2 == a4;
  if ( !v21 && SHIDWORD(a1) >= 1 )
  {
    v22 = 0;
    v23 = 0;
    do
    {
      v24 = sub_1003C28E4(a1, a2, v23);
      v25 = *(_QWORD *)v24;
      if ( (*(_QWORD *)v24 & 0x80) != 0 )
        ++**(_DWORD **)(v24 + 8);
      v26 = sub_1003C28E4(a3, a4, v23);
      if ( (*(_QWORD *)v26 & 0x80) != 0 )
        ++**(_DWORD **)(v26 + 8);
      if ( !(unsigned int)jv_equal(v25) )
        break;
      v23 = (unsigned int)(v23 + 1);
      v22 = (int)v23 >= (int)v20;
    }
    while ( (_DWORD)v20 != (_DWORD)v23 );
    v9 = v22;
  }
LABEL_51:
  jv_free(a1, a2);
  jv_free(a3, a4);
  return v9;
}
