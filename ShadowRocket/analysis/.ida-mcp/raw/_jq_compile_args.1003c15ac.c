// _jq_compile_args @ 0x1003c15ac
bool __fastcall jq_compile_args(_QWORD *a1, const char *a2, __int64 a3, __int64 a4)
{
  _QWORD *v7; // x19
  size_t v8; // x0
  __int64 v9; // x22
  __int64 v10; // x0
  __int64 *v11; // x21
  int program; // w0
  int v13; // w20
  int v14; // w0
  __int64 kind; // x0
  __int64 v16; // x20
  __int64 v17; // x1
  __int64 v18; // x22
  __int64 v19; // x21
  __int64 v20; // x1
  __int64 v21; // x19
  __int64 v22; // x28
  __int64 v23; // x1
  __int64 v24; // x24
  __int64 v25; // x0
  int v26; // w0
  int v27; // w27
  __int64 v28; // x0
  __int64 v29; // x20
  __int64 v30; // x1
  __int64 v31; // x28
  __int64 v32; // x0
  __int64 v33; // x1
  __int64 v34; // x0
  __int64 v35; // x24
  __int64 v36; // x19
  __int64 v37; // x21
  __int64 v38; // x23
  __int64 v39; // x26
  __int64 v40; // x1
  __int64 v41; // x25
  __int64 v42; // x1
  __int64 v43; // x0
  __int64 v44; // x2
  __int64 v45; // x1
  __int64 v46; // x1
  const char *v47; // x8
  __int64 v48; // x0
  __int64 v49; // x1
  void (__fastcall *v50)(_QWORD, __int64, __int64); // x8
  _QWORD *v52; // [xsp+18h] [xbp-98h]
  __int64 *v53; // [xsp+20h] [xbp-90h]
  __int64 v54; // [xsp+28h] [xbp-88h]
  int v55; // [xsp+34h] [xbp-7Ch]
  __int64 v56; // [xsp+38h] [xbp-78h]
  __int64 v57; // [xsp+40h] [xbp-70h]
  __int64 v58; // [xsp+48h] [xbp-68h]
  __int64 v59[2]; // [xsp+50h] [xbp-60h] BYREF

  v7 = a1;
  jv_nomem_handler(*a1, a1[1]);
  if ( (unsigned int)jv_get_kind(a3, a4) != 6 && (unsigned int)jv_get_kind(a3, a4) != 7 )
    sub_1005233F0();
  v8 = strlen(a2);
  v9 = locfile_init(v7, "<top-level>", a2, v8);
  sub_1003C1474(v7);
  v11 = v7 + 2;
  v10 = v7[2];
  if ( v10 )
  {
    bytecode_free(v10);
    *v11 = 0;
  }
  program = load_program(v7, v9, v59);
  if ( program )
  {
    v13 = program;
    jv_free(a3, a4);
LABEL_16:
    v47 = "error";
    if ( v13 > 1 )
      v47 = "errors";
    v48 = jv_string_fmt("jq: %d compile %s", v13, v47);
    v50 = (void (__fastcall *)(_QWORD, __int64, __int64))v7[3];
    if ( !v50 )
      sub_100523008(v48, v49);
    v50(v7[4], v48, v49);
    goto LABEL_20;
  }
  v14 = builtins_bind((__int64)v7, v59);
  if ( v14 )
    goto LABEL_15;
  if ( (unsigned int)jv_get_kind(a3, a4) != 7 )
  {
    kind = jv_get_kind(a3, a4);
    if ( (_DWORD)kind != 6 )
      sub_100523418();
    v52 = v7;
    v53 = v7 + 2;
    v54 = v9;
    v16 = jv_object(kind);
    v18 = v17;
    v19 = jv_string("name");
    v21 = v20;
    v22 = jv_string("value");
    v24 = v23;
    v25 = jv_copy(a3, a4);
    v26 = jv_array_length(v25);
    v57 = v24;
    if ( v26 >= 1 )
    {
      v27 = 0;
      v56 = v22;
      v55 = v26;
      do
      {
        v58 = v16;
        v28 = jv_copy(a3, a4);
        v29 = jv_array_get(v28);
        v31 = v30;
        v32 = jv_copy(v29, v30);
        v34 = jv_object_get(v32, v33, v19, v21);
        v35 = v21;
        v36 = v19;
        v37 = a3;
        v38 = a4;
        v39 = v34;
        v41 = v40;
        v42 = v31;
        v22 = v56;
        v43 = jv_object_get(v29, v42, v56, v57);
        v44 = v39;
        a4 = v38;
        a3 = v37;
        v19 = v36;
        v21 = v35;
        v16 = jv_object_set(v58, v18, v44, v41, v43, v45);
        v18 = v46;
        ++v27;
      }
      while ( v55 != v27 );
    }
    jv_free(a3, a4);
    jv_free(v19, v21);
    jv_free(v22, v57);
    a3 = v16;
    a4 = v18;
    v11 = v53;
    v9 = v54;
    v7 = v52;
  }
  v14 = block_compile(v59[0], v59[1], v11, v9, a3, a4);
  if ( v14 )
  {
LABEL_15:
    v13 = v14;
    goto LABEL_16;
  }
LABEL_20:
  if ( *v11 )
    *v11 = sub_1003C18A0();
  locfile_free(v9);
  return *v11 != 0;
}
