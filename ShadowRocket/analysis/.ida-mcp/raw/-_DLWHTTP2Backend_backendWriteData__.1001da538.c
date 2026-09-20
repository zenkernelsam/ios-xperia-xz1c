// -[DLWHTTP2Backend backendWriteData:] @ 0x1001da538 size=0xa0
id __cdecl -[DLWHTTP2Backend backendWriteData:](DLWHTTP2Backend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  NSData *v5; // x20
  NSData *v6; // x0
  NSData *v7; // x19
  __int128 v9; // [xsp+0h] [xbp-40h] BYREF
  __int128 v10; // [xsp+10h] [xbp-30h]
  __int64 v11; // [xsp+20h] [xbp-20h]

  v4 = (NSData *)objc_retain(a3);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v11 = 0;
    v9 = 0u;
    v10 = 0u;
    -[DLWUoTBackend forwardBuffer:payload:](self, "forwardBuffer:payload:", &v9, v4);
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             v11,
             (_QWORD)v10,
             1));
    objc_release(v4);
    v6 = v5;
  }
  else
  {
    v6 = v4;
  }
  v7 = objc_retain(v6);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v7);
}