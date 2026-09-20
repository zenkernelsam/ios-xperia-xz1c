// _ssh_aead_decrypt @ 0x1003fec10
__int64 __fastcall ssh_aead_decrypt(
        _QWORD *a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10)
{
  __int64 v11; // x8
  __int64 result; // x0
  _BYTE v17[4]; // [xsp+8h] [xbp-38h] BYREF
  int v18; // [xsp+Ch] [xbp-34h] BYREF

  if ( !a1 )
    return 0xFFFFFFFFLL;
  v11 = *a1;
  if ( !*a1 || *((_DWORD *)a1 + 5) )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a4 && a6 && a7 )
  {
    if ( a2 && a3 )
    {
      if ( !(unsigned int)sub_100267470(v11, 0, &v18, a2, a3) )
        return 0xFFFFFFFFLL;
      v11 = *a1;
    }
    if ( (unsigned int)sub_100267470(v11, a7, &v18, a4, a5) && (unsigned int)sub_10026651C(*a1, 17, 16, a6) )
    {
      if ( (unsigned int)sub_1002674F0(*a1, a7 + v18, v17) )
        return 0;
      else
        return 0xFFFFFFFFLL;
    }
    return 0xFFFFFFFFLL;
  }
  return result;
}
