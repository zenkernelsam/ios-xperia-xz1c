// -[DLWMieruCipher decryptBytes:length:intoBuffer:bufferLength:advanceState:error:] @ 0x1000c6edc
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMieruCipher decryptBytes:length:intoBuffer:bufferLength:advanceState:error:](
        DLWMieruCipher *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        void *a5,
        unsigned __int64 a6,
        bool a7,
        id *a8)
{
  _BOOL4 v12; // w0
  __int64 v14; // [xsp+18h] [xbp-58h] BYREF
  __int64 v15; // [xsp+20h] [xbp-50h] BYREF
  __int64 v16; // [xsp+28h] [xbp-48h] BYREF
  _QWORD v17[3]; // [xsp+30h] [xbp-40h] BYREF

  v15 = 0;
  v16 = 0;
  v14 = 0;
  memset(v17, 0, sizeof(v17));
  v12 = -[DLWMieruCipher prepareDecryptBytes:length:advanceState:nonceBytes:bodyBytes:bodyLength:scratchNonce:error:](
          self,
          "prepareDecryptBytes:length:advanceState:nonceBytes:bodyBytes:bodyLength:scratchNonce:error:",
          a3,
          a4,
          a7,
          &v16,
          &v15,
          &v14,
          v17,
          a8);
  if ( v12 )
    LOBYTE(v12) = -[DLWMieruCipher decryptBodyBytes:length:nonceBytes:intoBuffer:bufferLength:error:](
                    self,
                    "decryptBodyBytes:length:nonceBytes:intoBuffer:bufferLength:error:",
                    v15,
                    v14,
                    v16,
                    a5,
                    a6,
                    a8);
  return v12;
}
