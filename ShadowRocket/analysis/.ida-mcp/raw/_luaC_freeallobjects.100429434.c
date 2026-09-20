// _luaC_freeallobjects @ 0x100429434
__int64 __fastcall luaC_freeallobjects(__int64 a1)
{
  __int64 v2; // x21
  _QWORD *v3; // x9
  _QWORD *v4; // x8
  _QWORD *v5; // x9
  _QWORD *v6; // x20
  __int64 v7; // x22

  v2 = *(_QWORD *)(a1 + 24);
  v3 = (_QWORD *)(v2 + 152);
  do
  {
    v4 = v3;
    v3 = (_QWORD *)*v3;
  }
  while ( v3 );
  v6 = (_QWORD *)(v2 + 104);
  v5 = *(_QWORD **)(v2 + 104);
  v7 = *(_QWORD *)(a1 + 24);
  if ( v5 )
  {
    do
    {
      *v6 = *v5;
      *v5 = *v4;
      *v4 = v5;
      v4 = v5;
      v5 = (_QWORD *)*v6;
    }
    while ( *v6 );
    v7 = *(_QWORD *)(a1 + 24);
  }
  while ( *(_QWORD *)(v7 + 152) )
    sub_100429E0C(a1, 0);
  *(_BYTE *)(v2 + 84) = 3;
  *(_BYTE *)(v2 + 86) = 0;
  sub_1004294F0(a1);
  sub_1004294F0(a1);
  return sub_1004294F0(a1);
}
