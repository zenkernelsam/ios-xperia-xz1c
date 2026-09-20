// _gen_const_object @ 0x1003b95f0
void __fastcall gen_const_object(_QWORD *a1)
{
  __int64 v2; // x20
  __int64 v3; // x1
  __int64 v4; // x19
  __int64 v5; // x21
  __int64 v6; // x1
  __int64 v7; // x22
  __int64 v8; // x0
  __int64 v9; // x1
  __int64 v10; // x23
  __int64 v11; // x24
  _QWORD *v12; // x26
  int v13; // w8
  __int64 v14; // x1
  _QWORD *v15; // x8
  __int64 v16; // x1
  _QWORD *v17; // x26
  int v18; // w8
  __int64 v19; // x1
  _QWORD **v20; // x8
  __int64 v21; // x1
  _QWORD **v22; // x26
  __int64 v23; // x1
  __int64 v24; // x1
  __int64 v25; // x1
  _QWORD *v26; // x21

  v2 = jv_object();
  v4 = v3;
  v5 = jv_null();
  v7 = v6;
  v8 = jv_null();
  if ( a1 )
  {
    v10 = v8;
    v11 = v9;
    v12 = a1;
    do
    {
      v13 = *((_DWORD *)v12 + 4);
      if ( v13 == 23 )
      {
        v15 = (_QWORD *)*v12;
        if ( !*v12 || *((_DWORD *)v15 + 4) || !*v15 || *(_DWORD *)(*v15 + 16LL) != 24 )
        {
LABEL_26:
          jv_free(v2, v4);
          jv_free(v5, v7);
          jv_free(v10, v11);
          return;
        }
        v5 = jv_copy(v15[5], v15[6]);
        v7 = v16;
        v12 = *(_QWORD **)*v12;
      }
      else
      {
        if ( v13 != 4 )
          goto LABEL_26;
        v5 = jv_copy(v12[5], v12[6]);
        v7 = v14;
      }
      v17 = (_QWORD *)*v12;
      if ( !v17 )
        goto LABEL_26;
      v18 = *((_DWORD *)v17 + 4);
      if ( v18 == 23 )
      {
        v20 = (_QWORD **)*v17;
        if ( !*v17 || *((_DWORD *)v20 + 4) || !*v20 || *((_DWORD *)*v20 + 4) != 24 )
          goto LABEL_26;
        v10 = jv_copy(v20[5], v20[6]);
        v11 = v21;
        v17 = *(_QWORD **)*v17;
      }
      else
      {
        if ( v18 != 4 )
          goto LABEL_26;
        v10 = jv_copy(v17[5], v17[6]);
        v11 = v19;
      }
      v22 = (_QWORD **)*v17;
      if ( !v22 || *((_DWORD *)v22 + 4) != 21 || (unsigned int)jv_get_kind(v5, v7) != 5 )
        goto LABEL_26;
      v2 = jv_object_set(v2, v4, v5, v7, v10, v11);
      v4 = v23;
      v5 = jv_null();
      v7 = v24;
      v10 = jv_null();
      v11 = v25;
      v12 = *v22;
    }
    while ( v12 );
    do
    {
      v26 = (_QWORD *)*a1;
      sub_1003B8DC4(a1);
      a1 = v26;
    }
    while ( v26 );
  }
  gen_const(v2, v4);
}
