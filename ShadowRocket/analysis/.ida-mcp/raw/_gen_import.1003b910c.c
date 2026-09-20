// _gen_import @ 0x1003b910c
__int64 __fastcall gen_import(__int64 a1, __int64 a2, int a3)
{
  __int64 v6; // x19
  __int64 v7; // x22
  __int64 v8; // x1
  __int64 v9; // x23
  __int64 v10; // x25
  __int64 v11; // x1
  __int64 v12; // x26
  __int64 v13; // x0
  __int64 v14; // x1
  __int64 v15; // x1
  __int64 v16; // x24
  __int64 v17; // x1
  __int64 v18; // x25
  __int64 v19; // x0
  __int64 v20; // x1
  __int64 v21; // x21
  __int64 v22; // x1
  __int64 v23; // x22
  __int64 v24; // x23
  __int64 v25; // x1
  __int64 v26; // x24
  __int64 v27; // x0
  __int64 v28; // x1
  __int64 v29; // x1

  v6 = jv_mem_alloc(160);
  *(_QWORD *)v6 = 0;
  *(_QWORD *)(v6 + 8) = 0;
  *(_DWORD *)(v6 + 16) = 37;
  *(_DWORD *)(v6 + 152) = -1;
  *(_QWORD *)(v6 + 88) = 0;
  *(_QWORD *)(v6 + 96) = 0;
  *(_QWORD *)(v6 + 104) = -1;
  *(_OWORD *)(v6 + 112) = 0u;
  *(_OWORD *)(v6 + 128) = 0u;
  *(_QWORD *)(v6 + 72) = -1;
  *(_QWORD *)(v6 + 80) = 0;
  *(_QWORD *)(v6 + 64) = 0;
  v7 = jv_object();
  v9 = v8;
  if ( a2 )
  {
    v10 = jv_string("as");
    v12 = v11;
    v13 = jv_string(a2);
    v7 = jv_object_set(v7, v9, v10, v12, v13, v14);
    v9 = v15;
  }
  v16 = jv_string("is_data");
  v18 = v17;
  if ( a3 )
    v19 = jv_true();
  else
    v19 = jv_false();
  v21 = jv_object_set(v7, v9, v16, v18, v19, v20);
  v23 = v22;
  v24 = jv_string("relpath");
  v26 = v25;
  v27 = jv_string(a1);
  *(_QWORD *)(v6 + 40) = jv_object_set(v21, v23, v24, v26, v27, v28);
  *(_QWORD *)(v6 + 48) = v29;
  return v6;
}
