// -[DLWVmessBackend backendEncodePacketWithBuffer:data:] @ 0x1000d0c50 size=0x100
void __cdecl -[DLWVmessBackend backendEncodePacketWithBuffer:data:](DLWVmessBackend *self, SEL a2, wa_buf_s *a3, id a4)
{
  id v6; // x21
  DLWBackendAddress *v7; // x22
  wa_address_s *v8; // x23
  void *v9; // x22
  void *v10; // x23
  $BA7A08443E6A9D080E6E3C303634271E *encryptor; // x0

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v8 = -[DLWBackendAddress address](v7, "address");
  objc_release(v7);
  sub_1000C14E4(a3, (char *)objc_msgSend(v6, "length") + v8->var6 + 32);
  sub_1001D2980(a3, v8);
  v9 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v10 = objc_msgSend(v6, "length");
  objc_release(v6);
  sub_1000C15A0(a3, v9, v10);
  encryptor = self->encryptor;
  if ( !encryptor || *((_BYTE *)encryptor->var1 + 112) != 2 || *((unsigned __int8 *)encryptor + 232) >= 0x10u )
    sub_1001D20E8();
}