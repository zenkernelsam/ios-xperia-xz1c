// -[DLWTailscaleTCPConnection initWithConnId:host:port:type:certName:useTLS:skipTLSVerification:queue:] @ 0x10013b7fc
DLWTailscaleTCPConnection *__cdecl -[DLWTailscaleTCPConnection initWithConnId:host:port:type:certName:useTLS:skipTLSVerification:queue:](
        DLWTailscaleTCPConnection *self,
        SEL a2,
        int a3,
        id a4,
        unsigned __int16 a5,
        int a6,
        id a7,
        bool a8,
        bool a9,
        id a10)
{
  _BOOL4 v10; // w24
  id v16; // x19
  id v17; // x20
  id v18; // x21
  DLWTailscaleTCPConnection *v19; // x0
  DLWTailscaleTCPConnection *v20; // x22
  NSString *v21; // x0
  NSString *host; // x8
  NSMutableArray *v23; // x0
  NSMutableArray *pendingWrites; // x8
  DLWTailscaleTCPConnection *v25; // x23
  objc_super v27; // [xsp+0h] [xbp-60h] BYREF

  v10 = a8;
  v16 = objc_retain(a4);
  v17 = objc_retain(a7);
  v18 = objc_retain(a10);
  v27.receiver = self;
  v27.super_class = (Class)&OBJC_CLASS___DLWTailscaleTCPConnection;
  v19 = -[DLWTailscaleTCPConnection init](&v27, "init");
  v20 = v19;
  if ( v19 )
  {
    v19->_connId = a3;
    v21 = (NSString *)objc_msgSend(v16, "copy");
    host = v20->_host;
    v20->_host = v21;
    objc_release(host);
    v20->_port = a5;
    v20->_type = a6;
    v20->_useTLS = v10;
    v20->_skipTLSVerification = a9;
    if ( v10
      && -[DLWTailscaleTCPConnection type](v20, "type") == 1
      && objc_msgSend(v17, "length")
      && !-[DLWTailscaleTCPConnection parseCertName:](v20, "parseCertName:", v17) )
    {
      v25 = 0;
      goto LABEL_8;
    }
    objc_storeStrong((id *)&v20->_queue, a10);
    v23 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    pendingWrites = v20->_pendingWrites;
    v20->_pendingWrites = v23;
    objc_release(pendingWrites);
  }
  v25 = objc_retain(v20);
LABEL_8:
  objc_release(v18);
  objc_release(v17);
  objc_release(v16);
  objc_release(v20);
  return v25;
}
