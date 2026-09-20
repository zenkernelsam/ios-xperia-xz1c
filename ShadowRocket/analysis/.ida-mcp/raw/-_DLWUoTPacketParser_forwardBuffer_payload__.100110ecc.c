// -[DLWUoTPacketParser forwardBuffer:payload:] @ 0x100110ecc
void __cdecl -[DLWUoTPacketParser forwardBuffer:payload:](DLWUoTPacketParser *self, SEL a2, wa_buf_s *a3, id a4)
{
  id v6; // x19
  char *v7; // x22
  char *var4; // x22
  DLWBackendAddress *v9; // x21
  wa_address_s *v10; // x20
  int var2; // w8
  size_t v12; // x2
  __int64 v13; // x8
  unsigned __int8 v14; // w8
  DLWUoTBackend *backend; // x0
  DLWBackendAddress *v16; // x21
  wa_address_s *v17; // x22
  DLWBackendAddress *v18; // x21
  wa_address_s *v19; // x22
  __int16 v20; // [xsp+Eh] [xbp-22h] BYREF

  v6 = objc_retain(a4);
  if ( -[DLWUoTBackend isTrustTunnel](self->_backend, "isTrustTunnel") )
  {
    v7 = (char *)objc_msgSend(v6, "length") + 41;
    sub_1000C1A7C(a3, v7);
    a3->var2 = (unsigned __int64)v7;
    var4 = a3->var4;
    *(_OWORD *)(var4 + 25) = 0u;
    *(_OWORD *)var4 = 0u;
    *((_OWORD *)var4 + 1) = 0u;
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self->_backend, "endpoint"));
    v10 = -[DLWBackendAddress address](v9, "address");
    objc_release(v9);
    *(_DWORD *)var4 = bswap32((unsigned int)objc_msgSend(v6, "length") + 37);
    var2 = v10->var2;
    if ( var2 == 1 )
    {
      v12 = 4;
      v13 = 34;
    }
    else
    {
      if ( var2 != 4 )
      {
LABEL_11:
        memcpy(var4 + 41, objc_msgSend(objc_retainAutorelease(v6), "bytes"), (size_t)objc_msgSend(v6, "length"));
        goto LABEL_14;
      }
      v12 = 16;
      v13 = 22;
    }
    memcpy(&var4[v13], v10, v12);
    *((_WORD *)var4 + 19) = v10->var5;
    goto LABEL_11;
  }
  v14 = -[DLWUoTBackend isUoTVersion2](self->_backend, "isUoTVersion2");
  backend = self->_backend;
  if ( (v14 & 1) != 0 )
  {
    if ( -[DLWUoTBackend isUoTRequest](backend, "isUoTRequest") )
    {
      sub_1000C1A7C(a3, (char *)objc_msgSend(v6, "length") + 2);
    }
    else
    {
      -[DLWUoTBackend setIsUoTRequest:](self->_backend, "setIsUoTRequest:", 1);
      v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self->_backend, "endpoint"));
      v19 = -[DLWBackendAddress address](v18, "address");
      objc_release(v18);
      sub_1000C1A7C(a3, (char *)objc_msgSend(v6, "length") + v19->var6 + 3);
      sub_1000C15A0(a3, "\x01", 1);
      sub_1000C1C14(a3, v19);
    }
  }
  else
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](backend, "endpoint"));
    v17 = -[DLWBackendAddress address](v16, "address");
    objc_release(v16);
    sub_1000C1A7C(a3, (char *)objc_msgSend(v6, "length") + v17->var6 + 2);
    sub_1000C1CF4(a3, v17);
  }
  v20 = bswap32((unsigned int)objc_msgSend(v6, "length")) >> 16;
  sub_1000C15A0(a3, &v20, 2);
  sub_1000C15A0(a3, objc_msgSend(objc_retainAutorelease(v6), "bytes"), objc_msgSend(v6, "length"));
LABEL_14:
  objc_release(v6);
}
