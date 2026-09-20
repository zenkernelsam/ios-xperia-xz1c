// -[DLWMieruSession marshalSegmentMetadata:] @ 0x10009e9cc size=0x1c8
id __cdecl -[DLWMieruSession marshalSegmentMetadata:](DLWMieruSession *self, SEL a2, id a3)
{
  id v3; // x19
  _BYTE *v4; // x21
  _BYTE *v5; // x22
  unsigned __int8 *v6; // x20
  unsigned __int8 v7; // w0
  void *v8; // x20
  unsigned int v9; // w23
  NSData *v10; // x20
  _BYTE v12[2]; // [xsp+8h] [xbp-58h] BYREF
  unsigned int v13; // [xsp+Ah] [xbp-56h]
  unsigned int v14; // [xsp+Eh] [xbp-52h]
  _BYTE v15[22]; // [xsp+12h] [xbp-4Eh] BYREF

  v3 = objc_retain(a3);
  *(_DWORD *)&v15[3] = 0;
  v12[1] = 0;
  *(_QWORD *)&v15[14] = 0;
  *(_QWORD *)&v15[7] = 0;
  v12[0] = (unsigned __int8)objc_msgSend(v3, "protocolType");
  v13 = bswap32((unsigned int)((double)time(0) / 60.0));
  v14 = bswap32((unsigned int)objc_msgSend(v3, "sessionId"));
  *(_DWORD *)v15 = bswap32((unsigned int)objc_msgSend(v3, "seq"));
  if ( (unsigned int)objc_msgSend(v3, "protocolType") == 2
    || (unsigned int)objc_msgSend(v3, "protocolType") == 3
    || (unsigned int)objc_msgSend(v3, "protocolType") == 4
    || (unsigned int)objc_msgSend(v3, "protocolType") == 5 )
  {
    v4 = &v15[7];
    v5 = &v15[5];
    v6 = &v15[4];
    v7 = (unsigned __int8)objc_msgSend(v3, "statusCode");
  }
  else
  {
    v4 = &v15[14];
    v5 = &v15[12];
    v6 = &v15[11];
    *(_DWORD *)&v15[4] = bswap32((unsigned int)objc_msgSend(v3, "unAckSeq"));
    *(_WORD *)&v15[8] = __rev16((unsigned int)objc_msgSend(v3, "windowSize"));
    v15[10] = (unsigned __int8)objc_msgSend(v3, "fragment");
    v7 = (unsigned __int8)objc_msgSend(v3, "prefixLen");
  }
  *v6 = v7;
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "payload"));
  v9 = bswap32((unsigned int)objc_msgSend(v8, "length")) >> 16;
  objc_release(v8);
  *(_WORD *)v5 = v9;
  *v4 = (unsigned __int8)objc_msgSend(v3, "suffixLen");
  v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v12, 32));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v10);
}