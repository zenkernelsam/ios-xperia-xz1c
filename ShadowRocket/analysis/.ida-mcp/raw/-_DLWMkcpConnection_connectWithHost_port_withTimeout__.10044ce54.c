// -[DLWMkcpConnection connectWithHost:port:withTimeout:] @ 0x10044ce54
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMkcpConnection connectWithHost:port:withTimeout:](
        DLWMkcpConnection *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        double a5)
{
  __int64 v6; // x22
  id v8; // x19
  NSString *v9; // x20
  __int64 v10; // x0
  __int64 v11; // x2
  DLWMkcpConnection *v12; // x0
  addrinfo *v13; // x8
  int ai_family; // w9
  sockaddr *ai_addr; // x2
  NSData *v16; // x22
  bool v17; // w21
  addrinfo *v19; // [xsp+8h] [xbp-78h] BYREF
  addrinfo v20; // [xsp+10h] [xbp-70h] BYREF

  v6 = a4;
  v8 = objc_retain(a3);
  *(_QWORD *)&v20.ai_flags = 0;
  memset(&v20.ai_addrlen, 0, 32);
  *(_QWORD *)&v20.ai_socktype = 0x1100000002LL;
  v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%hu"), v6));
  v10 = getaddrinfo(
          (const char *)objc_msgSend(objc_retainAutorelease(v8), "UTF8String"),
          -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String"),
          &v20,
          &v19);
  if ( (_DWORD)v10 )
  {
    v11 = v10;
    v12 = self;
LABEL_15:
    v16 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection gaiError:](v12, "gaiError:", v11));
    -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v16);
    v17 = 0;
    goto LABEL_16;
  }
  if ( !v19 )
  {
LABEL_8:
    freeaddrinfo(v19);
LABEL_14:
    v12 = self;
    v11 = 4;
    goto LABEL_15;
  }
  v13 = v19;
  while ( 1 )
  {
    ai_family = v13->ai_family;
    if ( ai_family == 30 )
      break;
    if ( ai_family == 2 )
    {
      ai_addr = v13->ai_addr;
      goto LABEL_12;
    }
    v13 = v13->ai_next;
    if ( !v13 )
      goto LABEL_8;
  }
  ai_addr = v13->ai_addr;
  if ( !*(_WORD *)ai_addr->sa_data )
    *(_WORD *)ai_addr->sa_data = __rev16(v6);
LABEL_12:
  v16 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", ai_addr, v13->ai_addrlen));
  freeaddrinfo(v19);
  if ( !v16 )
    goto LABEL_14;
  v17 = -[DLWMkcpConnection connectWithAddress:withTimeout:](self, "connectWithAddress:withTimeout:", v16, a5);
LABEL_16:
  objc_release(v16);
  objc_release(v9);
  objc_release(v8);
  return v17;
}
