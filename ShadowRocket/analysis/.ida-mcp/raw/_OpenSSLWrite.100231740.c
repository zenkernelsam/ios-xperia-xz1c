// _OpenSSLWrite @ 0x100231740
__int64 __fastcall OpenSSLWrite(_QWORD *a1, __int64 a2, __int64 a3, _QWORD *a4)
{
  __int64 v6; // x20
  __int64 result; // x0
  int v8; // w8
  int v9; // w8

  *a4 = 0;
  *((_DWORD *)a1 + 12) = 0;
  v6 = sub_10035C748(*a1);
  if ( (int)v6 >= 1 )
  {
    *a4 = (unsigned int)v6;
    return 0;
  }
  v8 = sub_10035CD3C(*a1, v6);
  result = 4294957493LL;
  if ( v8 <= 4 )
  {
    if ( (unsigned int)(v8 - 2) < 3 )
      return result;
    if ( v8 == 1 )
    {
      *((_DWORD *)a1 + 12) = sub_1002C8D14(4294957493LL);
      return 4294957496LL;
    }
LABEL_9:
    *((_DWORD *)a1 + 12) = v8;
    return 4294957496LL;
  }
  if ( v8 != 5 )
  {
    if ( v8 == 6 )
      return result;
    goto LABEL_9;
  }
  if ( (_DWORD)v6 )
    v9 = *__error();
  else
    v9 = 0;
  *((_DWORD *)a1 + 12) = v9;
  return 4294957444LL;
}
