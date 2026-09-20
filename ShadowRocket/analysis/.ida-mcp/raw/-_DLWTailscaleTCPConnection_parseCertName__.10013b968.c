// -[DLWTailscaleTCPConnection parseCertName:] @ 0x10013b968
bool __cdecl -[DLWTailscaleTCPConnection parseCertName:](DLWTailscaleTCPConnection *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x21
  char *v6; // x22
  NSMutableData *v7; // x22
  char *v8; // x23
  char *v9; // x0
  unsigned int v10; // w0
  int v11; // w9
  int v12; // w25
  char *v13; // x24
  unsigned int v14; // w0
  NSData *v15; // x23
  unsigned int v16; // w8
  int v17; // w9
  NSString *v18; // x0
  NSString *expectedPeerName; // x8
  NSData *pinSHA256; // x0
  bool v21; // w20
  char v23; // [xsp+Fh] [xbp-41h] BYREF

  v4 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("sha256-raw:")) )
  {
    v5 = objc_retain(v4);
    v6 = (char *)objc_msgSend(v5, "length");
    if ( v6 == (char *)objc_msgSend(CFSTR("sha256-raw:"), "length") + 64 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 32));
      v8 = (char *)objc_msgSend(CFSTR("sha256-raw:"), "length");
      v9 = (char *)objc_msgSend(v5, "length");
      while ( v8 < v9 )
      {
        v10 = (unsigned int)objc_msgSend(v5, "characterAtIndex:", v8);
        if ( v10 - 97 >= 6 )
          v11 = -1;
        else
          v11 = v10 - 87;
        if ( v10 - 48 <= 9 )
          v12 = v10 - 48;
        else
          v12 = v11;
        v13 = v8 + 1;
        v14 = (unsigned int)objc_msgSend(v5, "characterAtIndex:", v8 + 1);
        v15 = 0;
        v16 = v14 - 48;
        if ( v14 - 97 >= 6 )
          v17 = -1;
        else
          v17 = v14 - 87;
        if ( v16 > 9 )
          v16 = v17;
        if ( v12 < 0 || (v16 & 0x80000000) != 0 )
          goto LABEL_22;
        v23 = v16 | (16 * v12);
        -[NSMutableData appendBytes:length:](v7, "appendBytes:length:", &v23, 1);
        v9 = (char *)objc_msgSend(v5, "length");
        v8 = v13 + 1;
      }
      v15 = objc_retain(v7);
LABEL_22:
      objc_release(v7);
    }
    else
    {
      v15 = 0;
    }
    objc_release(v5);
    if ( (void *)-[NSData length](v15, "length") != (void *)32 )
    {
      objc_release(v15);
      v21 = 0;
      goto LABEL_27;
    }
    pinSHA256 = self->_pinSHA256;
    self->_pinSHA256 = v15;
  }
  else
  {
    v18 = (NSString *)objc_msgSend(v4, "copy");
    expectedPeerName = self->_expectedPeerName;
    self->_expectedPeerName = v18;
    pinSHA256 = (NSData *)expectedPeerName;
  }
  objc_release(pinSHA256);
  v21 = 1;
LABEL_27:
  objc_release(v4);
  return v21;
}
