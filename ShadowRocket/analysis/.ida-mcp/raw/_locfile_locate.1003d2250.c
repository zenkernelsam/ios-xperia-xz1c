// _locfile_locate @ 0x1003d2250
void __fastcall locfile_locate(
        __int64 a1,
        __int64 a2,
        const char *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        char a9)
{
  __int64 v11; // x20
  _QWORD *v12; // x1
  _QWORD *v13; // x19
  int line; // w0
  __int64 v15; // x8
  __int64 v16; // x25
  __int64 v17; // x27
  int v18; // w28
  __int64 v19; // x26
  unsigned __int8 v20; // w0
  _QWORD *v21; // x1
  __int64 v22; // x23
  _QWORD *v23; // x1
  _QWORD *v24; // x24
  __int64 v25; // x0
  int v26; // w25
  int v27; // w9
  int v28; // w28
  const char *v29; // x27
  int v30; // w26
  const char *v31; // x22
  const char *v32; // x0
  __int64 v33; // x22
  __int64 v34; // x0
  __int64 v35; // x1
  __int64 v36; // x21
  const char *v37; // x0
  __int64 v38; // x0
  int v39; // [xsp+48h] [xbp-68h]
  const char *v40; // [xsp+50h] [xbp-60h]

  v11 = jv_string_vfmt(a3, &a9);
  v13 = v12;
  if ( !(unsigned int)jv_get_kind(v11) )
  {
    v34 = *(_QWORD *)(a1 + 56);
    v35 = v11;
LABEL_10:
    jq_report_error(v34, v35);
    return;
  }
  if ( (_DWORD)a2 != -1 )
  {
    line = locfile_get_line(a1, a2);
    v15 = *(_QWORD *)(a1 + 32);
    v16 = line;
    v17 = line + 1LL;
    if ( *(_DWORD *)(v15 + 4 * v17) - 1 >= SHIDWORD(a2) )
      v18 = HIDWORD(a2);
    else
      v18 = *(_DWORD *)(v15 + 4 * v17) - 1;
    if ( v18 <= (int)a2 )
      sub_1005249E4();
    v19 = *(int *)(v15 + 4LL * line);
    v20 = jv_string("^");
    v22 = jv_string_repeat(v20, v21, v18 - (int)a2);
    v24 = v23;
    v40 = (const char *)jv_string_value(v11, (__int64)v13);
    v25 = jv_string_value(*(_QWORD *)a1, *(_QWORD *)(a1 + 8));
    if ( *(_DWORD *)(a1 + 40) <= (int)v16 )
      sub_100524A0C(v25);
    v39 = a2 - v19 + 1;
    v26 = *(_DWORD *)(*(_QWORD *)(a1 + 32) + 4 * v16 + 4) + ~*(_DWORD *)(*(_QWORD *)(a1 + 32) + 4 * v16);
    v27 = v18;
    v28 = v17;
    v29 = (const char *)(*(_QWORD *)(a1 + 16) + v19);
    v30 = v27 - v19;
    v31 = (const char *)v25;
    v32 = (const char *)jv_string_value(v22, (__int64)v24);
    v33 = jv_string_fmt("%s at %s, line %d, column %d:\n    %.*s\n    %*s", v40, v31, v28, v39, v26, v29, v30, v32);
    jv_free(v11, v13);
    jv_free(v22, v24);
    v34 = *(_QWORD *)(a1 + 56);
    v35 = v33;
    goto LABEL_10;
  }
  v36 = *(_QWORD *)(a1 + 56);
  v37 = (const char *)jv_string_value(v11, (__int64)v13);
  v38 = jv_string_fmt("jq: error: %s", v37);
  jq_report_error(v36, v38);
  jv_free(v11, v13);
}
