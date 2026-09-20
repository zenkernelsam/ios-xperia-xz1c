// -[DLWMieruCipher decryptBytes:length:advanceState:error:] @ 0x1000c6e2c
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWMieruCipher decryptBytes:length:advanceState:error:](
        DLWMieruCipher *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        bool a5,
        id *a6)
{
  unsigned int v8; // w8
  id v9; // x0
  __int64 v11; // [xsp+18h] [xbp-48h] BYREF
  __int64 v12; // [xsp+20h] [xbp-40h] BYREF
  __int64 v13; // [xsp+28h] [xbp-38h] BYREF
  _QWORD v14[3]; // [xsp+30h] [xbp-30h] BYREF

  v12 = 0;
  v13 = 0;
  v11 = 0;
  memset(v14, 0, sizeof(v14));
  v8 = -[DLWMieruCipher prepareDecryptBytes:length:advanceState:nonceBytes:bodyBytes:bodyLength:scratchNonce:error:](
         self,
         "prepareDecryptBytes:length:advanceState:nonceBytes:bodyBytes:bodyLength:scratchNonce:error:",
         a3,
         a4,
         a5,
         &v13,
         &v12,
         &v11,
         v14,
         a6);
  v9 = 0;
  if ( v8 )
    v9 = objc_retainAutoreleasedReturnValue(
           -[DLWMieruCipher decryptBodyBytes:length:nonceBytes:error:](
             self,
             "decryptBodyBytes:length:nonceBytes:error:",
             v12,
             v11,
             v13,
             a6));
  return objc_autoreleaseReturnValue(v9);
}
