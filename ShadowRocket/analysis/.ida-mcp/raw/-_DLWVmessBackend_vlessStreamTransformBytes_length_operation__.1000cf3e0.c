// -[DLWVmessBackend vlessStreamTransformBytes:length:operation:] @ 0x1000cf3e0 size=0x6c
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWVmessBackend vlessStreamTransformBytes:length:operation:](
        DLWVmessBackend *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        int a5)
{
  NSData *v5; // x19
  NSData *v6; // x0
  id v8; // [xsp+8h] [xbp-18h] BYREF

  v8 = 0;
  v5 = 0;
  if ( -[DLWVmessBackend transformBytes:length:operation:appendToData:appendToBuffer:](
         self,
         "transformBytes:length:operation:appendToData:appendToBuffer:",
         a3,
         a4,
         *(_QWORD *)&a5,
         &v8,
         0) )
  {
    if ( v8 )
      v6 = (NSData *)objc_retain(v8);
    else
      v6 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
    v5 = v6;
  }
  objc_release(v8);
  return objc_autoreleaseReturnValue(v5);
}