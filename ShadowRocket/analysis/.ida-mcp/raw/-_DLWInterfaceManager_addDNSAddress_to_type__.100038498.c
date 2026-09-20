// -[DLWInterfaceManager addDNSAddress:to:type:] @ 0x100038498
id __cdecl -[DLWInterfaceManager addDNSAddress:to:type:](DLWInterfaceManager *self, SEL a2, id a3, id a4, int a5)
{
  id v8; // x19
  id v9; // x24
  DLWDNSServer *v10; // x20
  DLWDNSServer *v11; // x21

  v8 = objc_retain(a4);
  v9 = objc_retain(a3);
  v10 = -[DLWDNSServer initWithAddress:](objc_alloc(&OBJC_CLASS___DLWDNSServer), "initWithAddress:", v9);
  objc_release(v9);
  if ( !-[DLWDNSServer isValid](v10, "isValid")
    || !-[DLWDNSServer needsResolve](v10, "needsResolve")
    && !-[DLWDNSServer isIPv4](v10, "isIPv4")
    && !-[DLWInterfaceManager supportsIPv6](self, "supportsIPv6") )
  {
    v11 = 0;
    goto LABEL_11;
  }
  if ( a5 == 1 )
    goto LABEL_8;
  if ( a5 == 3 )
  {
    -[DLWDNSServer setIsDirect:](v10, "setIsDirect:", 1);
LABEL_8:
    -[DLWDNSServer setIsAssigned:](v10, "setIsAssigned:", 1);
  }
  objc_msgSend(v8, "addObject:", v10);
  v11 = objc_retain(v10);
LABEL_11:
  objc_release(v10);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}
