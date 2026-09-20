// _jv_array_length @ 0x1003c283c
unsigned __int64 __fastcall jv_array_length(unsigned __int64 a1, _QWORD *a2)
{
  unsigned __int64 v2; // x19

  if ( (a1 & 0xF) != 6 )
    sub_1005237CC();
  v2 = HIDWORD(a1);
  jv_free(a1, a2);
  return v2;
}
