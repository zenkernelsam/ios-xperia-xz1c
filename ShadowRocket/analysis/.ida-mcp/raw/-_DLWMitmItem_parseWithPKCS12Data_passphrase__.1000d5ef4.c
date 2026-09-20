// -[DLWMitmItem parseWithPKCS12Data:passphrase:] @ 0x1000d5ef4
bool __cdecl -[DLWMitmItem parseWithPKCS12Data:passphrase:](DLWMitmItem *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  __int64 v8; // x0
  __int64 v9; // x22
  void *v10; // x23
  __int64 v11; // x0
  __int64 i; // x23
  x509_st *v13; // x24
  __int64 v14; // x0
  bool v15; // w21
  _QWORD v17[2]; // [xsp+0h] [xbp-40h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( !v6 )
    goto LABEL_16;
  v8 = sub_1002EBC50();
  if ( !v8 )
    goto LABEL_16;
  v9 = v8;
  if ( objc_msgSend(v7, "length") )
    v10 = objc_msgSend(objc_retainAutorelease(v7), "UTF8String");
  else
    v10 = 0;
  v17[0] = objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v17[1] = objc_msgSend(v6, "length");
  if ( !(unsigned int)sub_1002E36D4(&self->pkey, v9, v17, v10) )
  {
    sub_1002A65A8(v9);
LABEL_16:
    v15 = 0;
    goto LABEL_17;
  }
  v11 = sub_1002EBC68(v9);
  if ( self->pkey && v11 )
  {
    for ( i = v11 - 1; ; --i )
    {
      v13 = (x509_st *)sub_1002EBD10(v9, i);
      v14 = sub_1002FF964(v13, self->pkey);
      if ( (_DWORD)v14 )
        break;
      sub_1002C902C(v14);
    }
    self->cert = v13;
    sub_1002EC0B8(v9, i);
  }
  sub_1002EBDD0(v9, sub_1000D6308, sub_10030A26C);
  if ( !self->cert )
    goto LABEL_16;
  -[DLWMitmItem setCAHash:](
    self,
    "setCAHash:",
    (unsigned int)objc_msgSend(v7, "fnv1a32") ^ (unsigned int)objc_msgSend(v6, "fnv1a32"));
  -[DLWMitmItem setPassphrase:](self, "setPassphrase:", v7);
  v15 = 1;
LABEL_17:
  objc_release(v7);
  objc_release(v6);
  return v15;
}
