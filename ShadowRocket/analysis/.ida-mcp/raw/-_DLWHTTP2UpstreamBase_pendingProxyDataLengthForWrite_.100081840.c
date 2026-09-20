// -[DLWHTTP2UpstreamBase pendingProxyDataLengthForWrite] @ 0x100081840
unsigned __int64 __cdecl -[DLWHTTP2UpstreamBase pendingProxyDataLengthForWrite](DLWHTTP2UpstreamBase *self, SEL a2)
{
  NSMutableData *v3; // x19
  NSMutableData *v4; // x21
  NSUInteger v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase pendingProxyData](self, "pendingProxyData"));
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase pendingProxyData](self, "pendingProxyData"));
    v5 = -[NSMutableData length](v4, "length");
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return v5;
}
