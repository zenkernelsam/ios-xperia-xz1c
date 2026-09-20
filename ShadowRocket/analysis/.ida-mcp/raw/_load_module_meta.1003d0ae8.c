// _load_module_meta @ 0x1003d0ae8
__int64 __fastcall load_module_meta(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v4; // x19
  __int64 v5; // x1
  __int64 v6; // x20
  __int64 lib_dirs; // x21
  __int64 v8; // x1
  __int64 v9; // x22
  __int64 jq_origin; // x23
  __int64 v11; // x1
  __int64 v12; // x24
  __int64 v13; // x20
  _QWORD *v14; // x1
  _QWORD *v15; // x19
  __int64 v16; // x23
  const char *v17; // x0
  __int64 file; // x21
  _DWORD *v19; // x1
  _DWORD *v20; // x22
  __int64 v21; // x26
  __int64 v22; // x27
  unsigned __int8 v23; // w0
  __int64 v24; // x1
  __int64 v25; // x0
  __int64 v26; // x25
  char v27; // w23
  __int64 v28; // x1
  __int64 v29; // x24
  __int64 v30; // x1
  __int64 v31; // x26
  void *v32; // x1
  void *v33; // x27
  __int64 v34; // x0
  __int64 v35; // x1
  char v36; // w23
  __int64 v37; // x1
  __int64 v38; // x24
  __int64 v39; // x26
  void *v40; // x1
  void *v41; // x27
  __int64 v42; // x0
  __int64 v43; // x1
  __int64 *v45[2]; // [xsp+10h] [xbp-60h] BYREF

  v4 = sub_1003D1404(a2, a3);
  v6 = v5;
  lib_dirs = jq_get_lib_dirs(a1);
  v9 = v8;
  jq_origin = jq_get_jq_origin(a1);
  v12 = v11;
  jv_null();
  v13 = sub_1003D0D08(v4, v6, lib_dirs, v9, ".jq", jq_origin, v12);
  v15 = v14;
  if ( !(unsigned int)jv_get_kind(v13) )
    return v13;
  v16 = jv_null();
  v17 = (const char *)jv_string_value(v13, (__int64)v15);
  file = jv_load_file(v17, 1);
  v20 = v19;
  if ( (unsigned int)jv_get_kind(file) )
  {
    v21 = jv_string_value(v13, (__int64)v15);
    v22 = jv_string_value(file, (__int64)v20);
    v23 = jv_copy(file, v20);
    v25 = jv_string_length_bytes(v23, v24);
    v26 = locfile_init(a1, v21, v22, v25);
    if ( !(unsigned int)jq_parse_library(v26, v45) )
    {
      v27 = block_module_meta((__int64)v45[0]);
      v29 = v28;
      if ( (unsigned int)jv_get_kind(v27) == 1 )
      {
        v27 = jv_object();
        v29 = v30;
      }
      v31 = jv_string("deps");
      v33 = v32;
      v34 = block_take_imports(v45);
      v36 = jv_object_set(v27, v29, v31, v33, v34, v35);
      v38 = v37;
      v39 = jv_string("defs");
      v41 = v40;
      v42 = block_list_funcs(v45[0], (__int64)v45[1], 0);
      v16 = jv_object_set(v36, v38, v39, v41, v42, v43);
    }
    locfile_free(v26);
    block_free(v45[0]);
  }
  jv_free(v13, v15);
  jv_free(file, v20);
  return v16;
}
