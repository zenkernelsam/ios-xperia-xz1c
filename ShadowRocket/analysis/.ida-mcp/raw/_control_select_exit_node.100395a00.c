// _control_select_exit_node @ 0x100395a00
__int64 __fastcall control_select_exit_node(__int64 a1, char *__s, char a3)
{
  __int64 result; // x0
  size_t v7; // x0

  result = 0;
  if ( a1 && __s )
  {
    if ( *__s && (v7 = strlen(__s), v7 <= 0x3F) )
    {
      memcpy((void *)(a1 + 128043), __s, v7 + 1);
      *(_BYTE *)(a1 + 128107) = a3;
      result = 1;
      if ( *(_DWORD *)(a1 + 40) == 3 )
        *(_BYTE *)(a1 + 128041) = 1;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
