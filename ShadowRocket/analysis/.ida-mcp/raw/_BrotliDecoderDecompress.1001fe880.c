// _BrotliDecoderDecompress @ 0x1001fe880
__int64 __fastcall BrotliDecoderDecompress(__int64 a1, _BYTE *a2, __int64 *a3, __int64 a4)
{
  __int64 result; // x0
  int v6; // w20
  __int64 v7; // [xsp+0h] [xbp-1470h] BYREF
  __int64 v8; // [xsp+8h] [xbp-1468h] BYREF
  _BYTE *v9; // [xsp+10h] [xbp-1460h] BYREF
  __int64 v10; // [xsp+18h] [xbp-1458h] BYREF
  __int64 v11; // [xsp+20h] [xbp-1450h] BYREF
  _BYTE v12[5152]; // [xsp+28h] [xbp-1448h] BYREF

  v10 = a1;
  v11 = 0;
  v8 = *a3;
  v9 = a2;
  v7 = a4;
  result = sub_10020CB50(v12, 0, 0, 0);
  if ( (_DWORD)result )
  {
    v6 = BrotliDecoderDecompressStream((__int64)v12, &v10, &v9, &v8, &v7, &v11);
    *a3 = v11;
    sub_10020CD18(v12);
    return v6 == 1;
  }
  return result;
}
