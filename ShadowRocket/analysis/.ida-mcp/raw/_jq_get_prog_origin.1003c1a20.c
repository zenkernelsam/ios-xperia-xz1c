// _jq_get_prog_origin @ 0x1003c1a20
__int64 __fastcall jq_get_prog_origin(__int64 a1)
{
  __int64 v2; // x20
  __int64 v3; // x1
  __int64 v4; // x21
  __int64 v5; // x0
  __int64 v6; // x1

  v2 = jv_string("PROGRAM_ORIGIN");
  v4 = v3;
  v5 = jv_copy(*(_QWORD *)(a1 + 176), *(_QWORD *)(a1 + 184));
  return jv_object_get(v5, v6, v2, v4);
}
