// _magicsock_set_derp_status @ 0x1003a081c
uint64_t __fastcall magicsock_set_derp_status(uint64_t result, int a2, int a3)
{
  uint64_t v4; // x20
  __int64 v5; // x10
  __int64 v6; // x9
  int *v7; // x11
  __int64 v8; // x10
  int v9; // w8
  __int64 (__fastcall *v10)(_QWORD); // x9
  int v11; // w8
  __int64 i; // x23
  __int64 v13; // x1

  if ( result )
  {
    v4 = result;
    v5 = *(unsigned int *)(result + 264952);
    v6 = (int)v5;
    if ( (int)v5 < 1 )
    {
LABEL_7:
      v8 = result + 8 * v6 + 264824;
      *(_WORD *)v8 = a2;
      *(_DWORD *)(v8 + 4) = a3;
      *(_DWORD *)(result + 264952) = v6 + 1;
      if ( a3 != 2 )
        return result;
    }
    else
    {
      v7 = (int *)(result + 264828);
      while ( *((unsigned __int16 *)v7 - 2) != a2 )
      {
        v7 += 2;
        if ( !--v5 )
        {
          if ( (int)v6 > 15 )
            return result;
          goto LABEL_7;
        }
      }
      if ( a3 != 2 )
      {
        *v7 = a3;
        return result;
      }
      v9 = *v7;
      *v7 = 2;
      if ( v9 == 2 )
        return result;
    }
    v10 = *(__int64 (__fastcall **)(_QWORD))(result + 586152);
    if ( v10 )
      result = v10(*(_QWORD *)(result + 586096));
    else
      result = wireguard_sys_now_ns();
    v11 = *(_DWORD *)(v4 + 520464);
    if ( v11 >= 1 )
    {
      for ( i = 0; i < v11; ++i )
      {
        v13 = v4 + 265488 + 496LL * *(unsigned __int16 *)(v4 + 519440 + 2 * i);
        if ( *(_DWORD *)(v13 + 4) == 1 && *(unsigned __int16 *)(v13 + 136) == a2 )
        {
          result = sub_1003A096C(v4);
          v11 = *(_DWORD *)(v4 + 520464);
        }
      }
    }
  }
  return result;
}
