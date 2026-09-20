// -[DLWMieruSession serializeSegment:] @ 0x10009e260 size=0x39c
id __cdecl -[DLWMieruSession serializeSegment:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x24
  id v6; // x20
  DLWMieruCipher *v7; // x22
  id v8; // x21
  id v9; // x23
  NSMutableData *v10; // x22
  char *v11; // x25
  void *v12; // x25
  void *v13; // x26
  DLWMieruCipher *v14; // x27
  void *v15; // x28
  id v16; // x26
  id v17; // x25
  char *v18; // x24
  NSString *v19; // x24
  void *v20; // x25
  DLWLogger *v21; // x23
  NSString *v22; // x24
  void *v23; // x26
  id v25; // [xsp+10h] [xbp-60h] BYREF
  id v26; // [xsp+18h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  if ( !-[DLWMieruSession udpTransport](self, "udpTransport") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession marshalSegmentMetadata:](self, "marshalSegmentMetadata:", v4));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession sendCipher](self, "sendCipher"));
    v26 = 0;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher encrypt:error:](v7, "encrypt:error:", v6, &v26));
    v9 = objc_retain(v26);
    objc_release(v7);
    if ( v8 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithData:](&OBJC_CLASS___NSMutableData, "dataWithData:", v8));
      if ( (unsigned int)objc_msgSend(v4, "prefixLen") )
      {
        v11 = -[NSMutableData length](v10, "length");
        -[NSMutableData increaseLengthBy:](v10, "increaseLengthBy:", (unsigned int)objc_msgSend(v4, "prefixLen"));
        arc4random_buf(
          &v11[(_QWORD)-[NSMutableData mutableBytes](objc_retainAutorelease(v10), "mutableBytes")],
          (unsigned int)objc_msgSend(v4, "prefixLen"));
      }
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "payload"));
      v13 = objc_msgSend(v12, "length");
      objc_release(v12);
      if ( v13 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession sendCipher](self, "sendCipher"));
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "payload"));
        v25 = v9;
        v16 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher encrypt:error:](v14, "encrypt:error:", v15, &v25));
        v17 = objc_retain(v25);
        objc_release(v9);
        objc_release(v15);
        objc_release(v14);
        if ( !v16 )
        {
          if ( byte_100804E10 == 1 )
          {
            v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
            v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "localizedDescription"));
            -[DLWLogger log:format:](
              v21,
              "log:format:",
              3,
              CFSTR("mieru session <%@> encrypt payload failed => %@"),
              v22,
              v23);
            objc_release(v23);
            objc_release(v22);
            objc_release(v21);
          }
          v5 = 0;
          v9 = v17;
          goto LABEL_18;
        }
        -[NSMutableData appendData:](v10, "appendData:", v16);
        objc_release(v16);
        v9 = v17;
      }
      if ( (unsigned int)objc_msgSend(v4, "suffixLen") )
      {
        v18 = -[NSMutableData length](v10, "length");
        -[NSMutableData increaseLengthBy:](v10, "increaseLengthBy:", (unsigned int)objc_msgSend(v4, "suffixLen"));
        arc4random_buf(
          &v18[(_QWORD)-[NSMutableData mutableBytes](objc_retainAutorelease(v10), "mutableBytes")],
          (unsigned int)objc_msgSend(v4, "suffixLen"));
      }
      v10 = objc_retain(v10);
      v5 = v10;
    }
    else
    {
      if ( byte_100804E10 != 1 )
      {
        v5 = 0;
LABEL_19:
        objc_release(v8);
        objc_release(v9);
        objc_release(v6);
        goto LABEL_20;
      }
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "localizedDescription"));
      -[NSMutableData log:format:](
        v10,
        "log:format:",
        3,
        CFSTR("mieru session <%@> encrypt metadata failed => %@"),
        v19,
        v20);
      objc_release(v20);
      objc_release(v19);
      v5 = 0;
    }
LABEL_18:
    objc_release(v10);
    goto LABEL_19;
  }
  v5 = (NSMutableData *)objc_retainAutoreleasedReturnValue(-[DLWMieruSession serializeDatagramSegment:](self, "serializeDatagramSegment:", v4));
LABEL_20:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}