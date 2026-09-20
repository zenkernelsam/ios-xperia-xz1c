// _aez384_encrypt @ 0x1002460c4
__int64 __fastcall aez384_encrypt(
        void *a1,
        unsigned __int64 *a2,
        const void *a3,
        unsigned __int64 a4,
        __int64 a5,
        __int64 a6)
{
  __int64 result; // x0
  unsigned __int64 v8; // x8
  int v10; // [xsp+1Ch] [xbp-24h] BYREF
  __int64 v11; // [xsp+20h] [xbp-20h] BYREF

  v11 = 0;
  v10 = 0;
  if ( a4 < 0xFFFFFFF0 )
  {
    aez_ref_encrypt(a6, 48, a5, 16, (__int64)&v11, (__int64)&v10, 0, 16, a3, a4, a1);
    result = 0;
    if ( !a2 )
      return result;
    v8 = a4 + 16;
  }
  else
  {
    result = 0xFFFFFFFFLL;
    if ( !a2 )
      return result;
    v8 = 0;
  }
  *a2 = v8;
  return result;
}
