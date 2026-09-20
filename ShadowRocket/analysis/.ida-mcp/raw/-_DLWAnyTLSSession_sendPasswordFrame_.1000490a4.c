// -[DLWAnyTLSSession sendPasswordFrame] @ 0x1000490a4 size=0x1ec
void __cdecl -[DLWAnyTLSSession sendPasswordFrame](DLWAnyTLSSession *self, SEL a2)
{
  DLWAnyTLSPadding *v3; // x21
  id v4; // x19
  void *v5; // x21
  unsigned int v6; // w22
  DLWServer *v7; // x21
  NSString *v8; // x23
  const char *v9; // x24
  CC_LONG v10; // w0
  NSMutableData *v11; // x21
  DLWChainSocket *v12; // x20
  DLWNetworkUsage *v13; // x20
  __int16 v14; // [xsp+6h] [xbp-5Ah] BYREF
  unsigned __int8 md[32]; // [xsp+8h] [xbp-58h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession padding](self, "padding"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSPadding generateRecordPayloadSizesForPacket:](v3, "generateRecordPayloadSizesForPacket:", 0));
  objc_release(v3);
  if ( objc_msgSend(v4, "count") )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectAtIndexedSubscript:", 0));
    v6 = (unsigned int)objc_msgSend(v5, "intValue");
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v7, "password"));
  v9 = -[NSString UTF8String](objc_retainAutorelease(v8), "UTF8String");
  objc_release(v8);
  objc_release(v7);
  v10 = strlen(v9);
  CC_SHA256(v9, v10, md);
  v11 = objc_retainAutoreleasedReturnValue(
          +[NSMutableData dataWithCapacity:](
            &OBJC_CLASS___NSMutableData,
            "dataWithCapacity:",
            (unsigned __int16)v6 + 34LL));
  -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", md, 32);
  v14 = bswap32(v6) >> 16;
  -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", &v14, 2);
  if ( (_WORD)v6 )
    -[NSMutableData increaseLengthBy:](v11, "increaseLengthBy:", (unsigned __int16)v6);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
  -[DLWChainSocket writeData:withTimeout:tag:](v12, "writeData:withTimeout:tag:", v11, 0, -1.0);
  objc_release(v12);
  v13 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyOutBytes:](v13, "proxyOutBytes:", -[NSMutableData length](v11, "length"));
  objc_release(v13);
  objc_release(v11);
  objc_release(v4);
}