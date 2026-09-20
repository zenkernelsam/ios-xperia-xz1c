// -[DLWMieruSession parseDatagramSegment:] @ 0x10009f3b0 size=0x4c8
void __cdecl -[DLWMieruSession parseDatagramSegment:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int64 v5; // x23
  DLWLogger *v6; // x21
  NSString *v7; // x20
  DLWLogger *v8; // x0
  char *v9; // x24
  DLWMieruCipher *v10; // x22
  unsigned __int8 v11; // w25
  const char *v12; // x1
  __int64 v13; // x25
  void *v14; // x26
  __int64 v15; // x26
  NSData *v16; // x22
  NSData *v17; // x24
  DLWMieruCipher *v18; // x26
  NSData *v19; // x25
  DLWLogger *v20; // x23
  DLWLogger *v21; // x22
  NSString *v22; // x20
  void *v23; // x23
  NSString *v24; // x20
  DLWLogger *v25; // x21
  NSString *v26; // x20
  void *v27; // x25
  __int64 v28; // [xsp+8h] [xbp-D8h]
  __int64 v29; // [xsp+10h] [xbp-D0h]
  __int128 v30; // [xsp+20h] [xbp-C0h] BYREF
  __int64 v31; // [xsp+30h] [xbp-B0h]
  id v32; // [xsp+38h] [xbp-A8h] BYREF
  __int128 v33; // [xsp+40h] [xbp-A0h] BYREF
  __int64 v34; // [xsp+50h] [xbp-90h]
  id v35; // [xsp+58h] [xbp-88h] BYREF
  _OWORD v36[2]; // [xsp+60h] [xbp-80h] BYREF

  v4 = objc_retain(a3);
  v5 = -[DLWMieruSession expectedMetadataLength](self, "expectedMetadataLength");
  if ( (unsigned __int64)objc_msgSend(v4, "length") >= v5 )
  {
    v9 = (char *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
    memset(v36, 0, sizeof(v36));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession recvCipher](self, "recvCipher"));
    v35 = 0;
    v11 = -[DLWMieruCipher decryptBytes:length:intoBuffer:bufferLength:advanceState:error:](
            v10,
            "decryptBytes:length:intoBuffer:bufferLength:advanceState:error:",
            v9,
            v5,
            v36,
            32,
            1,
            &v35);
    v6 = (DLWLogger *)objc_retain(v35);
    objc_release(v10);
    if ( (v11 & 1) == 0 )
    {
      if ( byte_100804E10 != 1 )
      {
LABEL_23:
        objc_release(v6);
        goto LABEL_24;
      }
      v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWLogger localizedDescription](v6, "localizedDescription"));
      -[DLWLogger log:format:](
        v21,
        "log:format:",
        3,
        CFSTR("mieru session <%@> drop udp packet, decrypt metadata failed => %@"),
        v22,
        v23);
      objc_release(v23);
      objc_release(v22);
      v8 = v21;
LABEL_15:
      objc_release(v8);
      goto LABEL_23;
    }
    objc_msgSend_parseMetadataBytes_length_(&v33, self, v12, v36, 32);
    if ( (v33 & 1) != 0 )
    {
      if ( WORD2(v34) )
        v13 = WORD2(v34) + 16LL;
      else
        v13 = 0;
      v14 = (void *)(v5 + BYTE3(v34) + BYTE6(v34) + v13);
      if ( v14 == objc_msgSend(v4, "length") )
      {
        if ( WORD2(v34) )
        {
          v15 = BYTE3(v34);
          v16 = objc_retainAutoreleasedReturnValue(
                  +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                    &OBJC_CLASS___NSData,
                    "dataWithBytesNoCopy:length:freeWhenDone:",
                    v9,
                    24,
                    0));
          v17 = objc_retainAutoreleasedReturnValue(
                  +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                    &OBJC_CLASS___NSData,
                    "dataWithBytesNoCopy:length:freeWhenDone:",
                    &v9[v5 + v15],
                    v13,
                    0));
          v18 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession recvCipher](self, "recvCipher"));
          v32 = v6;
          v19 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWMieruCipher decrypt:nonce:error:](v18, "decrypt:nonce:error:", v17, v16, &v32));
          v20 = (DLWLogger *)objc_retain(v32);
          objc_release(v6);
          objc_release(v18);
          if ( v19 )
          {
            objc_release(v17);
            objc_release(v16);
            v30 = v33;
            v31 = v34;
            -[DLWMieruSession dispatchParsedMeta:payload:](self, "dispatchParsedMeta:payload:", &v30, v19);
            v16 = v19;
          }
          else
          {
            if ( byte_100804E10 == 1 )
            {
              v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v26 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
              v27 = objc_retainAutoreleasedReturnValue(-[DLWLogger localizedDescription](v20, "localizedDescription"));
              -[DLWLogger log:format:](
                v25,
                "log:format:",
                3,
                CFSTR("mieru session <%@> drop udp packet, decrypt payload failed => %@"),
                v26,
                v27);
              objc_release(v27);
              objc_release(v26);
              objc_release(v25);
            }
            objc_release(v17);
          }
          goto LABEL_22;
        }
        v16 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
        v30 = v33;
        v31 = v34;
        -[DLWMieruSession dispatchParsedMeta:payload:](self, "dispatchParsedMeta:payload:", &v30, v16);
LABEL_21:
        v20 = v6;
LABEL_22:
        objc_release(v16);
        v6 = v20;
        goto LABEL_23;
      }
      if ( byte_100804E10 != 1 )
        goto LABEL_23;
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v24 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[NSData log:format:](
        v16,
        "log:format:",
        3,
        CFSTR("mieru session <%@> drop invalid udp packet length => %lu/%lu"),
        v24,
        objc_msgSend(v4, "length"),
        v14);
    }
    else
    {
      if ( byte_100804E10 != 1 )
        goto LABEL_23;
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v24 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[NSData log:format:](
        v16,
        "log:format:",
        3,
        CFSTR("mieru session <%@> drop udp packet, invalid metadata"),
        v24,
        v28,
        v29);
    }
    objc_release(v24);
    goto LABEL_21;
  }
  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v6,
      "log:format:",
      3,
      CFSTR("mieru session <%@> drop short udp packet => %lu"),
      v7,
      objc_msgSend(v4, "length"));
    v8 = (DLWLogger *)v7;
    goto LABEL_15;
  }
LABEL_24:
  objc_release(v4);
}