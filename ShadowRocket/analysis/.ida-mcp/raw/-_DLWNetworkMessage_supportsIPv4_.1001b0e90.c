// -[DLWNetworkMessage supportsIPv4] @ 0x1001b0e90
bool __cdecl -[DLWNetworkMessage supportsIPv4](DLWNetworkMessage *self, SEL a2)
{
  DLWInterfaceManager *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v3 = -[DLWInterfaceManager supportsIPv4](v2, "supportsIPv4");
  objc_release(v2);
  return v3;
}
