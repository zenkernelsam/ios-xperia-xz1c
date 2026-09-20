// -[DLWNetworkPath init] @ 0x100035918
DLWNetworkPath *__cdecl -[DLWNetworkPath init](DLWNetworkPath *self, SEL a2)
{
  DLWNetworkPath *v2; // x0
  DLWNetworkPath *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWNetworkPath;
  v2 = -[DLWNetworkPath init](&v5, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWNetworkPath setAddress:](v2, "setAddress:", &stru_100735290);
    -[DLWNetworkPath setInterfaceName:](v3, "setInterfaceName:", &stru_100735290);
    -[DLWNetworkPath setStatus:](v3, "setStatus:", 255);
    -[DLWNetworkPath setType:](v3, "setType:", 255);
  }
  return v3;
}
