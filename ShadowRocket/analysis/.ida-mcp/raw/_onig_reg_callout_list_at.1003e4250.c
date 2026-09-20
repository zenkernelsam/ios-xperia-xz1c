// _onig_reg_callout_list_at @ 0x1003e4250
__int64 __fastcall onig_reg_callout_list_at(__int64 a1, int a2)
{
  __int64 result; // x0
  __int64 v4; // x8

  result = 0;
  if ( a2 >= 1 )
  {
    v4 = *(_QWORD *)(a1 + 448);
    if ( v4 )
    {
      if ( *(_DWORD *)(v4 + 24) >= a2 )
        return *(_QWORD *)(v4 + 32) + 144LL * (unsigned int)a2 - 144;
      else
        return 0;
    }
  }
  return result;
}
