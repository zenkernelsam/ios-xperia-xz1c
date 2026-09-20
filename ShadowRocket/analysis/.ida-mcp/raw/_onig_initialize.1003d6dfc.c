// _onig_initialize @ 0x1003d6dfc
__int64 __fastcall onig_initialize(_QWORD *a1, int a2)
{
  __int64 v2; // x20
  __int64 result; // x0

  if ( (byte_100802FC0 & 1) != 0 )
    return 0;
  LODWORD(v2) = a2;
  onigenc_init();
  byte_100802FC0 = 1;
  if ( (int)v2 < 1 )
    return 0;
  v2 = (unsigned int)v2;
  while ( 1 )
  {
    result = onig_initialize_encoding(*a1);
    if ( (_DWORD)result )
      break;
    ++a1;
    if ( !--v2 )
      return 0;
  }
  return result;
}
