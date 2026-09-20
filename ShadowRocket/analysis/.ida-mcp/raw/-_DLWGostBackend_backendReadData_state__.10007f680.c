// -[DLWGostBackend backendReadData:state:] @ 0x10007f680 size=0x144
id __cdecl -[DLWGostBackend backendReadData:state:](DLWGostBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x21
  wa_buf_s *buf; // x22
  int var0; // w24
  void *v9; // x23
  void *v10; // x2
  signed __int64 v11; // x22
  id v12; // x0
  id v13; // x22

  v6 = objc_retain(a3);
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 8);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    buf = self->buf;
    var0 = buf->var0;
    v9 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
    v10 = objc_msgSend(v6, "length");
    if ( var0 )
      sub_1000C15A0(buf, v9, v10);
    else
      sub_1000C1680(buf, v9, v10);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWGostBackend backendReadNextDatagram](self, "backendReadNextDatagram"));
    goto LABEL_9;
  }
  if ( (-[DLWBackend flags](self, "flags") & 1) == 0 )
  {
    v11 = -[DLWGostBackend backendParseData:](self, "backendParseData:", v6);
    if ( -[DLWGostBackend state](self, "state") != 4 )
    {
      v13 = 0;
      goto LABEL_10;
    }
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "subdataWithRange:", v11, (char *)objc_msgSend(
                                                                                                  v6,
                                                                                                  "length") - v11));
LABEL_9:
    v13 = v12;
LABEL_10:
    objc_release(v6);
    v6 = v13;
  }
  *a4 = (-[DLWBackend flags](self, "flags") >> 1) & 2;
  return objc_autoreleaseReturnValue(v6);
}