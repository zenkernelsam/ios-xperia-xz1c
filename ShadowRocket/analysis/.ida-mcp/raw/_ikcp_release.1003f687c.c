// _ikcp_release @ 0x1003f687c
void __fastcall ikcp_release(__int64 a1)
{
  __int64 *v2; // x0
  __int64 **v3; // x21
  void (*v4)(void); // x8
  _QWORD *v5; // x9
  __int64 v6; // x10
  __int64 *v7; // x0
  __int64 **v8; // x21
  void (*v9)(void); // x8
  _QWORD *v10; // x9
  __int64 v11; // x10
  __int64 *v12; // x0
  __int64 **v13; // x21
  void (*v14)(void); // x8
  _QWORD *v15; // x9
  __int64 v16; // x10
  __int64 *v17; // x0
  __int64 **v18; // x21
  void (*v19)(void); // x8
  _QWORD *v20; // x9
  __int64 v21; // x10
  void *v22; // x0
  void (*v23)(void); // x1
  void *v24; // x0
  void (*v25)(void); // [xsp+8h] [xbp-28h]

  if ( !a1 )
    sub_100524BF8();
  v3 = (__int64 **)(a1 + 168);
  v2 = *(__int64 **)(a1 + 168);
  v4 = (void (*)(void))off_1008032B0;
  v25 = (void (*)(void))off_1008032B0;
  if ( v3 != (__int64 **)v2 )
  {
    do
    {
      v6 = *v2;
      v5 = (_QWORD *)v2[1];
      *(_QWORD *)(v6 + 8) = v5;
      *v5 = v6;
      *v2 = 0;
      v2[1] = 0;
      if ( v4 )
      {
        v4();
        v4 = (void (*)(void))off_1008032B0;
        v25 = (void (*)(void))off_1008032B0;
      }
      else
      {
        free(v2);
        v4 = 0;
      }
      v2 = *v3;
    }
    while ( v3 != (__int64 **)*v3 );
  }
  v8 = (__int64 **)(a1 + 184);
  v7 = *(__int64 **)(a1 + 184);
  if ( (__int64 *)(a1 + 184) != v7 )
  {
    v9 = v25;
    do
    {
      v11 = *v7;
      v10 = (_QWORD *)v7[1];
      *(_QWORD *)(v11 + 8) = v10;
      *v10 = v11;
      *v7 = 0;
      v7[1] = 0;
      if ( v9 )
      {
        v9();
        v9 = (void (*)(void))off_1008032B0;
        v25 = (void (*)(void))off_1008032B0;
      }
      else
      {
        free(v7);
        v9 = 0;
      }
      v7 = *v8;
    }
    while ( v8 != (__int64 **)*v8 );
  }
  v13 = (__int64 **)(a1 + 136);
  v12 = *(__int64 **)(a1 + 136);
  if ( (__int64 *)(a1 + 136) != v12 )
  {
    v14 = v25;
    do
    {
      v16 = *v12;
      v15 = (_QWORD *)v12[1];
      *(_QWORD *)(v16 + 8) = v15;
      *v15 = v16;
      *v12 = 0;
      v12[1] = 0;
      if ( v14 )
      {
        v14();
        v14 = (void (*)(void))off_1008032B0;
        v25 = (void (*)(void))off_1008032B0;
      }
      else
      {
        free(v12);
        v14 = 0;
      }
      v12 = *v13;
    }
    while ( v13 != (__int64 **)*v13 );
  }
  v18 = (__int64 **)(a1 + 152);
  v17 = *(__int64 **)(a1 + 152);
  if ( (__int64 *)(a1 + 152) != v17 )
  {
    v19 = v25;
    do
    {
      v21 = *v17;
      v20 = (_QWORD *)v17[1];
      *(_QWORD *)(v21 + 8) = v20;
      *v20 = v21;
      *v17 = 0;
      v17[1] = 0;
      if ( v19 )
      {
        v19();
        v19 = (void (*)(void))off_1008032B0;
        v25 = (void (*)(void))off_1008032B0;
      }
      else
      {
        free(v17);
        v19 = 0;
      }
      v17 = *v18;
    }
    while ( v18 != (__int64 **)*v18 );
  }
  v22 = *(void **)(a1 + 224);
  if ( !v22 )
  {
    v23 = v25;
LABEL_29:
    v24 = *(void **)(a1 + 200);
    if ( !v24 )
      goto LABEL_35;
    if ( v23 )
    {
      v23();
      v23 = (void (*)(void))off_1008032B0;
      goto LABEL_35;
    }
    goto LABEL_33;
  }
  if ( v25 )
  {
    v25();
    v23 = (void (*)(void))off_1008032B0;
    goto LABEL_29;
  }
  free(v22);
  v24 = *(void **)(a1 + 200);
  if ( v24 )
LABEL_33:
    free(v24);
  v23 = 0;
LABEL_35:
  *(_DWORD *)(a1 + 208) = 0;
  *(_QWORD *)(a1 + 224) = 0;
  *(_QWORD *)(a1 + 100) = 0;
  *(_QWORD *)(a1 + 92) = 0;
  *(_QWORD *)(a1 + 200) = 0;
  if ( v23 )
    ((void (__fastcall *)(__int64))v23)(a1);
  else
    free((void *)a1);
}
