// _control_set_auth_key @ 0x100395344
__int64 __fastcall control_set_auth_key(__int64 a1, char *__s)
{
  __int64 result; // x0
  size_t v5; // x0

  result = 0;
  if ( a1 && __s )
  {
    v5 = strlen(__s);
    if ( v5 > 0xFF )
    {
      return 0;
    }
    else
    {
      memcpy((void *)(a1 + 556), __s, v5 + 1);
      return 1;
    }
  }
  return result;
}
