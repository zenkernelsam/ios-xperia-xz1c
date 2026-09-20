// -[DLWDNSCryptSession decryptResponse:clientNonce:error:] @ 0x10007a160 size=0x224
id __cdecl -[DLWDNSCryptSession decryptResponse:clientNonce:error:](
        DLWDNSCryptSession *self,
        SEL a2,
        id a3,
        id a4,
        id *a5)
{
  int v5; // w21
  id v8; // x19
  id v9; // x20
  __CFString *v10; // x2
  NSMutableData *v11; // x21
  char *v13; // x24
  char *v14; // x0
  unsigned __int64 v15; // x25
  NSMutableData *v16; // x22
  int construction; // w26
  void *v18; // x0
  __int64 v19; // x1
  __int64 v20; // x3
  unsigned __int8 *sharedKey; // x4
  int v22; // w0
  __CFString *v23; // x2
  void *v24; // x23
  char *v25; // x0
  unsigned __int64 v26; // x8
  char *v27; // x2

  v5 = (int)a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( -[DLWDNSCryptSession isReady](self, "isReady")
    && objc_msgSend(v9, "length") == (void *)12
    && (unsigned __int64)objc_msgSend(v8, "length") >= 0x3D
    && (unsigned __int64)objc_msgSend(v8, "length") <= 0x1030
    && !(unsigned int)sodium_memcmp((char *)objc_msgSend(objc_retainAutorelease(v8), "bytes"), "r6fnvWj8", 8) )
  {
    v13 = (char *)objc_msgSend(objc_retainAutorelease(v8), "bytes");
    if ( (unsigned int)sodium_memcmp(v13 + 8, (char *)objc_msgSend(objc_retainAutorelease(v9), "bytes"), 12) )
    {
      v10 = CFSTR("Unexpected DNSCrypt response nonce");
      goto LABEL_7;
    }
    v14 = (char *)objc_msgSend(v8, "length");
    v15 = (unsigned __int64)(v14 - 32);
    v16 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v14 - 48));
    construction = self->_construction;
    v18 = -[NSMutableData mutableBytes](objc_retainAutorelease(v16), "mutableBytes");
    v19 = (__int64)(v13 + 32);
    v20 = (__int64)(v13 + 8);
    sharedKey = self->_sharedKey;
    if ( construction == 2 )
      v22 = crypto_box_curve25519xchacha20poly1305_open_easy_afternm((__int64)v18, v19, v15, v20, (__int64)sharedKey);
    else
      v22 = crypto_box_open_easy_afternm((__int64)v18, v19, v15, v20, (__int64)sharedKey);
    if ( v22 )
    {
      v23 = CFSTR("DNSCrypt response authentication failed");
    }
    else
    {
      v24 = -[NSMutableData bytes](objc_retainAutorelease(v16), "bytes");
      v25 = -[NSMutableData length](v16, "length");
      if ( !v25 )
        goto LABEL_24;
      v26 = (unsigned __int64)(v25 - 4098);
      v27 = v25 - 1;
      while ( !v27[(_QWORD)v24] )
      {
        --v26;
        if ( --v27 == (char *)-1LL )
          goto LABEL_24;
      }
      if ( (unsigned __int8)v27[(_QWORD)v24] == 128 )
      {
        if ( v26 > 0xFFFFFFFFFFFFF00ALL )
        {
          -[NSMutableData setLength:](v16, "setLength:");
          v11 = objc_retain(v16);
          goto LABEL_26;
        }
        v23 = CFSTR("Decrypted DNSCrypt response has an invalid length");
      }
      else
      {
LABEL_24:
        v23 = CFSTR("Invalid DNSCrypt response padding");
      }
    }
    sub_1000796BC(v5, 7, v23);
    v11 = 0;
LABEL_26:
    objc_release(v16);
    goto LABEL_8;
  }
  v10 = CFSTR("Invalid DNSCrypt response header");
LABEL_7:
  sub_1000796BC(v5, 7, v10);
  v11 = 0;
LABEL_8:
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}