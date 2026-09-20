// _onig_builtin_error @ 0x1003e2500
__int64 __fastcall onig_builtin_error(__int64 a1)
{
  __int64 v1; // x0
  unsigned int v2; // w20
  __int64 v3; // x19

  v1 = onig_reg_callout_list_at(*(_QWORD *)(a1 + 16), *(unsigned int *)(a1 + 8));
  if ( !v1 || *(_DWORD *)(v1 + 4) != 1 )
    return 4294967266LL;
  v2 = *(_DWORD *)(v1 + 80);
  v3 = 4294967066LL;
  if ( (v2 & 0x80000000) != 0 )
  {
    if ( (unsigned int)onig_is_error_code_needs_param(*(_DWORD *)(v1 + 80)) )
      return 4294967066LL;
    else
      return v2;
  }
  return v3;
}
