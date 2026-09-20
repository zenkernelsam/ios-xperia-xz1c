// -[DLWNetworkPath comparePathVersionWithNewPath:] @ 0x1000359b4
bool __cdecl -[DLWNetworkPath comparePathVersionWithNewPath:](DLWNetworkPath *self, SEL a2, id a3)
{
  NSObject *v4; // x19
  _BOOL4 has_ipv4; // w21
  bool v6; // w22
  double v7; // d0
  double v8; // d8
  int has_ipv6; // w22
  unsigned int v10; // w0
  char v11; // w21
  double v12; // d0

  v4 = (NSObject *)objc_retain(a3);
  has_ipv4 = nw_path_has_ipv4(v4);
  if ( has_ipv4 == -[DLWNetworkPath supportsIPv4](self, "supportsIPv4") )
  {
    -[DLWNetworkPath lastTransitionTime](self, "lastTransitionTime");
    v8 = v7;
    -[DLWNetworkPath setLastTransitionTime:](self, "setLastTransitionTime:", CFAbsoluteTimeGetCurrent());
    has_ipv6 = nw_path_has_ipv6(v4);
    v10 = -[DLWNetworkPath supportsIPv6](self, "supportsIPv6");
    if ( has_ipv6 == v10 )
    {
      v6 = 0;
    }
    else
    {
      v11 = v10;
      v6 = 1;
      -[DLWNetworkPath setOnlyIPv6SupportChanged:](self, "setOnlyIPv6SupportChanged:", 1);
      -[DLWNetworkPath setIPv6TransitionCount:](
        self,
        "setIPv6TransitionCount:",
        (unsigned int)-[DLWNetworkPath IPv6TransitionCount](self, "IPv6TransitionCount") + 1);
      if ( -[DLWNetworkPath IPv6TransitionCount](self, "IPv6TransitionCount") >= 2 )
      {
        -[DLWNetworkPath lastTransitionTime](self, "lastTransitionTime");
        if ( v12 - v8 <= 60.0 )
          v6 = v11;
      }
    }
  }
  else
  {
    v6 = 1;
  }
  objc_release(v4);
  return v6;
}
