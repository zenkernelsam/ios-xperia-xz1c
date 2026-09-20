// _ssh_aead_init @ 0x1003fe98c
__int64 *__fastcall ssh_aead_init(int a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x24
  __int64 v7; // x0
  __int64 v8; // x22
  __int64 *v9; // x0
  __int64 *v10; // x19
  __int64 v11; // x0
  __int64 v12; // x0
  int v13; // w8
  __int64 v14; // x0

  if ( a1 == 8 )
  {
    v6 = 32;
    v7 = sub_100267ADC();
  }
  else
  {
    if ( a1 != 7 )
      return 0;
    v6 = 16;
    v7 = sub_10026783C();
  }
  v8 = v7;
  v9 = (__int64 *)calloc(1u, 0x40u);
  v10 = v9;
  if ( v9 )
  {
    v9[1] = v8;
    *((_DWORD *)v9 + 4) = a1;
    *((_DWORD *)v9 + 5) = a3;
    v9[7] = v6;
    v11 = __memcpy_chk(v9 + 3, a2, v6, 40);
    v12 = sub_100265F9C(v11);
    *v10 = v12;
    if ( !v12 )
    {
LABEL_11:
      free(v10);
      return 0;
    }
    v13 = sub_1002660C0(v12, v8, 0, a2, 0, a3);
    v14 = *v10;
    if ( !v13 )
    {
LABEL_10:
      sub_100266054(v14);
      goto LABEL_11;
    }
    if ( !(unsigned int)sub_10026651C(v14, 9, 12, 0) )
    {
      v14 = *v10;
      goto LABEL_10;
    }
  }
  return v10;
}
