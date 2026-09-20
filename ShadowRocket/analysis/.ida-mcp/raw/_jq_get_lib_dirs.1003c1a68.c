// _jq_get_lib_dirs @ 0x1003c1a68
__int64 __fastcall jq_get_lib_dirs(__int64 a1)
{
  __int64 v2; // x20
  __int64 v3; // x1
  __int64 v4; // x21
  __int64 v5; // x0
  __int64 v6; // x1
  __int64 v7; // x19
  __int64 v8; // x1
  double v9; // d0

  v2 = jv_string("JQ_LIBRARY_PATH");
  v4 = v3;
  v5 = jv_copy(*(_QWORD *)(a1 + 176), *(_QWORD *)(a1 + 184));
  v7 = jv_object_get(v5, v6, v2, v4);
  if ( (unsigned int)jv_get_kind(v7, v8) )
    return v7;
  else
    return jv_array(v9);
}
