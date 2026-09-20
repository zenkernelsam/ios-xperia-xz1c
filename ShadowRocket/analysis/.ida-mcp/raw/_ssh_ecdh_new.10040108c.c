// _ssh_ecdh_new @ 0x10040108c
__int64 *__fastcall ssh_ecdh_new(__int64 a1)
{
  __int64 *v2; // x0
  __int64 *v3; // x19
  __int64 v4; // x0
  __int64 v5; // x20

  if ( (unsigned int)(a1 - 715) >= 2 && (_DWORD)a1 != 415 )
    return 0;
  v2 = (__int64 *)calloc(1u, 0x10u);
  v3 = v2;
  if ( v2 )
  {
    *((_DWORD *)v2 + 2) = a1;
    v4 = sub_10026B4B8(a1);
    *v3 = v4;
    if ( !v4 )
    {
LABEL_7:
      free(v3);
      return 0;
    }
    v5 = v4;
    if ( !(unsigned int)sub_10026C508() )
    {
      sub_10026B530(v5);
      goto LABEL_7;
    }
  }
  return v3;
}
