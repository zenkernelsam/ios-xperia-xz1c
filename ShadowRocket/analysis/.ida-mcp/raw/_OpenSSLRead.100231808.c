// _OpenSSLRead @ 0x100231808
__int64 __fastcall OpenSSLRead(_QWORD *a1, __int64 a2, __int64 a3, _QWORD *a4)
{
  __int64 v6; // x20
  __int64 v8; // x0
  int v9; // w8

  *a4 = 0;
  *((_DWORD *)a1 + 12) = 0;
  v6 = sub_10035C250(*a1);
  if ( (int)v6 < 1 )
  {
    v8 = sub_10035CD3C(*a1, v6);
    if ( (unsigned int)v8 > 6 )
    {
      *((_DWORD *)a1 + 12) = v8;
      return 4294957490LL;
    }
    else if ( ((1 << v8) & 0x5D) != 0 )
    {
      return 4294957493LL;
    }
    else if ( (_DWORD)v8 == 1 )
    {
      *((_DWORD *)a1 + 12) = sub_1002C8D14(v8);
      return 4294957496LL;
    }
    else
    {
      if ( (_DWORD)v6 )
        v9 = *__error();
      else
        v9 = 0;
      *((_DWORD *)a1 + 12) = v9;
      return 4294957444LL;
    }
  }
  else
  {
    *a4 = (unsigned int)v6;
    return 0;
  }
}
