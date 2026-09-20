// _yylex @ 0x1003d2438
__int64 __fastcall yylex(__int64 a1, __int64 *a2, __int64 a3, _DWORD *a4, __int64 a5, __int64 *a6)
{
  __int64 v10; // x0
  __int64 v11; // x20
  __int64 v12; // x0
  __int64 v13; // x1
  __int64 msg; // x24
  _QWORD *v15; // x1
  _QWORD *v16; // x25
  int kind; // w0
  __int64 v18; // x3
  __int64 v19; // x4
  __int64 v20; // x5
  __int64 v21; // x6
  __int64 v22; // x7
  __int64 v23; // x23
  char v24; // w0
  __int64 v25; // x3
  __int64 v26; // x4
  __int64 v27; // x5
  __int64 v28; // x6
  __int64 v29; // x7
  __int64 v30; // x1

  v10 = jq_yylex(a1, (__int64)a2, *a6);
  v11 = v10;
  if ( ((_DWORD)v10 == 298 || (_DWORD)v10 == 262) && !(unsigned int)jv_get_kind(*(_QWORD *)a1) )
  {
    v12 = jv_copy(*(_QWORD *)a1, *(_DWORD **)(a1 + 8));
    msg = jv_invalid_get_msg(v12, v13);
    v16 = v15;
    kind = jv_get_kind(msg);
    v23 = *a2;
    if ( kind == 5 )
    {
      v24 = jv_string_value(msg, (__int64)v16);
      ++*a4;
      locfile_locate(a5, v23, "jq: error: %s", v25, v26, v27, v28, v29, v24);
    }
    else
    {
      ++*a4;
      locfile_locate(a5, v23, "jq: error: %s", v18, v19, v20, v21, v22, (char)"Invalid literal");
    }
    jv_free(msg, v16);
    jv_free(*(_QWORD *)a1, *(_QWORD **)(a1 + 8));
    *(_QWORD *)a1 = jv_null();
    *(_QWORD *)(a1 + 8) = v30;
  }
  return v11;
}
