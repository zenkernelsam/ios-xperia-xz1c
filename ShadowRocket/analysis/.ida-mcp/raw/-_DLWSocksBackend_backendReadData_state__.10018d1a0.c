// -[DLWSocksBackend backendReadData:state:] @ 0x10018d1a0 size=0x17c
id __cdecl -[DLWSocksBackend backendReadData:state:](DLWSocksBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  NSData *v7; // x0
  NSData *v8; // x20
  signed __int64 v9; // x0
  signed __int64 v10; // x22
  unsigned int v11; // w0
  sockaddr *sockaddr; // x2

  v6 = objc_retain(a3);
  *a4 = 0;
  if ( -[DLWSocksBackend state](self, "state") == 22 )
    goto LABEL_2;
  v9 = -[DLWSocksBackend parseBuffer:length:state:](
         self,
         "parseBuffer:length:state:",
         objc_msgSend(objc_retainAutorelease(v6), "bytes"),
         objc_msgSend(v6, "length"),
         a4);
  if ( v9 < 0 )
  {
    v8 = 0;
    *a4 = 2;
    goto LABEL_14;
  }
  v10 = v9;
  if ( !v9 )
  {
    if ( !-[DLWBackend isDatagram](self, "isDatagram") || *a4 != 8 )
    {
      v8 = 0;
      goto LABEL_14;
    }
    v11 = -[DLWSocksBackend addressType](self, "addressType");
    sockaddr = self->sockaddr;
    if ( v11 == 1 )
      *(_WORD *)&sockaddr->sa_len = 528;
    else
      *(_WORD *)&sockaddr->sa_len = 7708;
    self->sockaddr = 0;
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:"));
    goto LABEL_3;
  }
  if ( (void *)v9 == objc_msgSend(v6, "length") )
LABEL_2:
    v7 = (NSData *)objc_retain(v6);
  else
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytes:length:](
             &OBJC_CLASS___NSData,
             "dataWithBytes:length:",
             (char *)objc_msgSend(v6, "length") + (_QWORD)objc_msgSend(objc_retainAutorelease(v6), "bytes") - v10,
             v10));
LABEL_3:
  v8 = v7;
LABEL_14:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}