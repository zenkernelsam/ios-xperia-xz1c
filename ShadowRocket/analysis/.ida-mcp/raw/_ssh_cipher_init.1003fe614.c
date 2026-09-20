// _ssh_cipher_init @ 0x1003fe614
__int64 *__fastcall ssh_cipher_init(int a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 *v8; // x23
  __int64 v9; // x0
  __int64 v10; // x24
  __int64 *v11; // x0
  __int64 v12; // x0
  __int64 v13; // x25
  __int64 v14; // x3
  __int64 v15; // x4
  __int64 v16; // x5
  __int64 v17; // x6
  __int64 v18; // x7
  unsigned __int64 v20; // x19
  __int64 v21; // [xsp+0h] [xbp-50h] BYREF
  int v22; // [xsp+8h] [xbp-48h]
  int v23; // [xsp+Ch] [xbp-44h]

  v8 = 0;
  if ( a1 > 6 )
  {
    if ( a1 > 10 )
    {
      if ( (unsigned int)(a1 - 11) >= 2 )
      {
        if ( a1 != 13 )
          return v8;
        v9 = sub_1003851D4();
      }
      else
      {
        v9 = sub_1002AF494();
      }
    }
    else
    {
      switch ( a1 )
      {
        case 7:
          v9 = sub_10026783C();
          break;
        case 8:
          v9 = sub_100267ADC();
          break;
        case 10:
          v9 = sub_100381470();
          break;
        default:
          return v8;
      }
    }
  }
  else if ( a1 <= 2 )
  {
    if ( a1 )
    {
      if ( a1 == 1 )
      {
        v9 = sub_100267890();
      }
      else
      {
        if ( a1 != 2 )
          return v8;
        v9 = sub_1002679E0();
      }
    }
    else
    {
      v9 = sub_100267740();
    }
  }
  else if ( a1 > 4 )
  {
    if ( a1 == 5 )
      v9 = sub_100267A34();
    else
      v9 = sub_1002AD170();
  }
  else if ( a1 == 3 )
  {
    v9 = sub_100267794();
  }
  else
  {
    v9 = sub_1002678E4();
  }
  v10 = v9;
  if ( !v9 )
    return 0;
  v11 = (__int64 *)malloc(8u);
  v8 = v11;
  if ( v11 )
  {
    v12 = sub_100265F9C(v11);
    *v8 = v12;
    if ( v12 )
    {
      v13 = v12;
      if ( (unsigned int)sub_1002660C0(v12, v10, 0, a2, a3, a4) )
      {
        sub_1002675A8(v13, 0);
        if ( (unsigned int)(a1 - 7) <= 1 )
        {
          sub_10026651C(v13, 9, 12, 0);
          return v8;
        }
        if ( a1 != 12 )
          return v8;
        v21 = 0;
        v20 = -8;
        while ( !(unsigned int)ssh_cipher_crypt(v8, (__int64)&v21, 8u, v14, v15, v16, v17, v18, v21, v22, v23) )
        {
          v20 += 8LL;
          if ( v20 > 0x5F7 )
            return v8;
        }
        ssh_cipher_free(v8);
        return 0;
      }
      sub_100266054(v13);
    }
    free(v8);
    return 0;
  }
  return v8;
}
