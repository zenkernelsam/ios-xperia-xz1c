// -[DLWInterfaceManager onlyIPv6SupportChanged] @ 0x1000378d8
bool __cdecl -[DLWInterfaceManager onlyIPv6SupportChanged](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v3 = -[DLWNetworkPath onlyIPv6SupportChanged](v2, "onlyIPv6SupportChanged");
  objc_release(v2);
  return v3;
}
