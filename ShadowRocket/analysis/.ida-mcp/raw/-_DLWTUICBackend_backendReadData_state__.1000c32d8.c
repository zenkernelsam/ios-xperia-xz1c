// -[DLWTUICBackend backendReadData:state:] @ 0x1000c32d8 size=0x4b8
id __cdecl -[DLWTUICBackend backendReadData:state:](DLWTUICBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  NSMutableData *v6; // x19
  NSMutableData *v7; // x20
  NSMutableData *v8; // x0
  NSMutableData *v9; // x0
  __int64 v11; // x20
  DLWBackendAddress *v12; // x22
  wa_address_s *v13; // x21
  __int64 v14; // x22
  void *v15; // x0
  unsigned __int64 v16; // x3
  NSMutableData *v17; // x0
  __int64 v18; // x2
  unsigned __int64 v19; // x21
  NSMutableData *v20; // x20
  NSMutableDictionary *v21; // x23
  NSMutableDictionary *v22; // x23
  NSMutableDictionary *v23; // x23
  NSNumber *v24; // x24
  NSMutableDictionary *v25; // x22
  void *v26; // x23
  void *v27; // x24
  NSMutableData *v28; // x22
  unsigned __int8 v29; // w28
  NSMutableDictionary *v30; // x24
  NSNumber *v31; // x26
  void *v32; // x23
  unsigned __int64 v33; // x25
  unsigned __int16 v34; // [xsp+8h] [xbp-58h] BYREF
  __int16 v35; // [xsp+Ah] [xbp-56h] BYREF
  unsigned __int8 v36; // [xsp+Ch] [xbp-54h] BYREF
  char v37; // [xsp+Dh] [xbp-53h] BYREF
  unsigned __int16 v38; // [xsp+Eh] [xbp-52h] BYREF

  v6 = (NSMutableData *)objc_retain(a3);
  *a4 = 0;
  if ( !-[DLWBackend isDatagram](self, "isDatagram") )
  {
    v8 = v6;
LABEL_6:
    v9 = objc_retain(v8);
    v6 = v9;
LABEL_8:
    v7 = v9;
    goto LABEL_9;
  }
  if ( !self->version )
  {
    v9 = (NSMutableData *)objc_retainAutoreleasedReturnValue(-[DLWTUICBackend parseJuicityDatagram:](self, "parseJuicityDatagram:", v6));
    goto LABEL_8;
  }
  if ( -[NSMutableData length](v6, "length") < 0xC )
  {
LABEL_4:
    v7 = 0;
    goto LABEL_9;
  }
  if ( self->version == 4 )
  {
    v38 = 0;
    -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v38, 6, 2);
    v38 = bswap32(v38) >> 16;
    v37 = 0;
    -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v37, 8, 1);
    if ( v37 == 1 )
    {
      v11 = 15;
    }
    else if ( v37 == 2 )
    {
      v11 = 27;
    }
    else
    {
      v36 = 0;
      -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v36, 9, 1);
      v11 = v36 + 12LL;
    }
    v19 = v11 + v38;
    if ( v19 > -[NSMutableData length](v6, "length") )
      goto LABEL_4;
    v16 = v38;
    v17 = v6;
    v18 = v11;
    goto LABEL_26;
  }
  v35 = 0;
  v34 = 0;
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", (char *)&v35 + 1, 6, 1);
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v35, 7, 1);
  -[NSMutableData getBytes:range:](v6, "getBytes:range:", &v34, 8, 2);
  v34 = bswap32(v34) >> 16;
  v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v13 = -[DLWBackendAddress address](v12, "address");
  objc_release(v12);
  if ( !(_BYTE)v35 || HIBYTE(v35) == 1 )
    v14 = v13->var6 + 10LL;
  else
    v14 = 11;
  v15 = -[NSMutableData length](v6, "length");
  if ( v15 != (void *)(v14 + v34) )
  {
    -[DLWTUICBackend setPayloads:](self, "setPayloads:", 0);
    goto LABEL_4;
  }
  if ( HIBYTE(v35) == 1 )
  {
    v16 = -[NSMutableData length](v6, "length") - v14;
    v17 = v6;
    v18 = v14;
LABEL_26:
    v20 = objc_retainAutoreleasedReturnValue(-[NSMutableData subdataWithRange:](v17, "subdataWithRange:", v18, v16));
    objc_release(v6);
    v8 = v20;
    goto LABEL_6;
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend payloads](self, "payloads"));
  objc_release(v21);
  if ( !v21 )
  {
    v22 = objc_retainAutoreleasedReturnValue(
            +[NSMutableDictionary dictionaryWithCapacity:](
              &OBJC_CLASS___NSMutableDictionary,
              "dictionaryWithCapacity:",
              HIBYTE(v35)));
    -[DLWTUICBackend setPayloads:](self, "setPayloads:", v22);
    objc_release(v22);
  }
  v23 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend payloads](self, "payloads"));
  v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", (unsigned __int8)v35));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v23, "setObject:forKeyedSubscript:", v6, v24);
  objc_release(v24);
  objc_release(v23);
  -[DLWTUICBackend setMessageLength:](
    self,
    "setMessageLength:",
    (unsigned __int16)(-[DLWTUICBackend messageLength](self, "messageLength")
                     + (unsigned __int16)-[NSMutableData length](v6, "length")
                     - v14));
  v25 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend payloads](self, "payloads"));
  v26 = -[NSMutableDictionary count](v25, "count");
  v27 = (void *)HIBYTE(v35);
  objc_release(v25);
  if ( v26 != v27 )
    goto LABEL_4;
  v28 = objc_retainAutoreleasedReturnValue(
          +[NSMutableData dataWithCapacity:](
            &OBJC_CLASS___NSMutableData,
            "dataWithCapacity:",
            -[DLWTUICBackend messageLength](self, "messageLength")));
  if ( HIBYTE(v35) )
  {
    v29 = 0;
    while ( 1 )
    {
      v30 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend payloads](self, "payloads"));
      v31 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v29));
      v32 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v30, "objectForKeyedSubscript:", v31));
      objc_release(v31);
      objc_release(v30);
      v33 = v29 ? 11LL : v13->var6 + 10LL;
      if ( !v32 || (unsigned __int64)objc_msgSend(v32, "length") <= v33 )
        break;
      -[NSMutableData appendBytes:length:](
        v28,
        "appendBytes:length:",
        (char *)objc_msgSend(objc_retainAutorelease(v32), "bytes") + v33,
        (char *)objc_msgSend(v32, "length") - v33);
      objc_release(v32);
      if ( HIBYTE(v35) <= (unsigned int)++v29 )
        goto LABEL_38;
    }
    -[DLWTUICBackend setPayloads:](self, "setPayloads:", 0);
    -[DLWTUICBackend setMessageLength:](self, "setMessageLength:", 0);
    objc_release(v32);
    v7 = 0;
  }
  else
  {
LABEL_38:
    -[DLWTUICBackend setPayloads:](self, "setPayloads:", 0);
    -[DLWTUICBackend setMessageLength:](self, "setMessageLength:", 0);
    v7 = objc_retain(v28);
  }
  objc_release(v28);
LABEL_9:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v7);
}