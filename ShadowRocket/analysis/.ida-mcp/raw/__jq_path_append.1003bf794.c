// __jq_path_append @ 0x1003bf794
__int64 __fastcall _jq_path_append(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5, __int64 a6, __int64 a7)
{
  __int64 v14; // x0
  __int64 v15; // x1
  int kind; // w8
  __int64 v17; // x0
  __int64 v18; // x1
  __int64 v19; // x0
  __int64 v20; // x1

  if ( *(_DWORD *)(a1 + 120)
    || (unsigned int)jv_get_kind(*(_QWORD *)(a1 + 88), *(_QWORD *)(a1 + 96)) != 6
    || !(unsigned int)jv_get_kind(a6, a7) )
  {
    jv_free(a2, a3);
    goto LABEL_8;
  }
  v14 = jv_copy(*(_QWORD *)(a1 + 104), *(_QWORD *)(a1 + 112));
  if ( !(unsigned int)jv_identical(a2, a3, v14, v15) )
  {
LABEL_8:
    jv_free(a4, a5);
    return a6;
  }
  kind = jv_get_kind(a4, a5);
  v17 = *(_QWORD *)(a1 + 88);
  v18 = *(_QWORD *)(a1 + 96);
  if ( kind == 6 )
    v19 = jv_array_concat(v17, v18, a4, a5);
  else
    v19 = jv_array_append(v17, v18, a4, a5);
  *(_QWORD *)(a1 + 88) = v19;
  *(_QWORD *)(a1 + 96) = v20;
  jv_free(*(_QWORD *)(a1 + 104), *(_QWORD *)(a1 + 112));
  *(_QWORD *)(a1 + 104) = a6;
  *(_QWORD *)(a1 + 112) = a7;
  return jv_copy(a6, a7);
}
