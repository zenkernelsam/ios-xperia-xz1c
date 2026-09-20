// _ssh_cipher_crypt @ 0x1003fe834
__int64 __fastcall ssh_cipher_crypt(
        _QWORD *a1,
        __int64 a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        int a10,
        int a11)
{
  unsigned __int64 v14; // x22
  int v15; // w0
  bool v16; // zf
  int v18; // [xsp+Ch] [xbp-34h] BYREF

  if ( !a1 )
    return 0xFFFFFFFFLL;
  if ( !*a1 )
    return 0xFFFFFFFFLL;
  while ( a3 )
  {
    if ( a3 >= 0x7FFFFFFF )
      v14 = 0x7FFFFFFF;
    else
      v14 = a3;
    v18 = 0;
    v15 = sub_100267470(*a1, a2, &v18, a2, v14);
    a2 += v14;
    a3 -= v14;
    if ( v15 )
      v16 = v18 == (_DWORD)v14;
    else
      v16 = 0;
    if ( !v16 )
      return 0xFFFFFFFFLL;
  }
  return 0;
}
