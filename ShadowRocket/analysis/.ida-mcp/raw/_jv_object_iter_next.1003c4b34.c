// _jv_object_iter_next @ 0x1003c4b34
__int64 __fastcall jv_object_iter_next(unsigned __int64 a1, __int64 a2, int a3)
{
  __int64 v3; // x19
  unsigned __int64 v6; // x22

  if ( (a1 & 0xF) != 7 )
    sub_100523EEC();
  LODWORD(v3) = a3;
  if ( a3 == -2 )
    sub_100523F3C();
  v6 = HIDWORD(a1);
  do
  {
    v3 = (unsigned int)(v3 + 1);
    if ( (int)v3 >= (int)v6 )
      return 4294967294LL;
  }
  while ( (*(_QWORD *)(sub_1003C4D5C(a1, a2, v3) + 8) & 0xFLL) == 1 );
  if ( (*(_QWORD *)(sub_1003C4D5C(a1, a2, v3) + 8) & 0xFLL) != 5 )
    sub_100523F14();
  return v3;
}
