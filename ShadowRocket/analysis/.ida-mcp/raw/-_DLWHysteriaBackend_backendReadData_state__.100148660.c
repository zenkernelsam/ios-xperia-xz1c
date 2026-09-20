// -[DLWHysteriaBackend backendReadData:state:] @ 0x100148660 size=0x878
id __cdecl -[DLWHysteriaBackend backendReadData:state:](DLWHysteriaBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  NSMutableData *v6; // x19
  DLWLogger *v7; // x22
  DLWServer *v8; // x20
  NSString *v9; // x23
  NSMutableData *v10; // x23
  DLWLogger *v11; // x21
  DLWServer *v12; // x20
  NSString *v13; // x22
  __int64 v14; // x8
  NSMutableData *v15; // x0
  __int64 v16; // x8
  __int64 v17; // x22
  __int64 v18; // x8
  __int64 v19; // x22
  NSMutableData *v20; // x20
  DLWLogger *v21; // x22
  DLWServer *v22; // x23
  DLWServer *v23; // x0
  DLWServer *v24; // x20
  NSString *v25; // x23
  void *v26; // x0
  NSMutableDictionary *v28; // x21
  NSMutableDictionary *v29; // x21
  char *v30; // x24
  char *v31; // x25
  unsigned __int8 v32; // w27
  NSMutableDictionary *v33; // x24
  NSNumber *v34; // x25
  void *v35; // x21
  char *v36; // x0
  NSMutableData *v37; // x21
  NSMutableDictionary *v38; // x19
  NSNumber *v39; // x20
  unsigned __int16 v40; // [xsp+22h] [xbp-5Eh] BYREF
  unsigned __int8 v41; // [xsp+24h] [xbp-5Ch] BYREF
  unsigned __int8 v42; // [xsp+25h] [xbp-5Bh] BYREF
  unsigned __int16 v43; // [xsp+26h] [xbp-5Ah] BYREF
  unsigned __int16 v44; // [xsp+28h] [xbp-58h] BYREF
  unsigned __int16 v45; // [xsp+2Ah] [xbp-56h] BYREF
  unsigned int v46; // [xsp+2Ch] [xbp-54h] BYREF

  v6 = (NSMutableData *)objc_retain(a3);
  if ( (-[DLWBackend flags](self, "flags") & 2) == 0 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
    if ( -[NSMutableData length](v6, "length") <= 6 )
    {
      if ( byte_100804E10 == 1 )
      {
        v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v8, "uuid"));
        -[DLWLogger log:format:](
          v7,
          "log:format:",
          0,
          CFSTR("backend hysteria <%@> server response error => invalid response"),
          v9);
        objc_release(v9);
        objc_release(v8);
        objc_release(v7);
      }
      v10 = 0;
      *a4 = 2;
      goto LABEL_35;
    }
    LOBYTE(v44) = 0;
    -[NSMutableData getBytes:length:](v6, "getBytes:length:", &v44, 1);
    if ( (_BYTE)v44 )
    {
      v46 = 0;
      -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v46, 1, 4);
      self->sessionId = bswap32(v46);
      v45 = 0;
      -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v45, 5, 2);
      v14 = bswap32(v45) >> 16;
      v45 = v14;
      if ( v14 + 7 == -[NSMutableData length](v6, "length") )
      {
        *a4 = 4;
        goto LABEL_34;
      }
      *a4 = 2;
      if ( byte_100804E10 != 1 )
        goto LABEL_34;
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
      -[DLWLogger log:format:](
        v11,
        "log:format:",
        0,
        CFSTR("backend hysteria <%@> server response error => invalid length"),
        v13);
      goto LABEL_31;
    }
    *a4 = 2;
    if ( -[NSMutableData length](v6, "length") < 8 )
      v11 = (DLWLogger *)CFSTR("none");
    else
      v11 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("%.*s"),
                (unsigned int)-[NSMutableData length](v6, "length") - 7,
                (char *)-[NSMutableData bytes](objc_retainAutorelease(v6), "bytes") + 7));
    if ( byte_100804E10 != 1 )
      goto LABEL_33;
    v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v25 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v24, "uuid"));
    -[DLWLogger log:format:](
      v21,
      "log:format:",
      0,
      CFSTR("backend hysteria <%@> server response error => %@"),
      v25,
      v11);
    objc_release(v25);
    v23 = v24;
LABEL_28:
    objc_release(v23);
    v26 = v21;
LABEL_32:
    objc_release(v26);
LABEL_33:
    objc_release(v11);
    goto LABEL_34;
  }
  if ( !-[DLWBackend isDatagram](self, "isDatagram") )
  {
    v15 = v6;
LABEL_14:
    v6 = objc_retain(v15);
    v10 = v6;
    goto LABEL_35;
  }
  if ( -[NSMutableData length](v6, "length") <= 9 )
  {
    *a4 = 2;
    if ( byte_100804E10 != 1 )
    {
LABEL_34:
      v10 = 0;
      goto LABEL_35;
    }
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
    -[DLWLogger log:format:](
      v11,
      "log:format:",
      0,
      CFSTR("backend hysteria <%@> udp message error => invalid response"),
      v13);
    goto LABEL_31;
  }
  v46 = 0;
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v46, 0, 4);
  v46 = bswap32(v46);
  if ( v46 != self->sessionId )
  {
    *a4 = 2;
    if ( byte_100804E10 != 1 )
      goto LABEL_34;
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWLogger uuid](v21, "uuid"));
    -[DLWLogger log:format:](
      v11,
      "log:format:",
      0,
      CFSTR("backend hysteria <%@> udp message error => dismatch session id => server => %u, local => %u"),
      v22,
      v46,
      self->sessionId);
    v23 = v22;
    goto LABEL_28;
  }
  v45 = 0;
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v45, 4, 2);
  v16 = bswap32(v45) >> 16;
  v45 = v16;
  v44 = 0;
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v44, v16 + 6, 2);
  v44 = bswap32(v44) >> 16;
  v43 = 0;
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v43, v45 + 8LL, 2);
  v43 = bswap32(v43) >> 16;
  v42 = 0;
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v42, v45 + 10LL, 1);
  v41 = 0;
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v41, v45 + 11LL, 1);
  v17 = v45;
  v40 = 0;
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v40, v45 + 12LL, 2);
  v18 = bswap32(v40) >> 16;
  v40 = v18;
  v19 = v17 + 14;
  if ( v19 + v18 != -[NSMutableData length](v6, "length") )
  {
    *a4 = 2;
    if ( byte_100804E10 != 1 )
      goto LABEL_34;
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
    -[DLWLogger log:format:](
      v11,
      "log:format:",
      0,
      CFSTR("backend hysteria <%@> udp message error => invalid length"),
      v13);
    goto LABEL_31;
  }
  *a4 = 0;
  if ( v41 <= 1u )
  {
    v20 = objc_retainAutoreleasedReturnValue(-[NSMutableData subdataWithRange:](v6, "subdataWithRange:", v19, v40));
    objc_release(v6);
    v15 = v20;
    goto LABEL_14;
  }
  if ( v41 <= (unsigned int)v42 )
  {
    *a4 = 2;
    if ( byte_100804E10 != 1 )
      goto LABEL_34;
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
    -[DLWLogger log:format:](
      v11,
      "log:format:",
      0,
      CFSTR("backend hysteria <%@> udp message error => frag_count <= frag_id"),
      v13);
LABEL_31:
    objc_release(v13);
    v26 = v12;
    goto LABEL_32;
  }
  if ( self->messageId != v43 )
  {
    self->messageId = v43;
    self->length.message = 0;
    v28 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionaryWithCapacity:](&OBJC_CLASS___NSMutableDictionary, "dictionaryWithCapacity:"));
    -[DLWHysteriaBackend setFrags:](self, "setFrags:", v28);
    objc_release(v28);
  }
  self->length.message += v40;
  v29 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaBackend frags](self, "frags"));
  v30 = (char *)-[NSMutableDictionary count](v29, "count") + 1;
  v31 = (char *)v41;
  objc_release(v29);
  if ( v30 == v31 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", self->length.message));
    if ( v41 )
    {
      v32 = 0;
      do
      {
        v33 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaBackend frags](self, "frags"));
        v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v32));
        v35 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v33, "objectForKeyedSubscript:", v34));
        objc_release(v34);
        objc_release(v33);
        if ( v35 )
        {
          -[NSMutableData appendData:](v10, "appendData:", v35);
        }
        else
        {
          v36 = (char *)-[NSMutableData bytes](objc_retainAutorelease(v6), "bytes");
          -[NSMutableData appendBytes:length:](v10, "appendBytes:length:", &v36[v19], v40);
        }
        objc_release(v35);
        ++v32;
      }
      while ( v41 > (unsigned int)v32 );
    }
    -[DLWHysteriaBackend setFrags:](self, "setFrags:", 0);
    self->messageId = 0;
  }
  else
  {
    v37 = objc_retainAutoreleasedReturnValue(-[NSMutableData subdataWithRange:](v6, "subdataWithRange:", v19, v40));
    objc_release(v6);
    v38 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaBackend frags](self, "frags"));
    v39 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v42));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v38, "setObject:forKeyedSubscript:", v37, v39);
    objc_release(v39);
    objc_release(v38);
    v10 = 0;
    v6 = v37;
  }
LABEL_35:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}