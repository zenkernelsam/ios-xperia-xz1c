// -[DLWV2raySession kcpSSLWriteWithBuffer:length:] @ 0x100143548 size=0xc0
int __cdecl -[DLWV2raySession kcpSSLWriteWithBuffer:length:](
        DLWV2raySession *self,
        SEL a2,
        const void *a3,
        unsigned __int64 *a4)
{
  NSData *v5; // x19
  NSMutableArray *v6; // x22
  id v7; // x20
  DLWMkcpConnection *v8; // x21
  void *v9; // x3

  v5 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, *a4));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession pendingIds](self, "pendingIds"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](v6, "popObject"));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcp](self, "kcp"));
  if ( v7 )
    v9 = objc_msgSend(v7, "unsignedIntValue");
  else
    v9 = 0;
  -[DLWMkcpConnection writeData:withStreamId:](v8, "writeData:withStreamId:", v5, v9);
  objc_release(v8);
  objc_release(v7);
  objc_release(v5);
  return 0;
}