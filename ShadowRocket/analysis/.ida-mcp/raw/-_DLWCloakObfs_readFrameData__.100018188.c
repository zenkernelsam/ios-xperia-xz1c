// -[DLWCloakObfs readFrameData:] @ 0x100018188
id __cdecl -[DLWCloakObfs readFrameData:](DLWCloakObfs *self, SEL a2, id a3)
{
  id v4; // x20
  __int64 v5; // x1
  void *v6; // x19
  void *v7; // x22
  char *v8; // x22
  unsigned __int64 v9; // x22
  __int64 v10; // x23
  char *v11; // x22
  NSMutableData *v12; // x22
  void *v13; // x23
  char *v14; // x24
  __int64 v15; // x25
  __int64 v16; // x2
  NSMutableDictionary *v17; // x21
  NSNumber *v18; // x22
  __int64 v20; // [xsp+8h] [xbp-68h] BYREF
  unsigned __int16 v21; // [xsp+16h] [xbp-5Ah] BYREF
  unsigned int v22; // [xsp+18h] [xbp-58h] BYREF
  unsigned __int64 v23; // [xsp+1Ch] [xbp-54h]
  unsigned __int8 v24; // [xsp+24h] [xbp-4Ch]
  unsigned __int8 v25; // [xsp+25h] [xbp-4Bh]

  v4 = objc_retain(a3);
  v6 = (void *)objc_opt_new(&OBJC_CLASS___DLWCloakFrame, v5);
  v21 = 0;
  objc_msgSend(v4, "getBytes:range:", &v21, 3, 2);
  v21 = bswap32(v21) >> 16;
  v7 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v8 = (char *)objc_msgSend(v4, "length") + (_QWORD)v7 - 8;
  objc_msgSend(v4, "getBytes:range:", &v22, 0, 14);
  crypto_stream_salsa20_xor(&v22, &v22, 14, v8, self->salsaKey);
  v9 = v23;
  objc_msgSend(v6, "setStreamId:", bswap32(v22));
  objc_msgSend(v6, "setSequenceId:", bswap64(v9));
  objc_msgSend(v6, "setClosing:", v24);
  v10 = v25;
  v11 = (char *)objc_msgSend(v4, "length");
  if ( -[DLWCloakObfs aeadMethod](self, "aeadMethod") == 1 )
  {
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSMutableData dataWithBytes:length:](
              &OBJC_CLASS___NSMutableData,
              "dataWithBytes:length:",
              (char *)objc_msgSend(objc_retainAutorelease(v4), "bytes") + 14,
              v11 - 14));
    v13 = -[NSMutableData mutableBytes](objc_retainAutorelease(v12), "mutableBytes");
    v14 = (char *)-[NSMutableData length](v12, "length") - 16;
    LODWORD(v20) = 0;
    sub_100266724(self->decryption, 0, 0, self->sessionKey, &v22);
    sub_100266E70(self->decryption, v13, &v20, v13, v14);
    v15 = (int)v20;
    sub_10026651C(self->decryption, 17, 16, &v14[(_QWORD)v13]);
    if ( !(unsigned int)sub_10026714C(self->decryption, (char *)v13 + (int)v20, &v20) )
      goto LABEL_9;
    v16 = (int)v20 + v15;
  }
  else
  {
    if ( -[DLWCloakObfs aeadMethod](self, "aeadMethod") != 2 )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "subdataWithRange:", 14, &v11[-v10 - 14]));
      goto LABEL_8;
    }
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSMutableData dataWithBytes:length:](
              &OBJC_CLASS___NSMutableData,
              "dataWithBytes:length:",
              (char *)objc_msgSend(objc_retainAutorelease(v4), "bytes") + 14,
              v11 - 14));
    v20 = 0;
    sub_100004880(
      -[NSMutableData mutableBytes](objc_retainAutorelease(v12), "mutableBytes"),
      &v20,
      0,
      -[NSMutableData mutableBytes](objc_retainAutorelease(v12), "mutableBytes"),
      -[NSMutableData length](v12, "length"),
      0,
      0,
      &v22,
      self->sessionKey);
    v16 = v20;
    if ( !v20 )
      goto LABEL_9;
  }
  -[NSMutableData setLength:](v12, "setLength:", v16);
LABEL_8:
  objc_msgSend(v6, "setPayload:", v12);
LABEL_9:
  objc_release(v12);
  if ( (unsigned int)objc_msgSend(v6, "closing") )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sequenceIds](self, "sequenceIds"));
    v18 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithUnsignedInt:](
              &OBJC_CLASS___NSNumber,
              "numberWithUnsignedInt:",
              objc_msgSend(v6, "streamId")));
    -[NSMutableDictionary removeObjectForKey:](v17, "removeObjectForKey:", v18);
    objc_release(v18);
    objc_release(v17);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
