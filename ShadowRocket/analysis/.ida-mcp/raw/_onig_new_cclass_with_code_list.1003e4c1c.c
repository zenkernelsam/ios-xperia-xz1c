// _onig_new_cclass_with_code_list @ 0x1003e4c1c
__int64 __fastcall onig_new_cclass_with_code_list(_QWORD *a1, __int64 a2, int a3, _DWORD *a4)
{
  __int64 v5; // x23
  _DWORD *v8; // x0
  _DWORD *v9; // x22
  _DWORD *v10; // x24

  LODWORD(v5) = a3;
  *a1 = 0;
  v8 = calloc(1u, 0x48u);
  if ( !v8 )
    return 4294967291LL;
  v9 = v8;
  *v8 = 1;
  if ( (int)v5 >= 1 )
  {
    v10 = v8 + 5;
    v5 = (unsigned int)v5;
    do
    {
      if ( *(int *)(a2 + 20) <= 1 && (*(unsigned int (__fastcall **)(_QWORD))(a2 + 40))((unsigned int)*a4) == 1 )
        *(_DWORD *)((char *)v10 + (((unsigned __int64)(unsigned int)*a4 >> 3) & 0x1FFFFFFC)) |= 1 << *a4;
      else
        sub_1003E4CFC(v9 + 14, (unsigned int)*a4, (unsigned int)*a4);
      ++a4;
      --v5;
    }
    while ( v5 );
  }
  *a1 = v9;
  return 0;
}
