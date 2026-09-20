// -[DLWGFWPressBackend backendHandshake] @ 0x1001abc7c size=0x1f8
bool __cdecl -[DLWGFWPressBackend backendHandshake](DLWGFWPressBackend *self, SEL a2)
{
  wa_gfw_press_packet_s *packet; // x8
  NSString *v5; // x20
  unsigned int v6; // w21
  NSString *v7; // x22
  __int64 v8; // x0
  const __CFString *v9; // x2
  NSString *v10; // x20
  __int64 v11; // x0
  int v12; // w0
  NSData *v13; // x21
  DLWBackendDelegate *v14; // x19
  __int128 v15; // [xsp+10h] [xbp-60h] BYREF
  __int128 v16; // [xsp+20h] [xbp-50h]
  __int64 v17; // [xsp+30h] [xbp-40h]

  if ( !-[DLWBackend isConnect](self, "isConnect") )
    return 1;
  packet = self->packet;
  if ( packet )
    return packet->var0 != 0;
  self->packet = (wa_gfw_press_packet_s *)calloc(1u, 0x38u);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  v6 = -[NSString containsString:](v5, "containsString:", CFSTR(":"));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  v8 = -[DLWBackend port](self, "port");
  if ( v6 )
    v9 = CFSTR("[%@]:%hu");
  else
    v9 = CFSTR("%@:%hu");
  v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", v9, v7, v8));
  objc_release(v7);
  v11 = sub_1001B173C(2 * -[NSString length](v10, "length") + 60);
  v17 = 0;
  v15 = 0u;
  v16 = 0u;
  sub_1000C14E4(&v15, v11);
  *(_QWORD *)&v16 = 46;
  v12 = snprintf(
          (char *)(v17 + 46),
          *((_QWORD *)&v16 + 1) - 46LL,
          "CONNECT %s HTTP/1.1\r\nHost: %s\r\nProxy-Connection: Keep-Alive\r\n\r\n",
          -[NSString UTF8String](objc_retainAutorelease(v10), "UTF8String"),
          -[NSString UTF8String](objc_retainAutorelease(v10), "UTF8String"));
  *(_QWORD *)&v16 = v16 + v12;
  sub_1001B177C(self->encryptor, &v15);
  v13 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v17,
            (_QWORD)v16,
            1));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v14, "writeProxyWithData:startWriting:", v13, 1);
  objc_release(v14);
  objc_release(v13);
  objc_release(v10);
  return 0;
}