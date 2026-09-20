// _onig_get_callout_start_func @ 0x1003e4208
__int64 __fastcall onig_get_callout_start_func(__int64 a1, int a2)
{
  __int64 result; // x0
  __int64 v4; // x8
  __int64 v5; // x8

  result = 0;
  if ( a2 >= 1 )
  {
    v4 = *(_QWORD *)(a1 + 448);
    if ( v4 )
    {
      if ( *(_DWORD *)(v4 + 24) < a2 )
        return 0;
      v5 = *(_QWORD *)(v4 + 32) + 144LL * (unsigned int)a2;
      if ( v5 == 144 )
        return 0;
      else
        return *(_QWORD *)(v5 - 104);
    }
  }
  return result;
}
