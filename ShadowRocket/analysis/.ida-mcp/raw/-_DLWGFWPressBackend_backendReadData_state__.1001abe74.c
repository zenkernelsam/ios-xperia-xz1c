// -[DLWGFWPressBackend backendReadData:state:] @ 0x1001abe74 size=0x1c4
id __cdecl -[DLWGFWPressBackend backendReadData:state:](DLWGFWPressBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v7; // x0
  id v8; // x21
  void *v9; // x22
  void *v10; // x23
  wa_gfw_press_packet_s *packet; // x8
  unsigned int v12; // w0
  wa_gfw_press_packet_s *v13; // x8
  signed __int64 v14; // x8
  NSMutableData *v16; // x20
  NSUInteger v17; // x21
  NSMutableData *v18; // x20
  NSMutableData *v19; // x20
  __int128 v20; // [xsp+0h] [xbp-60h] BYREF
  __int128 v21; // [xsp+10h] [xbp-50h]
  __int64 v22; // [xsp+20h] [xbp-40h]

  v22 = 0;
  v21 = 0u;
  v7 = objc_retainAutorelease(a3);
  v8 = objc_retain(a3);
  v9 = objc_msgSend(v8, "bytes", 0, 0);
  v10 = objc_msgSend(v8, "length");
  objc_release(v8);
  sub_1000C1680(&v20, v9, v10);
  -[DLWGFWPressBackend setReading:](self, "setReading:", 1);
  packet = self->packet;
  if ( packet && packet->var3.var2 )
  {
    sub_1000C1988(&v20, &packet->var3);
    sub_1000C153C(&self->packet->var3);
  }
  v12 = -[DLWGFWPressBackend parseBuffer:](self, "parseBuffer:", &v20);
  v13 = self->packet;
  if ( v13 && !v13->var0 && !v13->var2 && !v13->var1 )
  {
    v13->var0 = 1;
    v14 = 4;
    goto LABEL_10;
  }
  if ( v12 )
  {
    v14 = 2;
LABEL_10:
    *a4 = v14;
    sub_1000C153C(&v20);
    return objc_autoreleaseReturnValue(0);
  }
  *a4 = 0;
  v16 = objc_retainAutoreleasedReturnValue(-[DLWGFWPressBackend waitingData](self, "waitingData"));
  v17 = -[NSMutableData length](v16, "length");
  objc_release(v16);
  if ( !v17 )
    return objc_autoreleaseReturnValue(
             objc_retainAutoreleasedReturnValue(
               +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                 &OBJC_CLASS___NSData,
                 "dataWithBytesNoCopy:length:freeWhenDone:",
                 v22,
                 (_QWORD)v21,
                 1)));
  v18 = objc_retainAutoreleasedReturnValue(-[DLWGFWPressBackend waitingData](self, "waitingData"));
  -[NSMutableData appendBytes:length:](v18, "appendBytes:length:", v22, (_QWORD)v21);
  objc_release(v18);
  v19 = objc_retainAutoreleasedReturnValue(-[DLWGFWPressBackend waitingData](self, "waitingData"));
  -[DLWGFWPressBackend setWaitingData:](self, "setWaitingData:", 0);
  sub_1000C153C(&v20);
  return objc_autoreleaseReturnValue(v19);
}