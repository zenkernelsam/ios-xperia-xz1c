// _llhttp__on_method @ 0x1004192a4
__int64 __fastcall llhttp__on_method(__int64 a1)
{
  __int64 v1; // x8
  __int64 (*v2)(void); // x8
  __int64 result; // x0

  v1 = *(_QWORD *)(a1 + 88);
  if ( !v1 )
    return 0;
  v2 = *(__int64 (**)(void))(v1 + 32);
  if ( !v2 )
    return 0;
  result = v2();
  if ( (_DWORD)result == -1 )
  {
    *(_QWORD *)(a1 + 32) = "Span callback error in on_method";
    return 24;
  }
  return result;
}
