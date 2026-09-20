// -[DLWTrojanBackend backendReadData:state:] @ 0x10013eedc size=0x354
id __cdecl -[DLWTrojanBackend backendReadData:state:](DLWTrojanBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  signed __int64 v7; // x0
  unsigned __int64 v8; // x22
  char *v9; // x22
  unsigned __int64 v10; // x23
  char *v11; // x0
  NSData *v12; // x0
  DLWWSBackend *v13; // x22
  unsigned __int8 v14; // w23
  DLWWSBackend *v15; // x22
  unsigned __int8 v16; // w23
  NSData *v17; // x21
  signed __int64 v18; // x8
  DLWWSBackend *v19; // x22
  unsigned int v20; // w23
  DLWWSBackend *v22; // x21
  unsigned int v23; // w22
  unsigned __int64 v24; // [xsp+8h] [xbp-68h] BYREF
  __int128 v25; // [xsp+10h] [xbp-60h] BYREF
  __int128 v26; // [xsp+20h] [xbp-50h]
  __int64 v27; // [xsp+30h] [xbp-40h]

  v6 = objc_retain(a3);
  v27 = 0;
  v25 = 0u;
  v26 = 0u;
  *a4 = 0;
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x10);
  if ( (-[DLWBackend flags](self, "flags") & 0x20) == 0 || (-[DLWBackend flags](self, "flags") & 0x80) != 0 )
    goto LABEL_10;
  v24 = 0;
  v7 = -[DLWBackend httpResponseParse:length:processed:](
         self,
         "httpResponseParse:length:processed:",
         objc_msgSend(objc_retainAutorelease(v6), "bytes"),
         objc_msgSend(v6, "length"),
         &v24);
  if ( v7 != 2 )
  {
    if ( v7 != 1 )
      goto LABEL_7;
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x80);
    v7 = 4;
  }
  *a4 = v7;
LABEL_7:
  v8 = v24;
  if ( !v24 || v8 >= (unsigned __int64)objc_msgSend(v6, "length") )
    goto LABEL_20;
  v9 = (char *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v10 = v24;
  v11 = (char *)objc_msgSend(v6, "length");
  sub_1000C1680(&v25, &v9[v10], &v11[-v24]);
LABEL_10:
  if ( (-[DLWBackend flags](self, "flags") & 2) == 0 )
  {
    if ( !-[DLWBackend isDatagram](self, "isDatagram") && (-[DLWBackend flags](self, "flags") & 4) == 0 )
    {
      v12 = (NSData *)objc_retain(v6);
LABEL_31:
      v17 = v12;
      goto LABEL_32;
    }
    sub_1000C1680(&v25, objc_msgSend(objc_retainAutorelease(v6), "bytes"), objc_msgSend(v6, "length"));
LABEL_23:
    if ( (-[DLWBackend flags](self, "flags") & 4) != 0 )
      sub_10017B7B0((int)self->decryptor, (int)&v25);
    if ( (-[DLWBackend flags](self, "flags") & 2) != 0 )
    {
      v19 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
      v20 = -[DLWWSBackend closed](v19, "closed");
      objc_release(v19);
      if ( v20 )
        *a4 = 18;
    }
    if ( -[DLWBackend isDatagram](self, "isDatagram") )
    {
      sub_1000C15A0(self->buf, v27, v26);
      sub_1000C153C(&v25);
      v12 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backendReadNextDatagram](self, "backendReadNextDatagram"));
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                &OBJC_CLASS___NSData,
                "dataWithBytesNoCopy:length:freeWhenDone:",
                v27,
                (_QWORD)v26,
                1));
    }
    goto LABEL_31;
  }
  sub_1000C1680(&v25, objc_msgSend(objc_retainAutorelease(v6), "bytes"), objc_msgSend(v6, "length"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
  v14 = -[DLWWSBackend websocketParse:](v13, "websocketParse:", &v25);
  objc_release(v13);
  if ( (v14 & 1) != 0 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
    if ( -[DLWWSBackend headerReceived](v15, "headerReceived") )
    {
      v16 = (unsigned __int8)-[DLWBackend flags](self, "flags");
      objc_release(v15);
      if ( (v16 & 1) == 0 )
      {
        sub_1000C153C(&v25);
        v17 = 0;
        v18 = 4;
        goto LABEL_35;
      }
    }
    else
    {
      objc_release(v15);
    }
    if ( (_QWORD)v26 )
      goto LABEL_23;
    sub_1000C153C(&v25);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
    v23 = -[DLWWSBackend closed](v22, "closed");
    objc_release(v22);
    v17 = 0;
    v18 = 18;
    if ( !v23 )
      v18 = 1;
LABEL_35:
    *a4 = v18;
    goto LABEL_32;
  }
  *a4 = 2;
  sub_1000C153C(&v25);
LABEL_20:
  v17 = 0;
LABEL_32:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v17);
}