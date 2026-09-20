// _luaC_runtilstate @ 0x1004296a8
__int64 __fastcall luaC_runtilstate(__int64 result, unsigned int a2)
{
  __int64 v2; // x21
  __int64 v4; // x20

  v2 = *(_QWORD *)(result + 24);
  if ( ((a2 >> *(_BYTE *)(v2 + 85)) & 1) == 0 )
  {
    v4 = result;
    do
      result = sub_1004296F4(v4);
    while ( ((a2 >> *(_BYTE *)(v2 + 85)) & 1) == 0 );
  }
  return result;
}
