// _jq_report_error @ 0x1003bfa98
__int64 __fastcall jq_report_error(__int64 a1, __int64 a2)
{
  __int64 (__fastcall *v2)(_QWORD); // x3

  v2 = *(__int64 (__fastcall **)(_QWORD))(a1 + 24);
  if ( !v2 )
    sub_100523008(a1, a2);
  return v2(*(_QWORD *)(a1 + 32));
}
