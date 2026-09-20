// -[DLWInterfaceManager isReady] @ 0x100038398
bool __cdecl -[DLWInterfaceManager isReady](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v3; // x19
  unsigned __int8 v4; // w20
  DLWNetworkPath *v5; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  if ( -[DLWNetworkPath isReady](v3, "isReady") )
  {
    v4 = 1;
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
    v4 = -[DLWNetworkPath lookupAddress](v5, "lookupAddress");
    objc_release(v5);
  }
  objc_release(v3);
  return v4;
}
