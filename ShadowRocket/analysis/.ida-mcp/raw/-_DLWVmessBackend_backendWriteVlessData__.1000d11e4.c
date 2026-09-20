// -[DLWVmessBackend backendWriteVlessData:] @ 0x1000d11e4 size=0x230
id __cdecl -[DLWVmessBackend backendWriteVlessData:](DLWVmessBackend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  NSData *v5; // x21
  NSData *v6; // x22
  DLWWSBackend *v7; // x20
  DLWWSBackend *v8; // x19
  __int16 v10; // [xsp+Eh] [xbp-52h] BYREF
  __int128 v11; // [xsp+10h] [xbp-50h] BYREF
  __int128 v12; // [xsp+20h] [xbp-40h]
  __int64 v13; // [xsp+30h] [xbp-30h]

  v4 = (NSData *)objc_retain(a3);
  if ( !-[DLWBackend isDatagram](self, "isDatagram") )
  {
    if ( -[DLWVmessBackend shouldTransformWrite](self, "shouldTransformWrite") )
    {
      v5 = (NSData *)objc_retainAutoreleasedReturnValue(
                       -[DLWVmessBackend vlessStreamTransformBytes:length:operation:](
                         self,
                         "vlessStreamTransformBytes:length:operation:",
                         -[NSData bytes](objc_retainAutorelease(v4), "bytes"),
                         -[NSData length](v4, "length"),
                         1));
      objc_release(v4);
      v6 = 0;
      if ( (-[DLWBackend flags](self, "flags") & 0x100) != 0 )
        goto LABEL_18;
      v4 = v5;
      if ( !v5 )
        goto LABEL_20;
    }
    else
    {
      v5 = v4;
    }
    if ( (-[DLWBackend flags](self, "flags") & 0x20) == 0 )
    {
      v6 = objc_retain(v5);
      v4 = v6;
      goto LABEL_20;
    }
    v8 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
    v6 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWWSBackend backendWriteData:](v8, "backendWriteData:", v5));
    objc_release(v8);
LABEL_18:
    v4 = v5;
    goto LABEL_20;
  }
  v13 = 0;
  v11 = 0u;
  v12 = 0u;
  if ( (-[DLWBackend flags](self, "flags") & 0x100000) != 0 )
  {
    -[DLWVmessBackend backendXUDPPacketWithBuffer:data:](self, "backendXUDPPacketWithBuffer:data:", &v11, v4);
  }
  else
  {
    sub_1000C14E4(&v11, (char *)-[NSData length](v4, "length") + 10);
    v10 = bswap32((unsigned int)-[NSData length](v4, "length")) >> 16;
    sub_1000C15A0(&v11, &v10, 2);
    sub_1000C15A0(&v11, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
  }
  if ( -[DLWVmessBackend shouldTransformWrite](self, "shouldTransformWrite")
    && (-[DLWVmessBackend vlessStreamTransformBuffer:operation:](self, "vlessStreamTransformBuffer:operation:", &v11, 1),
        (-[DLWBackend flags](self, "flags") & 0x100) != 0) )
  {
    sub_1000C153C(&v11);
    v6 = 0;
  }
  else
  {
    if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
      -[DLWWSBackend websocketBinaryFrame:](v7, "websocketBinaryFrame:", &v11);
      objc_release(v7);
    }
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             v13,
             (_QWORD)v12,
             1));
  }
LABEL_20:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}