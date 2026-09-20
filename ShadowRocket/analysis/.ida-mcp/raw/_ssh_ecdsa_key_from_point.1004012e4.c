// _ssh_ecdsa_key_from_point @ 0x1004012e4
__int64 *__fastcall ssh_ecdsa_key_from_point(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 *v3; // x19
  __int64 *v7; // x0
  __int64 v8; // x0
  __int64 v9; // x22
  __int64 v10; // x24
  __int64 v11; // x0
  __int64 v12; // x23
  int v13; // w20

  v3 = 0;
  if ( !a2 || !a3 )
    return v3;
  if ( (unsigned int)(a1 - 715) >= 2 && (_DWORD)a1 != 415 )
    return 0;
  v7 = (__int64 *)calloc(1u, 0x10u);
  v3 = v7;
  if ( !v7 )
    return v3;
  *((_DWORD *)v7 + 2) = a1;
  v8 = sub_10026B4B8(a1);
  *v3 = v8;
  if ( !v8 )
  {
LABEL_13:
    free(v3);
    return 0;
  }
  v9 = v8;
  v10 = sub_100253984(v8);
  v11 = sub_100269AA4();
  if ( !v11 )
  {
LABEL_12:
    sub_10026B530(v9);
    goto LABEL_13;
  }
  v12 = v11;
  if ( !(unsigned int)sub_10026C294(v10, v11, a2, a3, 0) )
  {
    sub_100269B98(v12);
    goto LABEL_12;
  }
  v13 = sub_10026B740(v9, v12);
  sub_100269B98(v12);
  if ( !v13 )
    goto LABEL_12;
  return v3;
}
