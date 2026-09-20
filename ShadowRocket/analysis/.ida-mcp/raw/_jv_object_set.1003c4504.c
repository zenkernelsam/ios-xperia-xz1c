// _jv_object_set @ 0x1003c4504
__int64 __fastcall jv_object_set(char a1, __int64 a2, __int64 a3, void *a4, __int64 a5, __int64 a6)
{
  unsigned __int64 v10; // x22
  int *v11; // x1
  int *v12; // x21
  unsigned __int64 v13; // x28
  __int64 v14; // x19
  __int64 v15; // x0
  __int64 v16; // x27
  unsigned __int8 v17; // w0
  __int64 v18; // x27
  __int64 v19; // t1
  __int64 v20; // x0
  __int64 v21; // x27
  __int64 v22; // x19
  __int64 v23; // x1
  __int64 v24; // x20
  __int64 v25; // x21
  unsigned __int64 v27; // x25
  __int64 v28; // x1
  __int64 v29; // x26
  __int64 v30; // x27
  __int64 v31; // x0
  __int64 v32; // x28
  __int64 v33; // x19
  __int64 v34; // x0
  __int64 v35; // x19
  __int64 v36; // x0
  __int64 v38; // [xsp+0h] [xbp-60h]
  __int64 v39; // [xsp+8h] [xbp-58h]

  if ( (a1 & 0xF) != 7 )
    sub_100523CBC();
  if ( (a3 & 0xF) != 5 )
    sub_100523CE4();
  v10 = sub_1003C53C8();
  v12 = v11;
  v13 = v10 >> 8;
  v14 = ((__int64 (*)(void))sub_1003C52E8)();
  v15 = sub_1003C5340(v10, v12, a3, a4, v14);
  if ( v15 )
  {
    v16 = v15;
    sub_1003C4E34(a3, a4);
    v19 = *(_QWORD *)(v16 + 24);
    v18 = v16 + 24;
    v17 = v19;
LABEL_23:
    jv_free(v17, *(_QWORD **)(v18 + 8));
    *(_QWORD *)v18 = a5;
    *(_QWORD *)(v18 + 8) = a6;
    return (unsigned __int8)v10 | (v13 << 8);
  }
  v20 = sub_1003C5544(v10, v12, a3, a4, v14);
  if ( v20 )
  {
    v21 = v20;
LABEL_22:
    v17 = 0;
    *(_QWORD *)(v21 + 24) = 0;
    *(_QWORD *)(v21 + 32) = 0;
    v18 = v21 + 24;
    goto LABEL_23;
  }
  if ( (v10 & 0xF) != 7 )
    sub_100523D0C();
  if ( *v12 <= 0 )
    sub_100523894();
  if ( *v12 != 1 )
    sub_100523D34();
  if ( SHIDWORD(v10) <= 0x1FFFFFFF )
  {
    v38 = a5;
    v39 = a6;
    v27 = sub_1003C42B0((unsigned int)(2 * HIDWORD(v10)));
    v29 = v28;
    if ( SHIDWORD(v10) >= 1 )
    {
      v30 = 0;
      do
      {
        v31 = sub_1003C4D5C(v10, v12, v30);
        if ( (*(_QWORD *)(v31 + 8) & 0xFLL) != 1 )
        {
          v32 = v31;
          v33 = sub_1003C52E8(v27, v29);
          if ( sub_1003C5340(v27, v29, *(_QWORD *)(v32 + 8), *(_QWORD *)(v32 + 16), v33) )
            sub_100523D5C();
          v34 = sub_1003C5544(v27, v29, *(_QWORD *)(v32 + 8), *(_QWORD *)(v32 + 16), v33);
          if ( !v34 )
            sub_100523D84();
          *(_OWORD *)(v34 + 24) = *(_OWORD *)(v32 + 24);
        }
        v30 = (unsigned int)(v30 + 1);
      }
      while ( HIDWORD(v10) != (_DWORD)v30 );
    }
    jv_mem_free(v12);
    v35 = sub_1003C52E8(v27, v29);
    if ( sub_1003C5340(v27, v29, a3, a4, v35) )
      sub_100523DAC();
    v36 = sub_1003C5544(v27, v29, a3, a4, v35);
    if ( !v36 )
      sub_100523DD4();
    v21 = v36;
    v13 = v27 >> 8;
    LOBYTE(v10) = v27;
    a5 = v38;
    a6 = v39;
    goto LABEL_22;
  }
  jv_free(v10, v12);
  v22 = jv_string_sized("Object too big", 14);
  v24 = v23;
  v25 = jv_mem_alloc(24);
  *(_DWORD *)v25 = 1;
  *(_QWORD *)(v25 + 8) = v22;
  *(_QWORD *)(v25 + 16) = v24;
  return 128;
}
