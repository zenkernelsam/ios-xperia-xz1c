// _llhttp__on_chunk_extension_value @ 0x1004195ac
__int64 __fastcall llhttp__on_chunk_extension_value(__int64 a1)
{
  __int64 v1; // x8
  __int64 (*v2)(void); // x8
  __int64 result; // x0

  v1 = *(_QWORD *)(a1 + 88);
  if ( !v1 )
    return 0;
  v2 = *(__int64 (**)(void))(v1 + 72);
  if ( !v2 )
    return 0;
  result = v2();
  if ( (_DWORD)result == -1 )
  {
    *(_QWORD *)(a1 + 32) = "Span callback error in on_chunk_extension_value";
    return 24;
  }
  return result;
}
