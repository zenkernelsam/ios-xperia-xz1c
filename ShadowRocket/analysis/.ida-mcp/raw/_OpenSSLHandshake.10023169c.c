// _OpenSSLHandshake @ 0x10023169c
__int64 __fastcall OpenSSLHandshake(__int64 *a1)
{
  int v2; // w8
  __int64 v3; // x0
  __int64 v4; // x0
  int v5; // w21
  __int64 v6; // x20
  __int64 v7; // x0
  int v8; // w0

  *((_DWORD *)a1 + 12) = 0;
  v2 = *((unsigned __int8 *)a1 + 73);
  v3 = *a1;
  if ( v2 )
    v4 = sub_10035BFAC(v3);
  else
    v4 = sub_10035BF6C(v3);
  v5 = v4;
  if ( (_DWORD)v4 != 1 )
  {
    v7 = sub_10035CD3C(*a1, v4);
    v6 = 4294957493LL;
    if ( (unsigned int)(v7 - 2) < 3 )
      return v6;
    if ( (_DWORD)v7 == 1 )
    {
      v6 = 4294899471LL;
    }
    else
    {
      if ( (_DWORD)v7 == 6 )
        return v6;
      v6 = 4294957490LL;
      if ( !v5 )
      {
        v8 = 0;
LABEL_13:
        *((_DWORD *)a1 + 12) = v8;
        return v6;
      }
    }
    v8 = sub_1002C8D14(v7);
    goto LABEL_13;
  }
  return 0;
}
