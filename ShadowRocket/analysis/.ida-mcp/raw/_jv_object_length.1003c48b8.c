// _jv_object_length @ 0x1003c48b8
__int64 __fastcall jv_object_length(__int64 a1, _QWORD *a2)
{
  unsigned __int8 v3; // w20
  __int64 v4; // x21

  if ( (a1 & 0xF) != 7 )
    sub_100523E4C();
  v3 = a1;
  v4 = sub_1003C4908(a1, a2);
  jv_free(v3, a2);
  return v4;
}
