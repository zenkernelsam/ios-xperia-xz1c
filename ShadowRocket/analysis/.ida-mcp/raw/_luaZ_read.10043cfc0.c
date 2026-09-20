// _luaZ_read @ 0x10043cfc0
size_t __fastcall luaZ_read(unsigned __int64 *a1, char *__dst, size_t a3)
{
  size_t v3; // x19
  unsigned __int64 v6; // x8
  const void *v7; // x1
  size_t v8; // x22
  size_t v9; // x9

  v3 = a3;
  if ( a3 )
  {
    v6 = *a1;
    do
    {
      if ( v6 )
      {
        v7 = (const void *)a1[1];
      }
      else
      {
        if ( (unsigned int)luaZ_fill((__int64)a1) == -1 )
          return v3;
        v6 = *a1 + 1;
        v7 = (const void *)(a1[1] - 1);
        *a1 = v6;
        a1[1] = (unsigned __int64)v7;
      }
      if ( v3 >= v6 )
        v8 = v6;
      else
        v8 = v3;
      memcpy(__dst, v7, v8);
      v6 = *a1 - v8;
      v9 = a1[1] + v8;
      *a1 = v6;
      a1[1] = v9;
      __dst += v8;
      v3 -= v8;
    }
    while ( v3 );
  }
  return v3;
}
