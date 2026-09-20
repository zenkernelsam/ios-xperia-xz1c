// _jq_set_error_cb @ 0x1003c13b4
__int64 __fastcall jq_set_error_cb(__int64 result, __int64 (__fastcall *a2)(), FILE *a3)
{
  __int64 (__fastcall *v3)(); // x9
  FILE *v4; // x8

  v3 = sub_1003C1354;
  v4 = __stderrp;
  if ( a2 )
  {
    v3 = a2;
    v4 = a3;
  }
  *(_QWORD *)(result + 24) = v3;
  *(_QWORD *)(result + 32) = v4;
  return result;
}
