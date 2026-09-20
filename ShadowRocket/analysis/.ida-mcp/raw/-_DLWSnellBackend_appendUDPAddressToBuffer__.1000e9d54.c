// -[DLWSnellBackend appendUDPAddressToBuffer:] @ 0x1000e9d54 size=0xe0
void __cdecl -[DLWSnellBackend appendUDPAddressToBuffer:](DLWSnellBackend *self, SEL a2, wa_buf_s *a3)
{
  DLWBackendAddress *v4; // x21
  wa_address_s *v5; // x20
  int var2; // w8
  wa_buf_s *v7; // x0
  wa_address_s *v8; // x1
  __int64 v9; // x2
  unsigned __int8 var1; // [xsp+Fh] [xbp-21h] BYREF

  v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v5 = -[DLWBackendAddress address](v4, "address");
  objc_release(v4);
  var2 = v5->var2;
  if ( var2 == 4 )
  {
    sub_1000C15A0(a3, &unk_10055F522, 2);
    v7 = a3;
    v8 = v5;
    v9 = 16;
  }
  else if ( var2 == 1 )
  {
    sub_1000C15A0(a3, &unk_10055F51F, 2);
    v7 = a3;
    v8 = v5;
    v9 = 4;
  }
  else
  {
    var1 = v5->var1;
    sub_1000C15A0(a3, &var1, 1);
    v8 = (wa_address_s *)v5->var0.var2;
    v9 = v5->var1;
    v7 = a3;
  }
  sub_1000C15A0(v7, v8, v9);
  sub_1000C15A0(a3, &v5->var5, 2);
}