// -[DLWNetworkPath isReady] @ 0x1000362cc
bool __cdecl -[DLWNetworkPath isReady](DLWNetworkPath *self, SEL a2)
{
  NSString *v3; // x19
  bool v4; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath address](self, "address"));
  if ( -[NSString length](v3, "length") )
  {
    if ( -[DLWNetworkPath supportsIPv4](self, "supportsIPv4") )
      v4 = 1;
    else
      v4 = -[DLWNetworkPath supportsIPv6](self, "supportsIPv6");
  }
  else
  {
    v4 = 0;
  }
  objc_release(v3);
  return v4;
}
