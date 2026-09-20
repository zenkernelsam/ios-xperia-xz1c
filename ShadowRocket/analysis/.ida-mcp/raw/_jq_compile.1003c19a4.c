// _jq_compile @ 0x1003c19a4
bool __fastcall jq_compile(_QWORD *a1, const char *a2)
{
  __int64 v4; // x2
  __int64 v5; // x1

  v4 = jv_object(a1);
  return jq_compile_args(a1, a2, v4, v5);
}
