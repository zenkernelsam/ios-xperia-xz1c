// _load_program @ 0x1003d15f0
__int64 __fastcall load_program(__int64 a1, __int64 a2, __int64 *a3)
{
  __int64 v5; // x21
  __int64 home; // x22
  _QWORD *v8; // x1
  _QWORD *v9; // x21
  __int64 v10; // x23
  __int64 v11; // x1
  __int64 v12; // x24
  char v13; // w25
  __int64 v14; // x1
  __int64 v15; // x26
  __int64 v16; // x27
  void *v17; // x1
  void *v18; // x28
  __int64 v19; // x0
  __int64 v20; // x1
  char v21; // w25
  __int64 v22; // x1
  __int64 v23; // x26
  __int64 v24; // x0
  void *v25; // x1
  __int64 v26; // x0
  __int64 v27; // x1
  __int64 v28; // x0
  __int64 v29; // x1
  __int64 *v30; // x0
  __int64 v31; // x1
  __int64 v32; // x1
  __int64 v33; // x0
  __int64 jq_origin; // x21
  __int64 v35; // x1
  __int64 v36; // x22
  __int64 prog_origin; // x0
  __int64 v38; // x1
  __int64 v39; // x22
  __int64 v40; // x1
  __int64 v41; // x20
  __int64 v42; // x25
  void *v43; // x23
  __int64 *v44; // x24
  __int64 *v45; // x26
  void **v46; // x27
  __int64 v47; // x1
  __int64 v48; // x1
  void *v49; // [xsp+8h] [xbp-78h] BYREF
  __int64 *v50; // [xsp+10h] [xbp-70h]
  __int64 v51; // [xsp+18h] [xbp-68h]
  __int64 *v52; // [xsp+20h] [xbp-60h] BYREF
  __int64 v53; // [xsp+28h] [xbp-58h]

  v49 = 0;
  v50 = 0;
  v51 = 0;
  v5 = jq_parse(a2, &v52);
  if ( !(_DWORD)v5 )
  {
    if ( (unsigned int)block_has_main(v52) )
    {
      home = get_home();
      v9 = v8;
      if ( (unsigned int)jv_get_kind(home) )
      {
        v10 = gen_import((__int64)"", 0, 0);
        v12 = v11;
        v13 = jv_object();
        v15 = v14;
        v16 = jv_string("optional");
        v18 = v17;
        v19 = jv_true();
        v21 = jv_object_set(v13, v15, v16, v18, v19, v20);
        v23 = v22;
        v24 = jv_string("search");
        v26 = jv_object_set(v21, v23, v24, v25, home, (__int64)v9);
        gen_const(v26, v27);
        v30 = (__int64 *)gen_import_meta(v10, v12, v28, v29);
        block_join((__int64)v30, v31, (__int64)v52, v53);
        v52 = v30;
        v53 = v32;
      }
      else
      {
        jv_free(home, v9);
      }
      jq_origin = jq_get_jq_origin(a1);
      v36 = v35;
      prog_origin = jq_get_prog_origin(a1);
      v5 = sub_1003D1860(a1, jq_origin, v36, prog_origin, v38, &v52, &v49);
      v39 = gen_noop();
      v41 = v40;
      v42 = v51;
      v43 = v49;
      if ( v51 )
      {
        v44 = v50;
        v45 = v50 + 1;
        v46 = (void **)v49;
        do
        {
          free(*v46);
          if ( (_DWORD)v5 || block_is_const(*(v45 - 1), *v45) )
          {
            block_free((_QWORD *)*(v45 - 1));
          }
          else
          {
            block_join(v39, v41, *(v45 - 1), *v45);
            v41 = v47;
          }
          v45 += 2;
          ++v46;
          --v42;
        }
        while ( v42 );
      }
      else
      {
        v44 = v50;
      }
      free(v43);
      free(v44);
      if ( (_DWORD)v5 )
      {
        block_free(v52);
      }
      else
      {
        block_join(v39, v41, (__int64)v52, v53);
        *a3 = block_drop_unreferenced(v39);
        a3[1] = v48;
      }
    }
    else
    {
      v33 = jv_string("jq: error: Top-level program not given (try \".\")");
      jq_report_error(a1, v33);
      block_free(v52);
      return 1;
    }
  }
  return v5;
}
