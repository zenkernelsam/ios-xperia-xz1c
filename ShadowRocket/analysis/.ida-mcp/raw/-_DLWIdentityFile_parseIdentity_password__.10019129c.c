// -[DLWIdentityFile parseIdentity:password:] @ 0x10019129c
bool __cdecl -[DLWIdentityFile parseIdentity:password:](DLWIdentityFile *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  __int64 v8; // x23
  __int64 v9; // x22
  int v10; // w23
  NSString *typeName; // x0
  __CFString *v12; // x9

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = sub_1002A3B50(objc_msgSend(objc_retainAutorelease(v6), "UTF8String"), (int)objc_msgSend(v6, "length"));
  sub_1002A35A8(v8);
  v9 = sub_1002E0AF4(v8, 0, 0, objc_msgSend(objc_retainAutorelease(v7), "UTF8String"));
  sub_1002A2E90(v8);
  if ( v9 )
  {
    v10 = sub_1002CA430(v9);
    self->_pkeyBits = sub_1002CA5F8(v9);
    sub_1002CA1D0(v9);
    LOBYTE(v9) = 0;
    if ( v10 > 407 )
    {
      if ( v10 == 408 )
      {
        typeName = self->_typeName;
        v12 = CFSTR("ECDSA");
        goto LABEL_12;
      }
      if ( v10 == 949 )
      {
        typeName = self->_typeName;
        v12 = CFSTR("ED25519");
        goto LABEL_12;
      }
    }
    else
    {
      if ( v10 == 6 )
      {
        typeName = self->_typeName;
        v12 = CFSTR("RSA");
        goto LABEL_12;
      }
      if ( v10 == 116 )
      {
        typeName = self->_typeName;
        v12 = CFSTR("DSA");
LABEL_12:
        self->_typeName = &v12->isa;
        objc_release(typeName);
        LOBYTE(v9) = 1;
      }
    }
  }
  else
  {
    v9 = -[DLWIdentityFile parseOpenSSHIdentity:password:](self, "parseOpenSSHIdentity:password:", v6, v7);
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}
