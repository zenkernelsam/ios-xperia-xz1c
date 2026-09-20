// -[DLWHTTP2UpstreamBase takeProxyDataWithBytes:length:] @ 0x100081784
unsigned __int64 __cdecl -[DLWHTTP2UpstreamBase takeProxyDataWithBytes:length:](
        DLWHTTP2UpstreamBase *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  NSMutableData *v7; // x22
  NSUInteger v8; // x23
  NSMutableData *v9; // x22
  NSMutableData *v10; // x20

  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase pendingProxyData](self, "pendingProxyData"));
  v8 = -[NSMutableData length](v7, "length");
  objc_release(v7);
  if ( v8 < a4 )
    a4 = v8;
  if ( a4 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase pendingProxyData](self, "pendingProxyData"));
    -[NSMutableData getBytes:length:](v9, "getBytes:length:", a3, a4);
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase pendingProxyData](self, "pendingProxyData"));
    -[NSMutableData replaceBytesInRange:withBytes:length:](v10, "replaceBytesInRange:withBytes:length:", 0, a4, 0, 0);
    objc_release(v10);
  }
  return a4;
}
