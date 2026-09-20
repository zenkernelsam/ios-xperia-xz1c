// _luaS_remove @ 0x100434238
__int64 __fastcall luaS_remove(__int64 result, __int64 a2)
{
  __int64 v2; // x8
  _QWORD *v3; // x9
  _QWORD *v4; // x10
  __int64 v5; // x11

  v2 = *(_QWORD *)(result + 24);
  v3 = (_QWORD *)(*(_QWORD *)(v2 + 48) + 8LL * ((*(_DWORD *)(v2 + 60) - 1) & *(_DWORD *)(a2 + 12)));
  do
  {
    v4 = v3;
    v5 = *v3;
    v3 = (_QWORD *)(*v3 + 16LL);
  }
  while ( v5 != a2 );
  *v4 = *v3;
  --*(_DWORD *)(v2 + 56);
  return result;
}
