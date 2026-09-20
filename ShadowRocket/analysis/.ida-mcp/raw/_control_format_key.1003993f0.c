// _control_format_key @ 0x1003993f0
size_t __fastcall control_format_key(char *a1, unsigned __int64 a2, char *__s, __int64 a4)
{
  size_t v4; // x19
  size_t v9; // x0
  size_t v10; // x24
  __int64 v11; // x8
  char *v12; // x9

  v4 = 0;
  if ( a1 && a2 && __s && a4 )
  {
    v9 = strlen(__s);
    v4 = v9 + 65;
    if ( v9 + 65 >= a2 )
    {
      return 0;
    }
    else
    {
      v10 = v9;
      memcpy(a1, __s, v9);
      v11 = 0;
      a1[v10] = 58;
      v12 = &a1[v10 + 2];
      do
      {
        *(v12 - 1) = a0123456789abcd_8[(unsigned __int64)*(unsigned __int8 *)(a4 + v11) >> 4];
        *v12 = a0123456789abcd_8[*(_BYTE *)(a4 + v11) & 0xF];
        v12 += 2;
        ++v11;
      }
      while ( v11 != 32 );
      a1[v4] = 0;
    }
  }
  return v4;
}
