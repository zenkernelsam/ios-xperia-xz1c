// _onigenc_minimum_property_name_to_ctype @ 0x1003dd520
__int64 __fastcall onigenc_minimum_property_name_to_ctype(__int64 a1, unsigned __int64 a2, unsigned __int64 a3)
{
  int v6; // w23
  unsigned __int64 v7; // x22
  char **v8; // x24
  const char *v9; // x26
  int v10; // w8
  int v11; // w27
  unsigned __int64 v12; // x22
  const char *v13; // t1

  if ( a2 >= a3 )
  {
    v6 = 0;
  }
  else
  {
    v6 = 0;
    v7 = a2;
    do
    {
      v7 += (*(int (__fastcall **)(unsigned __int64))a1)(v7);
      ++v6;
    }
    while ( v7 < a3 );
  }
  v8 = &off_10072F918;
  v9 = "Alnum";
  while ( 1 )
  {
    v10 = *((__int16 *)v8 + 6);
    if ( v6 == v10 )
    {
      if ( v10 < 1 )
        break;
      v11 = v6 + 1;
      v12 = a2;
      while ( v12 < a3 )
      {
        if ( (*(unsigned int (__fastcall **)(unsigned __int64, unsigned __int64))(a1 + 32))(v12, a3) != *(unsigned __int8 *)v9 )
          goto LABEL_15;
        ++v9;
        v12 += (*(int (__fastcall **)(unsigned __int64))a1)(v12);
        if ( (unsigned int)--v11 <= 1 )
          return *((unsigned int *)v8 + 2);
      }
      if ( !*v9 )
        break;
    }
LABEL_15:
    v13 = v8[2];
    v8 += 2;
    v9 = v13;
    if ( !v13 )
      return 4294967073LL;
  }
  return *((unsigned int *)v8 + 2);
}
