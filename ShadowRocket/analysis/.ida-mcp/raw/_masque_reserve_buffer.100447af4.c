// _masque_reserve_buffer @ 0x100447af4
__int64 __fastcall masque_reserve_buffer(void **a1, size_t *a2, size_t a3)
{
  __int64 result; // x0
  size_t v6; // x21
  void *v7; // x0
  void *v8; // x8

  result = 4294967294LL;
  if ( a1 && a2 )
  {
    if ( *a2 >= a3 )
    {
      return 0;
    }
    else
    {
      if ( *a2 )
        v6 = *a2;
      else
        v6 = 2048;
      while ( v6 < a3 )
      {
        if ( (v6 & 0x8000000000000000LL) != 0 )
        {
          v6 = a3;
          break;
        }
        v6 *= 2LL;
      }
      v7 = realloc(*a1, v6);
      if ( v7 )
      {
        v8 = v7;
        *a1 = v8;
        *a2 = v6;
        return 0;
      }
      else
      {
        return 4294967293LL;
      }
    }
  }
  return result;
}
