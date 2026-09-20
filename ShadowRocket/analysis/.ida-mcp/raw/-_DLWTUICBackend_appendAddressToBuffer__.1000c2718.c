// -[DLWTUICBackend appendAddressToBuffer:] @ 0x1000c2718 size=0x128
void __cdecl -[DLWTUICBackend appendAddressToBuffer:](DLWTUICBackend *self, SEL a2, wa_buf_s *a3)
{
  DLWBackendAddress *v5; // x22
  wa_address_s *v6; // x20
  int var2; // w8
  wa_buf_s *v8; // x0
  wa_address_s *v9; // x1
  __int64 v10; // x2
  const char *v11; // x1
  NSString *v12; // x21

  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v6 = -[DLWBackendAddress address](v5, "address");
  objc_release(v5);
  var2 = v6->var2;
  if ( var2 == 4 )
  {
    sub_1000C15A0(a3, "\x02", 1);
    v8 = a3;
    v9 = v6;
    v10 = 16;
    goto LABEL_5;
  }
  if ( var2 == 1 )
  {
    sub_1000C15A0(a3, "\x01", 1);
    v8 = a3;
    v9 = v6;
    v10 = 4;
LABEL_5:
    sub_1000C15A0(v8, v9, v10);
    goto LABEL_10;
  }
  if ( self->version )
    v11 = (const char *)&unk_10055F4C0;
  else
    v11 = "\x03";
  sub_1000C15A0(a3, v11, 1);
  sub_1000C15A0(a3, &v6->var1, 1);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  sub_1000C15A0(a3, -[NSString UTF8String](objc_retainAutorelease(v12), "UTF8String"), v6->var1);
  objc_release(v12);
LABEL_10:
  sub_1000C15A0(a3, &v6->var5, 2);
}