// -[DLWMieruSession serializeDatagramSegment:] @ 0x10009e5fc size=0x3d0
id __cdecl -[DLWMieruSession serializeDatagramSegment:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x28
  DLWMieruCipher *v6; // x22
  id v7; // x21
  DLWMieruCipher *v8; // x23
  id v9; // x24
  id v10; // x22
  NSMutableData *v11; // x23
  char *v12; // x26
  void *v13; // x26
  void *v14; // x27
  id v15; // x26
  DLWMieruCipher *v16; // x28
  void *v17; // x20
  id v18; // x27
  id v19; // x24
  char *v20; // x20
  NSMutableData *v21; // x25
  NSString *v22; // x25
  void *v23; // x26
  DLWLogger *v24; // x20
  NSString *v25; // x24
  void *v26; // x25
  void *v28; // [xsp+18h] [xbp-68h]
  id v29; // [xsp+20h] [xbp-60h] BYREF
  id v30; // [xsp+28h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession marshalSegmentMetadata:](self, "marshalSegmentMetadata:", v4));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession sendCipher](self, "sendCipher"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher randomNonce](v6, "randomNonce"));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession sendCipher](self, "sendCipher"));
  v30 = 0;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher encrypt:nonce:error:](v8, "encrypt:nonce:error:", v5, v7, &v30));
  v10 = objc_retain(v30);
  objc_release(v8);
  if ( v9 )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithData:](&OBJC_CLASS___NSMutableData, "dataWithData:", v7));
    -[NSMutableData appendData:](v11, "appendData:", v9);
    if ( (unsigned int)objc_msgSend(v4, "prefixLen") )
    {
      v12 = -[NSMutableData length](v11, "length");
      -[NSMutableData increaseLengthBy:](v11, "increaseLengthBy:", (unsigned int)objc_msgSend(v4, "prefixLen"));
      arc4random_buf(
        &v12[(_QWORD)-[NSMutableData mutableBytes](objc_retainAutorelease(v11), "mutableBytes")],
        (unsigned int)objc_msgSend(v4, "prefixLen"));
    }
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "payload"));
    v14 = objc_msgSend(v13, "length");
    objc_release(v13);
    if ( v14 )
    {
      v28 = v9;
      v15 = v5;
      v16 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession sendCipher](self, "sendCipher"));
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "payload"));
      v29 = v10;
      v18 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher encrypt:nonce:error:](v16, "encrypt:nonce:error:", v17, v7, &v29));
      v19 = objc_retain(v29);
      objc_release(v10);
      objc_release(v17);
      objc_release(v16);
      if ( !v18 )
      {
        v10 = v19;
        v5 = v15;
        if ( byte_100804E10 == 1 )
        {
          v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "localizedDescription"));
          -[DLWLogger log:format:](
            v24,
            "log:format:",
            3,
            CFSTR("mieru session <%@> encrypt udp payload failed => %@"),
            v25,
            v26);
          objc_release(v26);
          objc_release(v25);
          objc_release(v24);
        }
        v21 = 0;
        v9 = v28;
        goto LABEL_16;
      }
      -[NSMutableData appendData:](v11, "appendData:", v18);
      objc_release(v18);
      v10 = v19;
      v5 = v15;
      v9 = v28;
    }
    if ( (unsigned int)objc_msgSend(v4, "suffixLen") )
    {
      v20 = -[NSMutableData length](v11, "length");
      -[NSMutableData increaseLengthBy:](v11, "increaseLengthBy:", (unsigned int)objc_msgSend(v4, "suffixLen"));
      arc4random_buf(
        &v20[(_QWORD)-[NSMutableData mutableBytes](objc_retainAutorelease(v11), "mutableBytes")],
        (unsigned int)objc_msgSend(v4, "suffixLen"));
    }
    v11 = objc_retain(v11);
    v21 = v11;
LABEL_16:
    objc_release(v11);
    goto LABEL_17;
  }
  if ( byte_100804E10 == 1 )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "localizedDescription"));
    -[NSMutableData log:format:](
      v11,
      "log:format:",
      3,
      CFSTR("mieru session <%@> encrypt udp metadata failed => %@"),
      v22,
      v23);
    objc_release(v23);
    objc_release(v22);
    v21 = 0;
    goto LABEL_16;
  }
  v21 = 0;
LABEL_17:
  objc_release(v9);
  objc_release(v10);
  objc_release(v7);
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v21);
}