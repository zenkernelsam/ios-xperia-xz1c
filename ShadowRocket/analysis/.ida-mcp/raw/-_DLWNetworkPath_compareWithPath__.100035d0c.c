// -[DLWNetworkPath compareWithPath:] @ 0x100035d0c
bool __cdecl -[DLWNetworkPath compareWithPath:](DLWNetworkPath *self, SEL a2, id a3)
{
  NSObject *v4; // x19
  nw_path_status_t status; // w21
  _BOOL4 is_expensive; // w22
  _BOOL4 has_dns; // w22
  bool v8; // w20

  v4 = (NSObject *)objc_retain(a3);
  -[DLWNetworkPath setOnlyIPv6SupportChanged:](self, "setOnlyIPv6SupportChanged:", 0);
  if ( -[DLWNetworkPath status](self, "status") == 255 || -[DLWNetworkPath type](self, "type") == 255 )
    goto LABEL_10;
  status = nw_path_get_status(v4);
  if ( status != nw_path_status_satisfied && -[DLWNetworkPath status](self, "status") != 1 )
  {
LABEL_14:
    v8 = 0;
    goto LABEL_11;
  }
  if ( status == -[DLWNetworkPath status](self, "status") )
  {
    is_expensive = nw_path_is_expensive(v4);
    if ( is_expensive == -[DLWNetworkPath expensive](self, "expensive") )
    {
      has_dns = nw_path_has_dns(v4);
      if ( has_dns == -[DLWNetworkPath supportsDNS](self, "supportsDNS")
        && !-[DLWNetworkPath comparePathInterfaceWithNewPath:](self, "comparePathInterfaceWithNewPath:", v4) )
      {
        if ( status == nw_path_status_satisfied )
        {
          v8 = -[DLWNetworkPath comparePathVersionWithNewPath:](self, "comparePathVersionWithNewPath:", v4);
          goto LABEL_11;
        }
        goto LABEL_14;
      }
    }
  }
  -[DLWNetworkPath setIPv6TransitionCount:](self, "setIPv6TransitionCount:", 0);
LABEL_10:
  v8 = 1;
LABEL_11:
  objc_release(v4);
  return v8;
}
