// _block_compile @ 0x1003bb080
__int64 __fastcall block_compile(__int64 a1, __int64 a2, __int64 *a3, __int64 a4, __int64 a5, __int64 a6)
{
  __int64 v10; // x20
  __int64 v11; // x27
  __int64 v12; // x0
  int v13; // w26
  __int64 v14; // x0
  __int64 *v15; // x19
  double v16; // d0
  __int64 v17; // x1
  __int64 v18; // x27
  __int64 v19; // x1
  __int64 v20; // x28
  __int64 v21; // x19
  __int64 v22; // x1
  __int64 v23; // x23
  __int64 v24; // x0
  __int64 v25; // x1
  __int64 v26; // x1
  __int64 v27; // x1
  __int64 v28; // x23
  __int64 v29; // x0
  __int64 v33; // [xsp+10h] [xbp-60h] BYREF
  __int64 v34; // [xsp+18h] [xbp-58h]

  v10 = jv_mem_alloc(88);
  *(_QWORD *)(v10 + 64) = 0;
  *(_DWORD *)(v10 + 16) = 0;
  v11 = jv_mem_alloc(32);
  *(_QWORD *)(v10 + 40) = v11;
  LODWORD(v12) = sub_1003BB1E4(a1, a2);
  v13 = v12;
  *(_DWORD *)(v11 + 8) = 0;
  if ( (int)v12 <= 1 )
    v12 = 1;
  else
    v12 = (unsigned int)v12;
  v14 = jv_mem_calloc(v12, 24);
  v15 = *(__int64 **)(v10 + 40);
  *v15 = v14;
  v15[2] = jv_array(v16);
  v15[3] = v17;
  v18 = jv_object();
  v20 = v19;
  v21 = jv_string("name");
  v23 = v22;
  v24 = jv_null();
  *(_QWORD *)(v10 + 72) = jv_object_set(v18, v20, v21, v23, v24, v25);
  *(_QWORD *)(v10 + 80) = v26;
  v33 = jv_invalid();
  v34 = v27;
  v28 = sub_1003BB228(v10, a1, a2, a4, a5, a6, &v33);
  jv_free(a5, a6);
  v29 = jv_free(v33, v34);
  if ( *(_DWORD *)(*(_QWORD *)(v10 + 40) + 8LL) != v13 )
    sub_100522A18(v29);
  if ( (int)v28 >= 1 )
  {
    bytecode_free(v10);
    v10 = 0;
  }
  *a3 = v10;
  return v28;
}
