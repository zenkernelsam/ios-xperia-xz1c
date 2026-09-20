// _aez384_decrypt @ 0x100246184
__int64 __fastcall aez384_decrypt(void *__dst, _QWORD *a2, unsigned __int8 *a3, __int64 a4, __int64 a5, __int64 a6)
{
  __int64 v7; // x20
  int v8; // w0
  __int64 v9; // x8
  __int64 result; // x0
  int v11; // [xsp+1Ch] [xbp-24h] BYREF
  __int64 v12; // [xsp+20h] [xbp-20h] BYREF

  v12 = 0;
  v11 = 0;
  v7 = a4 - 16;
  if ( (unsigned __int64)(a4 - 16) > 0xFFFFFFEF )
  {
    v9 = 0;
    result = 0xFFFFFFFFLL;
    if ( !a2 )
      return result;
    goto LABEL_11;
  }
  v8 = aez_ref_decrypt(a6, 48, a5, 16, (__int64)&v12, (__int64)&v11, 0, 0x10u, a3, a4, __dst);
  if ( v8 )
    v9 = 0;
  else
    v9 = v7;
  if ( v8 )
    result = 0xFFFFFFFFLL;
  else
    result = 0;
  if ( a2 )
LABEL_11:
    *a2 = v9;
  return result;
}
