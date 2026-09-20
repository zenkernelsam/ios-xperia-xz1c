// -[DLWMitmItem parseWithConfig:] @ 0x1000d5c4c
bool __cdecl -[DLWMitmItem parseWithConfig:](DLWMitmItem *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x22
  void *v7; // x21
  void *v8; // x22
  void *v9; // x22
  int v10; // w0
  void *v11; // x21
  int v12; // w0
  void *v13; // x22
  int v14; // w0
  void *v15; // x21
  int v16; // w0
  __CFString *v17; // x0
  __CFString *v18; // x22
  __CFString *v19; // x23
  void *v20; // x24
  NSData *v21; // x22
  bool v22; // w20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("h2")));
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("h2")));
    self->_http2 = (unsigned __int8)objc_msgSend(v6, "isEqualToString:", CFSTR("true"));
    objc_release(v6);
  }
  else
  {
    self->_http2 = 0;
  }
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("openssl")));
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("openssl")));
    self->_openssl = (unsigned __int8)objc_msgSend(v8, "isEqualToString:", CFSTR("true"));
    objc_release(v8);
  }
  else
  {
    self->_openssl = 1;
  }
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("ca-p12-key-nid")));
  if ( v9 )
    v10 = -[DLWMitmItem parseNidWithString:](self, "parseNidWithString:", v9);
  else
    v10 = 149;
  self->_keyNID = v10;
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("ca-p12-cert-nid")));
  objc_release(v9);
  if ( v11 )
    v12 = -[DLWMitmItem parseNidWithString:](self, "parseNidWithString:", v11);
  else
    v12 = 149;
  self->_certNID = v12;
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("ca-p12-iteration")));
  objc_release(v11);
  if ( v13 )
    v14 = (unsigned int)objc_msgSend(v13, "intValue");
  else
    v14 = 1;
  self->_iterations = v14;
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("ca-p12-mac-iteration")));
  objc_release(v13);
  if ( v15 )
    v16 = (unsigned int)objc_msgSend(v15, "intValue");
  else
    v16 = 1;
  self->_macIterations = v16;
  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("ca-passphrase")));
  v18 = v17;
  if ( !v17 )
    v17 = CFSTR("Shadowrocket");
  v19 = objc_retain(v17);
  objc_release(v18);
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("ca-p12")));
  v21 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v20));
  objc_release(v20);
  v22 = -[DLWMitmItem parseWithPKCS12Data:passphrase:](self, "parseWithPKCS12Data:passphrase:", v21, v19);
  objc_release(v19);
  objc_release(v21);
  objc_release(v15);
  objc_release(v4);
  return v22;
}
