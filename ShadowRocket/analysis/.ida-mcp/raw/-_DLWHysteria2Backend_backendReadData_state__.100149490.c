// -[DLWHysteria2Backend backendReadData:state:] @ 0x100149490 size=0x8c0
id __cdecl -[DLWHysteria2Backend backendReadData:state:](DLWHysteria2Backend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  unsigned __int8 *v7; // x22
  char *v8; // x0
  __int64 v9; // x1
  char *v10; // x23
  DLWLogger *v11; // x21
  DLWServer *v12; // x20
  NSNumber *v13; // x22
  DLWServer *v14; // x0
  NSData *v15; // x0
  NSMutableData *v16; // x22
  DLWHysteriaUvarintParser *v17; // x0
  DLWHysteriaUvarintParser *uvarint; // x8
  unsigned int v19; // w25
  int v20; // w0
  DLWHysteriaUvarintParser *v21; // x0
  unsigned __int64 length; // x25
  NSString *v23; // x26
  NSString *v24; // x26
  NSString *v25; // x27
  DLWHysteriaUvarintParser *v26; // x8
  DLWHysteriaUvarintParser *v27; // x0
  DLWHysteriaUvarintParser *v28; // x8
  __int64 offset; // x10
  size_t v30; // x26
  DLWHysteriaUvarintParser *v31; // x25
  DLWHysteriaUvarintParser *v32; // x0
  void *v33; // x0
  __int64 v34; // x26
  char *v35; // x21
  char *v36; // x2
  char *v37; // x3
  DLWServer *v38; // x22
  NSString *v39; // x23
  DLWHysteriaUvarintParser *v40; // x0
  DLWLogger *v42; // x21
  DLWServer *v43; // x22
  NSString *v44; // x23
  DLWHysteriaUvarintParser *v45; // x0
  __int64 status; // x25
  NSString *v47; // x24
  NSMutableDictionary *v48; // x22
  NSMutableDictionary *v49; // x22
  char *v50; // x23
  char *v51; // x24
  unsigned __int8 v52; // w27
  NSMutableDictionary *v53; // x24
  NSNumber *v54; // x25
  void *v55; // x23
  DLWHysteriaUvarintParser *v56; // x0
  __int64 v57; // [xsp+30h] [xbp-60h] BYREF
  unsigned __int8 v58; // [xsp+38h] [xbp-58h] BYREF
  unsigned __int8 v59; // [xsp+39h] [xbp-57h] BYREF
  unsigned __int16 v60; // [xsp+3Ah] [xbp-56h] BYREF
  unsigned int v61; // [xsp+3Ch] [xbp-54h] BYREF

  v6 = objc_retain(a3);
  if ( (-[DLWBackend flags](self, "flags") & 2) != 0 )
  {
    if ( !-[DLWBackend isDatagram](self, "isDatagram") )
    {
      v15 = (NSData *)objc_retain(v6);
LABEL_11:
      v16 = (NSMutableData *)v15;
      goto LABEL_53;
    }
    if ( (unsigned __int64)objc_msgSend(v6, "length") > 8 )
    {
      v61 = 0;
      objc_msgSend(v6, "getBytes:range:", &v61, 0, 4);
      v61 = bswap32(v61);
      if ( v61 != self->super.sessionId )
      {
        *a4 = 2;
        if ( byte_100804E10 != 1 )
          goto LABEL_52;
        v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v38 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v39 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v38, "uuid"));
        -[DLWLogger log:format:](
          v11,
          "log:format:",
          0,
          CFSTR("backend hysteria2 <%@> udp message error => dismatch session id => server => %u, local => %u"),
          v39,
          v61,
          self->super.sessionId);
        objc_release(v39);
        v14 = v38;
LABEL_50:
        objc_release(v14);
        v40 = (DLWHysteriaUvarintParser *)v11;
        goto LABEL_51;
      }
      v60 = 0;
      objc_msgSend(v6, "getBytes:range:", &v60, 4, 2);
      v60 = bswap32(v60) >> 16;
      v59 = 0;
      objc_msgSend(v6, "getBytes:range:", &v59, 6, 1);
      v58 = 0;
      objc_msgSend(v6, "getBytes:range:", &v58, 7, 1);
      if ( v58 <= (unsigned int)v59 )
      {
        *a4 = 2;
        if ( byte_100804E10 != 1 )
          goto LABEL_52;
        v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
        -[DLWLogger log:format:](
          v11,
          "log:format:",
          0,
          CFSTR("backend hysteria2 <%@> udp message error => frag_count <= frag_id"),
          v13);
      }
      else
      {
        v57 = 0;
        v33 = objc_msgSend(v6, "getUVarint:offset:", &v57, 8);
        if ( v57 )
        {
          v34 = (__int64)v33 + v57 + 8;
          v35 = (char *)objc_msgSend(v6, "length") - v34;
          if ( v58 == 1 )
          {
            v36 = (char *)objc_msgSend(objc_retainAutorelease(v6), "bytes") + v34;
            v37 = v35;
LABEL_74:
            v15 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v36, v37));
            goto LABEL_11;
          }
          if ( self->super.messageId != v60 )
          {
            self->super.messageId = v60;
            self->super.length.message = 0;
            v48 = objc_retainAutoreleasedReturnValue(
                    +[NSMutableDictionary dictionaryWithCapacity:](
                      &OBJC_CLASS___NSMutableDictionary,
                      "dictionaryWithCapacity:"));
            -[DLWHysteriaBackend setFrags:](self, "setFrags:", v48);
            objc_release(v48);
          }
          self->super.length.message += (unsigned __int16)v35;
          v49 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaBackend frags](self, "frags"));
          v50 = (char *)-[NSMutableDictionary count](v49, "count") + 1;
          v51 = (char *)v58;
          objc_release(v49);
          if ( v50 == v51 )
          {
            v16 = objc_retainAutoreleasedReturnValue(
                    +[NSMutableData dataWithCapacity:](
                      &OBJC_CLASS___NSMutableData,
                      "dataWithCapacity:",
                      self->super.length.message));
            if ( v58 )
            {
              v52 = 0;
              do
              {
                v53 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaBackend frags](self, "frags"));
                v54 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v52));
                v55 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v53, "objectForKeyedSubscript:", v54));
                objc_release(v54);
                objc_release(v53);
                if ( v55 )
                  -[NSMutableData appendData:](v16, "appendData:", v55);
                else
                  -[NSMutableData appendBytes:length:](
                    v16,
                    "appendBytes:length:",
                    (char *)objc_msgSend(objc_retainAutorelease(v6), "bytes") + v34,
                    v35);
                objc_release(v55);
                ++v52;
              }
              while ( v58 > (unsigned int)v52 );
            }
            self->super.length.message = 0;
            -[DLWHysteriaBackend setFrags:](self, "setFrags:", 0);
            self->super.messageId = 0;
            goto LABEL_53;
          }
          v11 = objc_retainAutoreleasedReturnValue(
                  +[NSData dataWithBytes:length:](
                    &OBJC_CLASS___NSData,
                    "dataWithBytes:length:",
                    (char *)objc_msgSend(objc_retainAutorelease(v6), "bytes") + v34,
                    v35));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaBackend frags](self, "frags"));
          v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v59));
          -[DLWServer setObject:forKeyedSubscript:](v12, "setObject:forKeyedSubscript:", v11, v13);
        }
        else
        {
          *a4 = 2;
          if ( byte_100804E10 != 1 )
            goto LABEL_52;
          v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
          -[DLWLogger log:format:](
            v11,
            "log:format:",
            0,
            CFSTR("backend hysteria2 <%@> udp message error => plen == 0"),
            v13);
        }
      }
    }
    else
    {
      *a4 = 2;
      if ( byte_100804E10 != 1 )
        goto LABEL_52;
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
      -[DLWLogger log:format:](
        v11,
        "log:format:",
        0,
        CFSTR("backend hysteria2 <%@> udp message error => too small"),
        v13);
    }
    objc_release(v13);
    v14 = v12;
    goto LABEL_50;
  }
  *a4 = 0;
  v7 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v8 = (char *)objc_msgSend(v6, "length");
  v10 = v8;
  if ( self->uvarint )
  {
    if ( v8 )
      goto LABEL_13;
    goto LABEL_52;
  }
  v17 = (DLWHysteriaUvarintParser *)objc_opt_new(&OBJC_CLASS___DLWHysteriaUvarintParser, v9);
  uvarint = self->uvarint;
  self->uvarint = v17;
  objc_release(uvarint);
  if ( !v10 )
    goto LABEL_52;
  while ( 1 )
  {
LABEL_13:
    while ( 1 )
    {
      v19 = *v7;
      v20 = -[DLWHysteriaUvarintParser state](self->uvarint, "state");
      if ( v20 > 1 )
        break;
      if ( v20 )
      {
        if ( v20 == 1 )
        {
          self->uvarint->size = 1 << (v19 >> 6);
          self->uvarint->offset = 0;
          self->uvarint->length = 0;
          -[DLWHysteriaUvarintParser setState:](self->uvarint, "setState:", 2);
LABEL_29:
          v28 = self->uvarint;
          offset = v28->offset;
          if ( (unsigned __int64)v10 >= (unsigned __int64)v28->size - offset )
            v30 = v28->size - offset;
          else
            v30 = (size_t)v10;
          memcpy(&v28->buffer[offset], v7, v30);
          self->uvarint->offset += v30;
          v31 = self->uvarint;
          if ( v31->offset == v31->size )
          {
            v31->length = sub_100148158();
            v32 = self->uvarint;
            if ( v32->status && v32->length && !v32->count )
            {
              -[DLWHysteriaUvarintParser setMessage:](v32, "setMessage:", &stru_100735290);
              v32 = self->uvarint;
            }
            -[DLWHysteriaUvarintParser setState:](v32, "setState:", 3);
          }
          v7 += v30;
          v10 -= v30;
        }
LABEL_39:
        if ( !v10 )
          goto LABEL_52;
      }
      else
      {
        self->uvarint->status = v19;
        -[DLWHysteriaUvarintParser setState:](self->uvarint, "setState:", 1);
        ++v7;
        if ( !--v10 )
          goto LABEL_52;
      }
    }
    if ( v20 == 2 )
      goto LABEL_29;
    if ( v20 != 3 )
      goto LABEL_39;
    v21 = self->uvarint;
    if ( v21->length >= (unsigned __int64)v10 )
      length = (unsigned __int64)v10;
    else
      length = v21->length;
    if ( !v21->count )
    {
      v23 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaUvarintParser message](v21, "message"));
      objc_release(v23);
      v21 = self->uvarint;
      if ( v23 )
      {
        v24 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaUvarintParser message](v21, "message"));
        v25 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingFormat:](v24, "stringByAppendingFormat:", CFSTR("%.*s"), length, v7));
        -[DLWHysteriaUvarintParser setMessage:](self->uvarint, "setMessage:", v25);
        objc_release(v25);
        objc_release(v24);
        v21 = self->uvarint;
      }
    }
    v21->length -= length;
    v7 += length;
    v10 -= length;
    v26 = self->uvarint;
    if ( v26->length )
      goto LABEL_39;
    ++v26->count;
    v27 = self->uvarint;
    if ( v27->count != 1 )
      break;
    -[DLWHysteriaUvarintParser setState:](v27, "setState:", 1);
    if ( !v10 )
      goto LABEL_52;
  }
  if ( !v27->status )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
    v56 = self->uvarint;
    self->uvarint = 0;
    objc_release(v56);
    if ( !v10 )
      goto LABEL_52;
    v36 = (char *)v7;
    v37 = v10;
    goto LABEL_74;
  }
  *a4 = 2;
  if ( byte_100804E10 == 1 )
  {
    v42 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v43 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v44 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v43, "uuid"));
    v45 = self->uvarint;
    status = v45->status;
    v47 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaUvarintParser message](v45, "message"));
    -[DLWLogger log:format:](
      v42,
      "log:format:",
      0,
      CFSTR("backend hysteria2 <%@> server response status => %u error => %@"),
      v44,
      status,
      v47);
    objc_release(v47);
    objc_release(v44);
    objc_release(v43);
    objc_release(v42);
  }
  v40 = self->uvarint;
  self->uvarint = 0;
LABEL_51:
  objc_release(v40);
LABEL_52:
  v16 = 0;
LABEL_53:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v16);
}