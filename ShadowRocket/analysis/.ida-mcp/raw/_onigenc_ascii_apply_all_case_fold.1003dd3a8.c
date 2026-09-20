// _onigenc_ascii_apply_all_case_fold @ 0x1003dd3a8
__int64 __fastcall onigenc_ascii_apply_all_case_fold(
        __int64 a1,
        __int64 (__fastcall *a2)(__int64, int *, __int64, __int64),
        __int64 a3)
{
  __int64 v5; // x23
  unsigned int *i; // x24
  __int64 v7; // x21
  __int64 v8; // x22
  __int64 result; // x0
  int v10; // [xsp+Ch] [xbp-34h] BYREF

  v5 = 26;
  for ( i = (unsigned int *)&unk_10061256C; ; i += 2 )
  {
    v8 = *(i - 1);
    v7 = *i;
    v10 = *i;
    result = a2(v8, &v10, 1, a3);
    if ( (_DWORD)result )
      break;
    v10 = v8;
    result = a2(v7, &v10, 1, a3);
    if ( (_DWORD)result )
      break;
    if ( !--v5 )
      return 0;
  }
  return result;
}
