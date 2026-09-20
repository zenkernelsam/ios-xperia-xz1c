// -[GCDAsyncSocket sslError:] @ 0x100218db0
// local variable allocation has failed, the output may be wrong!
id __cdecl -[GCDAsyncSocket sslError:](GCDAsyncSocket *self, SEL a2, int a3)
{
  __int64 v3; // x19
  OpenSSLContext *opensslContext; // x8
  unsigned int var6; // w8
  __int64 v7; // x0
  NSDictionary *v8; // x20
  NSDictionary *v9; // x21
  NSError *v10; // x19
  __int64 v11; // x2
  __int64 socketErrCode; // x21
  NSString *v13; // x22
  NSDictionary *v14; // x0
  NSString *v15; // x21
  _BYTE v17[120]; // [xsp+0h] [xbp-A0h] BYREF

  v3 = *(_QWORD *)&a3;
  if ( (self->config & 0x20) != 0 )
  {
    opensslContext = self->opensslContext;
    if ( opensslContext )
    {
      var6 = opensslContext->var6;
      if ( var6 )
        v3 = var6;
      else
        v3 = (unsigned int)a3;
    }
    if ( !(_DWORD)v3 )
      v3 = sub_1002C8D14(self);
    if ( (int)v3 >= 1 )
    {
      v7 = sub_1002C94F4(v3, v17, 120);
      sub_1002C902C(v7);
      v8 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v17));
      v9 = objc_retainAutoreleasedReturnValue(
             +[NSDictionary dictionaryWithObject:forKey:](
               &OBJC_CLASS___NSDictionary,
               "dictionaryWithObject:forKey:",
               v8,
               NSLocalizedDescriptionKey));
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSError errorWithDomain:code:userInfo:](
                &OBJC_CLASS___NSError,
                "errorWithDomain:code:userInfo:",
                CFSTR("OpenSSLErrorDomain"),
                (unsigned int)v3,
                v9));
      objc_release(v9);
LABEL_13:
      v14 = v8;
      goto LABEL_14;
    }
  }
  v11 = SecureTransportErrorMessage(v3, a2);
  socketErrCode = (unsigned int)self->socketErrCode;
  if ( !(_DWORD)socketErrCode )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v11));
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObject:forKey:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObject:forKey:",
             v15,
             NSLocalizedDescriptionKey));
    objc_release(v15);
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSError errorWithDomain:code:userInfo:](
              &OBJC_CLASS___NSError,
              "errorWithDomain:code:userInfo:",
              CFSTR("kCFStreamErrorDomainSSL"),
              (int)v3,
              v8));
    goto LABEL_13;
  }
  v13 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v11));
  v10 = (NSError *)objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket errorWithErrno:reason:](self, "errorWithErrno:reason:", socketErrCode, v13));
  v14 = (NSDictionary *)v13;
LABEL_14:
  objc_release(v14);
  return objc_autoreleaseReturnValue(v10);
}
