// _control_start_ts2021_login @ 0x100395220
__int64 __fastcall control_start_ts2021_login(__int64 a1, char *__s)
{
  __int64 result; // x0
  size_t v5; // x0
  void (__fastcall *v6)(_QWORD, __int64, _QWORD); // x8

  result = 0;
  if ( a1 && __s )
  {
    v5 = strlen(__s);
    if ( v5 <= 0xFF )
    {
      memcpy((void *)(a1 + 812), __s, v5 + 1);
      if ( (*(_BYTE *)(a1 + 1356) & 1) == 0 )
      {
        sub_1002E7330(a1 + 1324, 32);
        *(_BYTE *)(a1 + 1356) = 1;
      }
      *(_BYTE *)(a1 + 1068) = 0;
      *(_DWORD *)(a1 + 40) = 2;
      *(_BYTE *)(a1 + 44) = 0;
      v6 = *(void (__fastcall **)(_QWORD, __int64, _QWORD))(a1 + 8);
      if ( v6 )
        v6(*(_QWORD *)a1, 2, 0);
      return 1;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
